#include <string.h>
#include "smp.h"
#include "taking.h"

static const uint8_t search_key[KEY_BYTES] = TAKING_SEARCH_KEY;

/* ---- a frame out, fragment by fragment, under the keys it began with ------------------------- */

static bool side_out(struct taking_side *s, const uint8_t *frame, size_t len)
{
	if (len == 0 || len > sizeof(s->frame)) {
		return false;
	}
	memcpy(s->frame, frame, len);
	s->out_keys = s->tx_keys;
	s->pkt_len = 0;
	s->busy = frag_tx_begin(&s->tx, s->frame, len);
	return s->busy;
}

static size_t side_next(struct taking_side *s, uint8_t out[ESB_PAYLOAD_MAX])
{
	if (!s->busy) {
		return 0;
	}
	if (s->pkt_len == 0) {
		s->pkt_len = frag_tx_next(&s->tx, &s->out_keys, &s->tx_count, s->pkt);
		if (s->pkt_len == 0) {
			s->busy = false;
			return 0;
		}
	}
	memcpy(out, s->pkt, s->pkt_len);
	return s->pkt_len;
}

/* acknowledged: true when the frame is out whole */
static bool side_acked(struct taking_side *s)
{
	if (!s->busy) {
		return false;
	}
	s->pkt_len = 0;
	if (s->tx.at >= s->tx.len) {
		s->busy = false;
		return true;
	}
	return false;
}

static void keys_for(struct taking_side *s, uint64_t chip, uint8_t own, uint8_t other,
		     const uint8_t key[KEY_BYTES])
{
	s->tx_keys.address = s->rx_keys.address = (uint32_t)chip;
	s->tx_keys.sender = s->rx_keys.receiver = own;
	s->tx_keys.receiver = s->rx_keys.sender = other;
	memcpy(s->tx_keys.key, key, KEY_BYTES);
	memcpy(s->rx_keys.key, key, KEY_BYTES);
}

/* ---- Povodok -------------------------------------------------------------------------------- */

static void fail(struct taking_povodok *t)
{
	strelka_x25519_end(&t->pair);
	memset(t->set_key, 0, sizeof(t->set_key));
	t->state = TAKING_FAILED;
}

/* a request out: its answer awaited from the period it began */
static bool ask(struct taking_povodok *t, const uint8_t *frame, size_t len, uint32_t period)
{
	t->since = period;
	t->answering = false;
	frag_rx_begin(&t->side.rx, 0);
	return side_out(&t->side, frame, len);
}

static bool running(const struct taking_povodok *t)
{
	return t->state == TAKING_KEY || t->state == TAKING_JOIN;
}

int taking_povodok_begin(struct taking_povodok *t, uint64_t chip, uint8_t n, uint8_t number,
			 uint32_t address, const uint8_t key[KEY_BYTES], uint8_t channel,
			 uint32_t period)
{
	uint8_t pub[32], frame[TAKING_FRAME_MAX];

	memset(t, 0, sizeof(*t));
	t->chip = chip;
	t->n = n;
	memcpy(t->set_key, key, KEY_BYTES);
	t->join.n = n;
	for (unsigned i = 0; i < 4; i++) {
		t->join.addr[i] = (uint8_t)(address >> (8 * i));
	}
	t->join.ch = channel;
	keys_for(&t->side, chip, WHO(WHO_POVODOK, number), WHO(WHO_BELKA, 0), search_key);
	t->state = TAKING_KEY;
	/* a sequence of its own, so that an answer left from an earlier taking is not this one's */
	if (strelka_random(&t->seq, 1) || strelka_x25519_begin(&t->pair, pub) ||
	    !ask(t, frame, strelka_key_request(pub, ++t->seq, frame, sizeof(frame)), period)) {
		fail(t);
		return -1;
	}
	return 0;
}

uint8_t taking_povodok_state(struct taking_povodok *t, uint32_t period)
{
	if (running(t) && period - t->since >= TAKING_HOLD_PERIODS) {
		fail(t);
	}
	return t->state;
}

size_t taking_povodok_next(struct taking_povodok *t, uint8_t out[ESB_PAYLOAD_MAX])
{
	if (!running(t) || t->answering) {
		return 0;
	}
	return side_next(&t->side, out);
}

void taking_povodok_acked(struct taking_povodok *t)
{
	if (running(t) && side_acked(&t->side)) {
		t->answering = true;
	}
}

/* her 64/8 answered: the key agreed, the set's key sealed under it, 64/9 out under it; -1 not
 * this request's answer */
static int joined_next(struct taking_povodok *t, const uint8_t *frame, size_t len,
		       uint32_t period)
{
	uint8_t pub[32], secret[32], out[TAKING_FRAME_MAX];
	int rc = strelka_key_answer(frame, len, t->seq, pub);

	if (rc < 0) {
		return -1;
	}
	if (rc > 0 || strelka_x25519_agree(&t->pair, pub, secret) ||
	    strelka_random(t->join.nonce, sizeof(t->join.nonce)) ||
	    strelka_ccm_encrypt(secret, t->join.nonce, NULL, 0, t->set_key, KEY_BYTES, t->join.key,
				t->join.mic)) {
		memset(secret, 0, sizeof(secret));
		fail(t);
		return 1;
	}
	memcpy(t->side.tx_keys.key, secret, KEY_BYTES);
	memcpy(t->side.rx_keys.key, secret, KEY_BYTES);
	memset(secret, 0, sizeof(secret));
	memset(t->set_key, 0, sizeof(t->set_key));
	t->state = TAKING_JOIN;
	if (!ask(t, out, strelka_join_request(&t->join, ++t->seq, out, sizeof(out)), period)) {
		fail(t);
	}
	return 1;
}

int taking_povodok_take(struct taking_povodok *t, const uint8_t *payload, size_t len,
			uint32_t period)
{
	enum frag_result r;
	int rc;

	if (!running(t) || !t->answering) {
		return -1;
	}
	r = frag_rx_take(&t->side.rx, &t->side.rx_keys, payload, len);
	if (r != FRAG_FRAME) {
		return r == FRAG_NONE ? 0 : -1;
	}
	if (t->state == TAKING_KEY) {
		return joined_next(t, t->side.rx.frame, t->side.rx.len, period);
	}
	rc = strelka_answer(t->side.rx.frame, t->side.rx.len, CMD_JOIN, t->seq, NULL);
	if (rc < 0) {
		return -1;
	}
	if (rc == 0) {
		strelka_x25519_end(&t->pair);
		t->state = TAKING_DONE;
	} else {
		fail(t);
	}
	return 1;
}

/* ---- a new Belka ---------------------------------------------------------------------------- */

/* a write of group 64's command `id` */
static bool asked(const struct frag_rx *rx, uint8_t id)
{
	struct smp_head h;

	if (rx->len < SMP_HDR_BYTES) {
		return false;
	}
	smp_head_read(rx->frame, &h);
	return h.op == SMP_OP_WRITE && h.group == SMP_GROUP_STRELKA && h.id == id;
}

static void belka_anew(struct taking_belka *b, uint8_t povodok)
{
	b->from = povodok;
	b->agreed = false;
	b->begun = false;
	b->side.busy = false;           /* an answer to the last taking's request no more */
	b->side.pkt_len = 0;
	b->side.tx_count = 0;
	keys_for(&b->side, b->chip, WHO(WHO_BELKA, 0), WHO(WHO_POVODOK, povodok), search_key);
	frag_rx_begin(&b->side.rx, 0);
}

void taking_belka_init(struct taking_belka *b, uint64_t chip)
{
	memset(b, 0, sizeof(*b));
	b->chip = chip;
	belka_anew(b, 0);
}

int taking_belka_take(struct taking_belka *b, uint8_t povodok, const uint8_t *payload,
		      size_t len)
{
	struct frag_keys k = b->side.rx_keys;
	enum frag_result r;

	if (povodok >= STRELKA_POVODOKS_MAX || len < FRAG_MIC_BYTES) {
		return -1;
	}
	if (b->begun && povodok == b->from) {
		r = frag_rx_take(&b->side.rx, &b->side.rx_keys, payload, len);
		if (r == FRAG_FRAME) {
			return asked(&b->side.rx, b->agreed ? CMD_JOIN : CMD_KEY) ? 1 : -1;
		}
		if (r == FRAG_NONE) {
			return 0;
		}
		if (memcmp(b->begun_mic, payload + len - FRAG_MIC_BYTES, FRAG_MIC_BYTES) == 0) {
			return -1;               /* the 64/8 that began it, sent again */
		}
	}
	/* a taking begun, or begun anew by this Povodok or another: a whole 64/8 in one fragment
	 * under the search's key, its count from 0 again — it carries public keys alone */
	frag_rx_begin(&b->fresh, 0);
	memcpy(k.key, search_key, KEY_BYTES);
	k.sender = WHO(WHO_POVODOK, povodok);
	if (frag_rx_take(&b->fresh, &k, payload, len) != FRAG_FRAME || !asked(&b->fresh, CMD_KEY)) {
		return -1;
	}
	belka_anew(b, povodok);
	b->side.rx = b->fresh;
	b->begun = true;
	memcpy(b->begun_mic, payload + len - FRAG_MIC_BYTES, FRAG_MIC_BYTES);
	return 1;
}

void taking_belka_agreed(struct taking_belka *b, const uint8_t key[KEY_BYTES])
{
	memcpy(b->agreed_key, key, KEY_BYTES);
	memcpy(b->side.rx_keys.key, key, KEY_BYTES);   /* 64/9 comes under it */
	b->agreed = true;
}

int taking_belka_answer(struct taking_belka *b, const uint8_t *frame, size_t len)
{
	if (!side_out(&b->side, frame, len)) {
		return -1;
	}
	if (b->agreed) {
		/* 64/8's answer out under the search's key, as it began; what follows under the
		 * agreed one */
		memcpy(b->side.tx_keys.key, b->agreed_key, KEY_BYTES);
	}
	return 0;
}

size_t taking_belka_next(struct taking_belka *b, uint8_t out[ESB_PAYLOAD_MAX])
{
	return side_next(&b->side, out);
}

void taking_belka_acked(struct taking_belka *b)
{
	(void)side_acked(&b->side);
}

bool taking_belka_busy(const struct taking_belka *b)
{
	return b->side.busy;
}
