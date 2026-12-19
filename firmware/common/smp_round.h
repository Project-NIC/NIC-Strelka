/* NIC-Strelka — what Povodok asks of its Belkas over ESB, and where their answers go (COMMANDS.md,
 * A unit through Povodok, The frame over ESB, 64/13 and 64/21; PRINCIPLE.md, The download), above
 * smp_esb.h, which carries one request to a Belka and her answer back. A Belka's frame from
 * 64/27 is queued as it comes, with its connection's token (smp_esb_povodok_queue); besides
 * those, Povodok keeps one request of its own in the queue at a time, in this order:
 * 1. the set's table, 64/18, piece by piece, to every Belka taken that has not had it whole;
 * 2. the session, 64/1, with the period of `t`, to every Belka taken that has not answered it, her
 *    code kept for 64/14's `rc`;
 * 3. the first Povodok alone: 64/0 to each number heard on the set's address and not taken, taken
 *    at her answer, the fragments' MIC proving the set's key (64/13);
 * 4. the download's next frame (fetch.h), every answer passed on to port 1401.
 * The table and the session go to the Belkas that take this Povodok on ESB (their item 8); one
 * that lets FETCH_TRIES of them go unanswered in a row is left without them, her `rc` unknown.
 * A number asked for 64/0 and unanswered FETCH_TRIES times over FETCH_ELSEWHERE_PERIODS is asked
 * again once heard again. Plain C, held by tests/test_smp_round.c. */
#ifndef STRELKA_SMP_ROUND_H
#define STRELKA_SMP_ROUND_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "fetch.h"
#include "smp_esb.h"
#include "strelka_mgmt.h"

/* the tokens of Povodok's own requests, her number in the low bits; a connection's have the top
 * four bits clear (smp_tcp.c) */
#define SMP_ROUND_TABLE   0x40000000u
#define SMP_ROUND_SESSION 0x20000000u
#define SMP_ROUND_INFO    0x10000000u
#define SMP_ROUND_OWN     (FETCH_TOKEN | SMP_ROUND_TABLE | SMP_ROUND_SESSION | SMP_ROUND_INFO)

#define SMP_ROUND_B (STRELKA_BELKAS_MAX + 1)

struct smp_round_cb {
	/* the answer to her frame from 64/27, to the connection its token names (smp_tcp.h) */
	void (*bridged)(void *ctx, uint8_t belka, uint32_t token, const uint8_t *frame,
			size_t len);
	/* port 1401: her answer as she sent it; `len` 0, she is done without her file whole;
	 * `belka` 0 and `len` 0, the download over (COMMANDS.md, 64/21) */
	void (*download)(void *ctx, uint8_t belka, const uint8_t *frame, size_t len);
	/* a number not taken answered 64/0: she is taken (povodok_link_take) */
	void (*admit)(void *ctx, uint8_t belka, uint64_t chip);
	void *ctx;
};

struct smp_round {
	struct smp_esb_povodok *esb;
	struct fetch *fetch;
	struct smp_round_cb cb;
	bool first;                     /* the first Povodok: it asks the numbers not taken */
	uint32_t asking;                /* the token of its own request queued; 0 none */
	uint8_t seq;                    /* that request's sequence */
	uint32_t table_piece;           /* that request's piece's length, when the table's */
	bool download_open;             /* a download begun, its end not yet said on 1401 */
	struct strelka_session session;
	bool session_held;
	const uint8_t *table;           /* the set's table, whole; NULL none */
	uint32_t table_len;
	bool owed_session[SMP_ROUND_B];
	bool owed_table[SMP_ROUND_B];
	uint32_t table_at[SMP_ROUND_B]; /* the table's next byte for her */
	uint8_t tries[SMP_ROUND_B];     /* her table's or session's requests let go, in a row */
	bool rc_known[SMP_ROUND_B];
	uint8_t rc[SMP_ROUND_B];        /* her answer to 64/1 */
	bool probing[SMP_ROUND_B];
	uint8_t probe_misses[SMP_ROUND_B];
	uint32_t probe_first[SMP_ROUND_B];
	unsigned at;                    /* where the next look for one owed begins */
	uint8_t frame[SMP_FRAME_MAX];
};

void smp_round_init(struct smp_round *r, struct smp_esb_povodok *esb, struct fetch *fetch,
		    bool first, const struct smp_round_cb *cb);
/* 64/1 written to Povodok, `p` set: to every Belka taken */
void smp_round_session(struct smp_round *r, const struct strelka_session *s,
		       const bool taken[SMP_ROUND_B]);
/* the set's table whole, `table` kept by the caller: to every Belka taken; NULL none */
void smp_round_table(struct smp_round *r, const uint8_t *table, uint32_t len,
		     const bool taken[SMP_ROUND_B]);
/* a Belka taken since: the table and the session owed her too */
void smp_round_taken(struct smp_round *r, uint8_t belka);
/* the numbers heard and not taken (povodok_link_unknown): the first asks each for 64/0 */
void smp_round_heard(struct smp_round *r, const uint8_t *numbers, unsigned n);
/* 64/21 begun (fetch_begin): its end said on 1401 once every Belka is done */
void smp_round_download(struct smp_round *r);
/* every period, and at once whenever the queue empties on ESB: its own request let go noted, and
 * the next queued when none of its own is; `mine` the Belkas taking this Povodok on ESB */
void smp_round_step(struct smp_round *r, const bool mine[SMP_ROUND_B], uint32_t period);
/* something to ask: povodok_link_awake */
bool smp_round_waiting(const struct smp_round *r, const bool mine[SMP_ROUND_B]);
/* an answer whole from her (smp_esb_povodok_take), to its place by its token */
void smp_round_answer(struct smp_round *r, uint8_t belka, uint32_t token, const uint8_t *frame,
		      size_t len);
/* her code to 64/1, for 64/14; false none yet */
bool smp_round_rc(const struct smp_round *r, uint8_t belka, uint8_t *rc);

#endif
