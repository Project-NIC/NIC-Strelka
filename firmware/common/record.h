/* NIC-Strelka — the record's profile on MUF, MUFS (RECORD.md): what its head, its streams, its
 * groups and its constants say, for NIC-SDK's writer (muf/muf.c) to write. tools/strelka_record.py
 * says the same in Python; the host test holds the two to each other. */
#ifndef STRELKA_RECORD_H
#define STRELKA_RECORD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "muf.h"
#include "protocol.h"

struct rec_calibration {
	int16_t acc[6];         /* raw readings, x up and down, y, z */
	uint16_t gyro_scale[3]; /* 10 000 for 1 */
	int16_t gyro_zero[3];
	int16_t hg[6];          /* the high-g channel's readings */
};

struct rec_imu {            /* what the groups say of the sensor, its steps in nano-units */
	uint16_t acc_range;     /* ±g as set */
	uint32_t acc_step_ng;
	bool high_g;            /* the data's accelerometer the high-g channel's */
	uint16_t gyro_range;
	uint32_t gyro_step_ndps;
	uint16_t hg_range;      /* both channels kept: the high-g channel's, its own stream; 0 none */
	uint32_t hg_step_ng;
	const struct rec_calibration *cal;   /* NULL none */
	/* the ranges the calibration was made at and their steps: the accelerometer's (the
	 * high-g channel's where the data's is it), the gyro's, the high-g channel's beside */
	uint16_t cal_acc_range, cal_gyro_range, cal_hg_range;
	uint32_t cal_acc_step_ng, cal_gyro_step_ndps, cal_hg_step_ng;
};

struct rec_session {        /* what the head and the constants say of the session */
	uint16_t session;
	uint8_t belka;
	uint64_t chip;
	uint8_t fw[3];
	uint16_t rate_hz;       /* into memory */
	uint8_t n;
	uint8_t clock;          /* enum rec_clock */
	uint32_t first_period;  /* step 0's */
	uint64_t time_us;       /* from the phone, at time_period; 0 unknown */
	uint32_t time_period;
	int16_t tz_min;         /* the head keeps it in quarter hours */
	const char *sensor;     /* its name */
	int16_t cal_temp;       /* 0.01 °C */
	uint32_t cal_time;      /* s since 1970; 0 none */
	struct rec_imu imu;
};

void rec_seal(uint8_t block[REC_BLOCK_BYTES]);              /* the CRC-32 over the first 508 */
bool rec_block_ok(const uint8_t block[REC_BLOCK_BYTES]);
bool rec_is_head(const uint8_t block[REC_BLOCK_BYTES]);     /* MUFS's, whole */

/* a step in nano-units as MUF's mantissa and power of ten: exact where it fits 16 bits, else
 * rounded to the most digits that do */
void rec_scale(uint32_t nano, int16_t *mantissa, int8_t *exp10);
/* step 0's instant, µs since 1970: the phone's time moved from its period to the first; 0 none */
uint64_t rec_start_us(const struct rec_session *s);

/* what NIC-SDK's writer takes: the head, the streams, the groups, the constants' step */
void rec_head(struct muf_head *h, const struct rec_session *s);
unsigned rec_streams(struct muf_stream st[5], const struct rec_session *s);
unsigned rec_groups(struct muf_group g[REC_GROUPS_MAX], const struct rec_session *s);
unsigned rec_constants(uint8_t step[REC_CONST_BYTES], const struct rec_session *s);

uint8_t rec_info_who(unsigned povodok, unsigned syncs);      /* povodok 0–3, REC_NO_POVODOK none */
bool rec_step_missing(const struct strelka_step *s);
int16_t rec_clip(int32_t v);                                 /* a reading never the missing one */

#endif
