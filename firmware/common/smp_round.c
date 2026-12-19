#include <string.h>
#include "smp_round.h"

void smp_round_init(struct smp_round *r, struct smp_esb_povodok *esb, struct fetch *fetch,
		    bool first, const struct smp_round_cb *cb)
{
	memset(r, 0, sizeof(*r));
	r->esb = esb;
	r->fetch = fetch;
	r->first = first;
	r->cb = *cb;
}

void smp_round_session(struct smp_round *r, const struct strelka_session *s,
		       const bool taken[SMP_ROUND_B])
{
	r->session = *s;
	r->session_held = true;
	for (unsigned k = 1; k < SMP_ROUND_B; k++) {
		r->owed_session[k] = taken[k];
		r->rc_known[k] = false;
		r->tries[k] = 0;
	}
}

void smp_round_table(struct smp_round *r, const uint8_t *table, uint32_t len,
		     const bool taken[SMP_ROUND_B])
{
	r->table = table;
	r->table_len = len;
	for (unsigned k = 1; k < SMP_ROUND_B; k++) {
		r->owed_table[k] = table != NULL && taken[k];
		r->table_at[k] = 0;
		r->tries[k] = 0;
	}
}

void smp_round_taken(struct smp_round *r, uint8_t belka)
{
	if (belka == 0 || belka >= SMP_ROUND_B) {
		return;
	}
	r->owed_table[belka] = r->table != NULL;
	r->table_at[belka] = 0;
	r->owed_session[belka] = r->session_held;
	r->rc_known[belka] = false;
	r->tries[belka] = 0;
}

void smp_round_heard(struct smp_round *r, const uint8_t *numbers, unsigned n)
{
	for (unsigned i = 0; i < n; i++) {
		if (r->first && numbers[i] > 0 && numbers[i] < SMP_ROUND_B) {
			r->probing[numbers[i]] = true;
		}
	}
}

void smp_round_download(struct smp_round *r)
{
	r->download_open = true;
}

static bool queued(const struct smp_esb_povodok *p, uint32_t token)
{
	for (unsigned i = 0; i < p->qn; i++) {
		if (p->q[i].token == token) {
			return true;
		}
	}
	return false;
}

/* her end in the download, said on 1401 once: done without her file whole */
static void fetch_ended(struct smp_round *r, uint8_t belka, uint8_t before)
{
	uint8_t end = fetch_end_of(r->fetch, belka);

	if (before == FETCH_RUNNING && end != FETCH_RUNNING && end != FETCH_WHOLE) {
		r->cb.download(r->cb.ctx, belka, NULL, 0);
	}
}

/* its own request let go unanswered: the port's 3 s, or ESB's repeats spent */
static void let_go(struct smp_round *r, uint32_t period)
{
	uint8_t k = (uint8_t)(r->asking & 0xFFu);

	if (r->asking & FETCH_TOKEN) {
		uint8_t before = fetch_end_of(r->fetch, k);

		fetch_let_go(r->fetch, k, period);
		fetch_ended(r, k, before);
	} else if (r->asking & SMP_ROUND_INFO) {
		/* as the download's round: given up after three and two seconds, asked again once
		 * heard again */
		if (r->probe_misses[k] == 0) {
			r->probe_first[k] = period;
		}
		if (r->probe_misses[k] < UINT8_MAX) {
			r->probe_misses[k]++;
		}
		if (r->probe_misses[k] >= FETCH_TRIES &&
		    period - r->probe_first[k] >= FETCH_ELSEWHERE_PERIODS) {
			r->probing[k] = false;
			r->probe_misses[k] = 0;
		}
	} else if (++r->tries[k] >= FETCH_TRIES) {
		r->owed_table[k] = r->owed_session[k] = false;   /* left without them */
	}
	r->asking = 0;
}

/* the next owed her of the table's or the session's, from r->at round */
static int owed(const struct smp_round *r, const bool *which, const bool mine[SMP_ROUND_B])
{
	for (unsigned i = 0; i < STRELKA_BELKAS_MAX; i++) {
		unsigned k = 1 + (r->at + i) % STRELKA_BELKAS_MAX;

		if (which[k] && mine[k]) {
			return (int)k;
		}
	}
	return -1;
}

static bool ask(struct smp_round *r, uint8_t belka, uint32_t kind, size_t len, uint32_t period)
{
	if (len == 0 ||
	    smp_esb_povodok_queue(r->esb, belka, kind | belka, r->frame, len, period) != 0) {
		return false;
	}
	r->asking = kind | belka;
	r->at = belka;                       /* the next look begins after her */
	return true;
}

void smp_round_step(struct smp_round *r, const bool mine[SMP_ROUND_B], uint32_t period)
{
	int k;

	if (r->asking && !queued(r->esb, r->asking)) {
		let_go(r, period);
	}
	if (r->download_open && r->fetch->on && fetch_done(r->fetch)) {
		r->download_open = false;
		r->cb.download(r->cb.ctx, 0, NULL, 0);
	}
	if (r->asking || r->esb->qn >= SMP_ESB_QUEUE) {
		return;
	}
	k = owed(r, r->owed_table, mine);
	if (k > 0) {
		uint32_t left = r->table_len - r->table_at[k];
		struct strelka_table_piece p = {
			.off = r->table_at[k], .len = r->table_len,
			.csv = r->table + r->table_at[k],
			.csv_len = left < STRELKA_TABLE_PIECE_MAX ? left : STRELKA_TABLE_PIECE_MAX,
		};

		r->seq++;
		r->table_piece = (uint32_t)p.csv_len;
		if (ask(r, (uint8_t)k, SMP_ROUND_TABLE,
			strelka_table_request(&p, r->seq, r->frame, sizeof(r->frame)), period)) {
			return;
		}
	}
	k = owed(r, r->owed_session, mine);
	if (k > 0) {
		r->seq++;
		if (ask(r, (uint8_t)k, SMP_ROUND_SESSION,
			strelka_session_request(&r->session, r->seq, r->frame, sizeof(r->frame)),
			period)) {
			return;
		}
	}
	for (unsigned n = 1; r->first && n < SMP_ROUND_B; n++) {
		if (r->probing[n]) {
			r->seq++;
			if (ask(r, (uint8_t)n, SMP_ROUND_INFO,
				strelka_info_request(r->seq, r->frame, sizeof(r->frame)), period)) {
				return;
			}
		}
	}
	if (r->fetch->on && !fetch_done(r->fetch)) {
		uint8_t b;
		size_t len = fetch_next(r->fetch, &b, r->frame, sizeof(r->frame));

		(void)ask(r, b, FETCH_TOKEN, len, period);
	}
}

bool smp_round_waiting(const struct smp_round *r, const bool mine[SMP_ROUND_B])
{
	if (r->esb->qn || (r->fetch->on && !fetch_done(r->fetch))) {
		return true;
	}
	for (unsigned k = 1; k < SMP_ROUND_B; k++) {
		if (((r->owed_table[k] || r->owed_session[k]) && mine[k]) ||
		    (r->first && r->probing[k])) {
			return true;
		}
	}
	return false;
}

void smp_round_answer(struct smp_round *r, uint8_t belka, uint32_t token, const uint8_t *frame,
		      size_t len)
{
	uint64_t chip = 0;
	int rc;

	if ((token & SMP_ROUND_OWN) == 0) {
		r->cb.bridged(r->cb.ctx, belka, token, frame, len);
		return;
	}
	if (token != r->asking || belka != (token & 0xFFu)) {
		return;                          /* not the request of its own awaited */
	}
	r->asking = 0;
	if (token & FETCH_TOKEN) {
		uint8_t before = fetch_end_of(r->fetch, belka);
		uint32_t off;
		const uint8_t *data;
		size_t data_len;

		if (fetch_answer(r->fetch, belka, frame, len, &off, &data, &data_len) != 0) {
			/* every answer, as she sent it */
			r->cb.download(r->cb.ctx, belka, frame, len);
			fetch_ended(r, belka, before);
		}
		return;
	}
	if (token & SMP_ROUND_INFO) {
		if (strelka_answer(frame, len, CMD_INFO, r->seq, &chip) == 0) {
			r->probing[belka] = false;
			r->probe_misses[belka] = 0;
			r->cb.admit(r->cb.ctx, belka, chip);
			smp_round_taken(r, belka);
		}
		return;
	}
	if (token & SMP_ROUND_TABLE) {
		rc = strelka_answer(frame, len, CMD_TABLE, r->seq, NULL);
		if (rc < 0) {
			return;                  /* asked again in her turn */
		}
		r->tries[belka] = 0;
		r->table_at[belka] += r->table_piece;
		if (rc != 0 || r->table_at[belka] >= r->table_len) {
			r->owed_table[belka] = false;   /* whole, or refused */
		}
		return;
	}
	rc = strelka_answer(frame, len, CMD_SESSION, r->seq, NULL);
	if (rc >= 0) {
		r->tries[belka] = 0;
		r->owed_session[belka] = false;
		r->rc_known[belka] = true;
		r->rc[belka] = (uint8_t)rc;
	}
}

bool smp_round_rc(const struct smp_round *r, uint8_t belka, uint8_t *rc)
{
	if (belka == 0 || belka >= SMP_ROUND_B || !r->rc_known[belka]) {
		return false;
	}
	*rc = r->rc[belka];
	return true;
}
