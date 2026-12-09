/* NIC-Strelka — a session's file composed step by step (RECORD.md, The file): NIC-SDK's writer
 * (muf/muf.c) given the head, the set's table and the constants, then every step of the data, of
 * the high-g channel where it is kept, of the information and, a step a second, of the
 * temperature and the cell; each stream's block written as it fills, an index after every 200,
 * the end. The composer knows nothing of the card: every finished block goes out through a
 * callback, on a unit into the buffer before the card, on the host into a file. The steps come
 * in their order, k = 0, 1, 2 …, a lost one as REC_STEP_MISSING, from steps.c. */
#ifndef STRELKA_SESSION_H
#define STRELKA_SESSION_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "muf.h"
#include "record.h"

typedef void (*session_out_t)(const uint8_t block[REC_BLOCK_BYTES], void *ctx);

struct session_step_info {  /* what the information stream keeps of a step */
	int32_t offset_ns;      /* its data-ready against the grid */
	int8_t signal_dbm;      /* the SYNC's; REC_NO_SIGNAL none */
	uint8_t povodok;        /* 0–3, REC_NO_POVODOK none */
	uint8_t syncs;          /* heard in the period, 0–4 */
	bool acc_out;           /* the step out of range */
	bool gyro_out;
};

struct session {
	struct rec_session cfg;
	session_out_t out;
	void *ctx;
	struct muf_writer w;
	uint8_t data, hg, info, slow;   /* the streams' places in the head's table */
	uint32_t steps;                 /* taken so far */
	bool open;
};

/* the head, the set's table (a C string, NULL none) and the constants written at once */
void session_begin(struct session *s, const struct rec_session *cfg, const char *table,
		   session_out_t out, void *ctx);
/* a step, and its high-g x, y, z where the session keeps that channel (NULL else) */
void session_step(struct session *s, const struct strelka_step *step, const int16_t *hg,
		  const struct session_step_info *info, int16_t temp, uint16_t cell_mv);
/* the end: every stream's last block, however full, the last index, then the end */
void session_end(struct session *s, uint8_t why, uint32_t dropped);

#endif
