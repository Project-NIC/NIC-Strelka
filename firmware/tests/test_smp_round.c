/* Povodok's round over ESB on the host (common/smp_round.c), over common/smp_esb.c and group 64's
 * own handling (common/strelka_mgmt.c): the set's table in pieces and the session to every Belka
 * that takes this Povodok, her code kept, one switched off left without them after three tries,
 * one taking another Povodok passed over; a number heard and not taken asked for 64/0 and taken
 * with her chip; a frame from a Belka's port and its answer back by its token; a download of two
 * files, every answer passed to port 1401, a missing one said done, the download's end said. */
#include <stdio.h>
#include <string.h>
#include "fetch_belka.h"
#include "smp_round.h"
#include "test.h"

static const uint8_t KEY[KEY_BYTES] = { 9, 8, 7, 6, 5, 4, 3, 2, 1, 2, 3, 4, 5, 6, 7, 8 };
#define ADDRESS 0x5EA1C0DEu
#define NB 6                             /* Belkas 1–6 */
#define TABLE_LEN 4100u                  /* three pieces */

static struct smp_esb_povodok pv;
static struct fetch fe;
static struct smp_round rd;
static uint8_t table[TABLE_LEN];

static struct belka {
	struct smp_esb_belka esb;
	bool on;                         /* on the air, on this Povodok's channel */
	uint64_t chip;
	uint8_t table[TABLE_LEN];
	uint32_t table_got;              /* the bytes taken in order */
	unsigned sessions;
	struct strelka_session session;
	int session_rc;
	uint32_t file_len;               /* 0 no file */
} bl[NB + 1];

static bool taken[SMP_ROUND_B], mine[SMP_ROUND_B];

/* what came out of the round */
static unsigned bridged, admitted, ended[NB + 1], over;
static uint32_t got_bytes[NB + 1];
static uint64_t admitted_chip;

static void on_bridged(void *ctx, uint8_t belka, uint32_t token, const uint8_t *f, size_t len)
{
	struct smp_head h;

	(void)ctx;
	smp_head_read(f, &h);
	CHECK(belka == 2 && token == 0x00030007u && h.op == SMP_OP_READ_RSP && h.seq == 77 &&
	      len == SMP_HDR_BYTES + h.len);
	bridged++;
}

static void on_download(void *ctx, uint8_t belka, const uint8_t *f, size_t len)
{
	(void)ctx;
	if (belka == 0) {
		CHECK(len == 0);
		over++;
		return;
	}
	if (len == 0) {
		ended[belka]++;
		return;
	}
	CHECK(f != NULL && len >= SMP_HDR_BYTES);
	got_bytes[belka] += (uint32_t)len;
}

static void on_admit(void *ctx, uint8_t belka, uint64_t chip)
{
	(void)ctx;
	CHECK(belka == 5);
	admitted++;
	admitted_chip = chip;
	taken[belka] = true;
}

/* ---- a Belka's group 64, as far as the round asks it ---------------------------------------- */

static int op_info(struct strelka_info *out, void *ctx)
{
	struct belka *b = ctx;

	out->chip = b->chip;
	out->n = b->esb.number;
	out->who = WHO_BELKA;
	return 0;
}

static int op_session(const struct strelka_session *s, void *ctx)
{
	struct belka *b = ctx;

	b->sessions++;
	b->session = *s;
	return b->session_rc;
}

static int op_table(const struct strelka_table_piece *p, void *ctx)
{
	struct belka *b = ctx;

	CHECK(p->len == TABLE_LEN && p->off == b->table_got);
	memcpy(b->table + p->off, p->csv, p->csv_len);
	b->table_got += (uint32_t)p->csv_len;
	return 0;
}

static const struct strelka_ops ops = { .info = op_info, .session = op_session,
					.table = op_table };

/* her answer to the request whole in her rx: group 64 by its handling, 8/0 from her file */
static void belka_answers(struct belka *b)
{
	static uint8_t out[SMP_FRAME_MAX], data[SMP_FRAME_MAX];
	char name[FETCH_NAME_MAX];
	uint32_t off;
	uint8_t seq;
	size_t n;

	if (fetch_belka_request(b->esb.rx.frame, b->esb.rx.len, name, sizeof(name), &off, &seq)) {
		if (b->file_len == 0) {
			n = fetch_belka_answer(out, sizeof(out), seq, 2, 0, NULL, 0, 0);
		} else {
			uint32_t left = off < b->file_len ? b->file_len - off : 0;
			size_t chunk = left < FETCH_BELKA_DATA(SMP_FRAME_MAX) ?
				       left : FETCH_BELKA_DATA(SMP_FRAME_MAX);

			memset(data, b->esb.number, chunk);
			n = fetch_belka_answer(out, sizeof(out), seq, 0, off, data, chunk,
					       b->file_len);
		}
	} else {
		n = strelka_mgmt_frame(b->esb.rx.frame, b->esb.rx.len, out, sizeof(out), &ops, NULL,
				       b);
	}
	CHECK(n > 0 && smp_esb_belka_answer(&b->esb, out, n) == 0);
}

/* ---- the air: the round each period, then ESB's packets, one Belka at a time ----------------- */

static void period_on_air(uint32_t period)
{
	uint8_t pkt[ESB_PAYLOAD_MAX];
	unsigned fails = 0;
	struct smp_esb_counts c;

	if (smp_esb_povodok_to_save(&pv, &c)) {
		smp_esb_povodok_saved(&pv, &c);
	}
	for (unsigned k = 1; k <= NB; k++) {
		if (smp_esb_belka_to_save(&bl[k].esb, &c)) {
			smp_esb_belka_saved(&bl[k].esb, &c);
		}
	}
	smp_round_step(&rd, mine, period);
	for (unsigned left = SMP_ESB_PACKETS; left; left--) {
		uint8_t k;
		size_t len;
		const uint8_t *got;
		size_t got_len;
		uint32_t token;

		if (pv.qn == 0) {
			smp_round_step(&rd, mine, period);   /* the next at once */
		}
		k = smp_esb_povodok_peer(&pv, period);
		if (k == 0) {
			break;
		}
		if (!bl[k].on) {
			if (++fails >= 4) {      /* ESB's repeats spent */
				fails = 0;
				if (!smp_esb_povodok_reached(&pv) && !fetch_here(&fe, k)) {
					smp_esb_povodok_failed(&pv);
				}
			}
			continue;
		}
		len = smp_esb_povodok_next(&pv, pkt);
		if (len) {
			int r = smp_esb_belka_take(&bl[k].esb, 0, pkt, len);

			smp_esb_povodok_acked(&pv);
			if (r == 1) {
				belka_answers(&bl[k]);
			}
			continue;
		}
		len = smp_esb_belka_next(&bl[k].esb, 0, pkt);
		if (len == 0) {
			break;
		}
		smp_esb_belka_acked(&bl[k].esb);
		if (smp_esb_povodok_take(&pv, k, pkt, len, &got, &got_len, &token) == 1) {
			smp_round_answer(&rd, k, token, got, got_len);
		}
	}
}

int main(void)
{
	const struct smp_round_cb cb = { .bridged = on_bridged, .download = on_download,
					 .admit = on_admit };
	struct strelka_session s;
	uint8_t frame[64], rc;
	uint32_t period = 5000;
	uint8_t heard[] = { 5 };
	uint8_t belkas[] = { 1, 2, 3 };
	size_t n;

	for (unsigned i = 0; i < TABLE_LEN; i++) {
		table[i] = (uint8_t)('a' + i % 26);
	}
	smp_esb_povodok_init(&pv, KEY, ADDRESS, 0, NULL);
	smp_round_init(&rd, &pv, &fe, true, &cb);
	for (unsigned k = 1; k <= NB; k++) {
		smp_esb_belka_init(&bl[k].esb, KEY, ADDRESS, (uint8_t)k, NULL);
		bl[k].on = true;
		bl[k].chip = 0x1122334455660000ull + k;
		taken[k] = k != 5;
		mine[k] = k != 6;                /* 6 takes another Povodok on ESB */
	}
	bl[4].on = false;                        /* switched off */
	bl[3].session_rc = SMP_ERR_INVAL;        /* a range her sensor has not */
	bl[1].file_len = 5000;
	bl[2].file_len = 2 * SMP_FRAME_MAX;
	CHECK(!smp_round_waiting(&rd, mine));

	/* the table and the session, as the application gives them to Povodok */
	memset(&s, 0, sizeof(s));
	s.s = 42;
	s.rate_hz = 1000;
	s.n = 5;
	s.acc_g = 16;
	s.gyro_dps = 2000;
	s.stop_s = 30;
	s.off_s = 600;
	s.t_us = 1767225600000000ull;
	s.tz_min = 60;
	s.p_given = true;
	s.p = period;
	smp_round_table(&rd, table, TABLE_LEN, taken);
	smp_round_session(&rd, &s, taken);
	CHECK(smp_round_waiting(&rd, mine));
	for (unsigned i = 0; i < 400 && smp_round_waiting(&rd, mine); i++) {
		period_on_air(++period);
	}
	CHECK(!smp_round_waiting(&rd, mine));
	for (unsigned k = 1; k <= 3; k++) {
		CHECK(bl[k].table_got == TABLE_LEN && memcmp(bl[k].table, table, TABLE_LEN) == 0);
		CHECK(bl[k].sessions == 1 && bl[k].session.s == 42 && bl[k].session.p_given &&
		      bl[k].session.p == s.p && bl[k].session.t_us == s.t_us &&
		      bl[k].session.tz_min == 60 && bl[k].session.rate_hz == 1000 &&
		      !bl[k].session.units_given);
	}
	CHECK(smp_round_rc(&rd, 1, &rc) && rc == 0 && smp_round_rc(&rd, 3, &rc) && rc == 3);
	CHECK(!smp_round_rc(&rd, 4, &rc) && bl[4].sessions == 0);           /* off: left */
	CHECK(bl[6].table_got == 0 && bl[6].sessions == 0 && rd.owed_session[6]);   /* not here */
	OK("the table in three pieces and the session to every Belka of this Povodok's, her code "
	   "kept, one switched off left after three tries");

	/* a number heard and not taken: 64/0, and she is taken with her chip, then given the
	 * table and the session */
	smp_round_heard(&rd, heard, 1);
	for (unsigned i = 0; i < 200 && smp_round_waiting(&rd, mine); i++) {
		period_on_air(++period);
	}
	CHECK(admitted == 1 && admitted_chip == bl[5].chip && taken[5]);
	CHECK(bl[5].table_got == TABLE_LEN && bl[5].sessions == 1);
	OK("a number heard and not taken asked for 64/0, taken with her chip, given the table and "
	   "the session");

	/* a frame from Belka 2's port, with the port's token: its answer back by it */
	{
		struct smp_head h = { .op = SMP_OP_READ, .version = SMP_VERSION,
				      .group = SMP_GROUP_STRELKA, .seq = 77, .id = CMD_INFO };

		frame[SMP_HDR_BYTES] = 0xA0;       /* an empty map */
		h.len = 1;
		smp_head_write(frame, &h);
		CHECK(smp_esb_povodok_queue(&pv, 2, 0x00030007u, frame, SMP_HDR_BYTES + 1,
					    period) == 0);
	}
	/* the download of three: two files and one missing, every answer to 1401 */
	fetch_begin(&fe, 42, belkas, NULL, NULL, 3);
	smp_round_download(&rd);
	for (unsigned i = 0; i < 400 && (smp_round_waiting(&rd, mine) || !over); i++) {
		period_on_air(++period);
	}
	CHECK(bridged == 1);
	OK("a frame from a Belka's port bridged and its answer back by its token");
	CHECK(over == 1 && ended[3] == 1 && ended[1] == 0 && ended[2] == 0);
	CHECK(fetch_end_of(&fe, 1) == FETCH_WHOLE && fetch_end_of(&fe, 2) == FETCH_WHOLE);
	n = (size_t)(bl[1].file_len + bl[2].file_len);
	CHECK(got_bytes[1] + got_bytes[2] > n);  /* the data and their frames' heads */
	OK("a download of two files and a missing one: every answer to port 1401, the missing one "
	   "said done, the end said once");
	return 0;
}
