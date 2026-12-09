#include <string.h>
#include "crc32.h"
#include "record.h"

static uint32_t get_le32(const uint8_t *at)
{
	return (uint32_t)at[0] | ((uint32_t)at[1] << 8) | ((uint32_t)at[2] << 16) |
	       ((uint32_t)at[3] << 24);
}

void rec_seal(uint8_t block[REC_BLOCK_BYTES])
{
	uint32_t c = strelka_crc32(block, REC_BODY_BYTES);

	block[REC_CRC_AT] = (uint8_t)c;
	block[REC_CRC_AT + 1] = (uint8_t)(c >> 8);
	block[REC_CRC_AT + 2] = (uint8_t)(c >> 16);
	block[REC_CRC_AT + 3] = (uint8_t)(c >> 24);
}

bool rec_block_ok(const uint8_t block[REC_BLOCK_BYTES])
{
	return strelka_crc32(block, REC_BODY_BYTES) == get_le32(block + REC_CRC_AT);
}

bool rec_is_head(const uint8_t block[REC_BLOCK_BYTES])
{
	return memcmp(block, "MUFS", 4) == 0 && block[4] == 1 && block[5] == REC_HEAD &&
	       rec_block_ok(block);
}

void rec_scale(uint32_t nano, int16_t *mantissa, int8_t *exp10)
{
	uint32_t m = nano;
	int e = -9;

	if (m == 0) {
		*mantissa = 1;
		*exp10 = 0;
		return;
	}
	while (m % 10u == 0) {                   /* exact: the trailing zeros into the power */
		m /= 10u;
		e++;
	}
	while (m > INT16_MAX) {                  /* too long: rounded, a half up */
		m = (m + 5u) / 10u;
		e++;
	}
	*mantissa = (int16_t)m;
	*exp10 = (int8_t)e;
}

uint64_t rec_start_us(const struct rec_session *s)
{
	int64_t moved = ((int64_t)s->first_period - (int64_t)s->time_period) * STRELKA_PERIOD_US;

	return s->time_us ? (uint64_t)((int64_t)s->time_us + moved) : 0;
}

void rec_head(struct muf_head *h, const struct rec_session *s)
{
	size_t n = s->sensor ? strlen(s->sensor) : 0;

	memset(h, 0, sizeof(*h));
	h->letter = 'S';
	h->session = s->session;
	h->unit = s->belka;
	h->chip_id = s->chip;
	memcpy(h->fw, s->fw, 3);
	h->time_source = REC_TIME_RADIO;
	h->start_us = rec_start_us(s);
	h->tz_quarters = (int8_t)(s->tz_min / 15);   /* every zone a whole quarter hour */
	memcpy(h->name, s->sensor, n < 16 ? n : 16);
}

static void stream(struct muf_stream *st, uint8_t kind, uint32_t rate_mhz, uint8_t steps,
		   uint8_t bytes)
{
	memset(st, 0, sizeof(*st));
	st->kind = kind;
	st->rate_mhz = rate_mhz;
	st->steps_per_block = steps;
	st->step_bytes = bytes;
}

unsigned rec_streams(struct muf_stream st[5], const struct rec_session *s)
{
	uint32_t mhz = (uint32_t)s->rate_hz * 1000u;
	unsigned n = 0;

	stream(&st[n++], REC_DATA, mhz, REC_STEPS, 12);
	if (s->imu.hg_range) {
		stream(&st[n++], REC_HG, mhz, REC_HG_STEPS, 6);
	}
	stream(&st[n++], REC_INFO, mhz, REC_INFO_STEPS, 4);
	stream(&st[n++], REC_SLOW, 1000u, REC_SLOW_STEPS, 4);
	stream(&st[n++], REC_CONST, 0, 1, s->imu.hg_range ? REC_CONST_BYTES : REC_CONST_BYTES - 12);
	return n;
}

static void group(struct muf_group *g, uint8_t kind, uint8_t first, uint8_t count, char type,
		  const char *name, const char *unit, uint32_t nano, uint16_t range)
{
	memset(g, 0, sizeof(*g));
	g->stream = kind;
	g->first = first;
	g->count = count;
	g->type = type;
	rec_scale(nano, &g->mantissa, &g->exp10);
	strncpy(g->name, name, 8);
	strncpy(g->unit, unit, 8);
	g->range = range;
}

unsigned rec_groups(struct muf_group g[REC_GROUPS_MAX], const struct rec_session *s)
{
	const struct rec_imu *imu = &s->imu;
	unsigned n = 0;

	group(&g[n++], REC_DATA, 0, 3, 'h', imu->high_g ? "ACC_HG" : "ACC", "g", imu->acc_step_ng,
	      imu->acc_range);
	group(&g[n++], REC_DATA, 3, 3, 'h', "GYRO", "dps", imu->gyro_step_ndps, imu->gyro_range);
	if (imu->hg_range) {
		group(&g[n], REC_HG, 0, 3, 'h', "ACC_HG", "g", imu->hg_step_ng, imu->hg_range);
		g[n++].ref = 1;                  /* it measures what the first group does */
	}
	group(&g[n++], REC_INFO, 0, 1, 'h', "OFFSET", "ns", 1000000000u, 0);
	group(&g[n++], REC_INFO, 1, 1, 'b', "SIGNAL", "dBm", 1000000000u, 0);
	group(&g[n++], REC_INFO, 2, 1, 'B', "RADIO", "", 0, 0);
	group(&g[n++], REC_SLOW, 0, 1, 'h', "TEMP", "degC", 10000000u, 0);
	group(&g[n++], REC_SLOW, 1, 1, 'H', "CELL", "mV", 1000000000u, 0);
	group(&g[n++], REC_CONST, 0, 1, 'I', "PERIOD0", "s", 20000000u, 0);
	group(&g[n++], REC_CONST, 1, 1, 'B', "N", "", 0, 0);
	group(&g[n++], REC_CONST, 2, 1, 'B', "CLOCK", "", 0, 0);
	group(&g[n++], REC_CONST, 3, 1, 'I', "CAL_TIME", "s", 1000000000u, 0);
	group(&g[n++], REC_CONST, 4, 1, 'h', "CAL_TEMP", "degC", 10000000u, 0);
	group(&g[n++], REC_CONST, 5, 6, 'h', "ACC_CAL", "g", imu->cal_acc_step_ng,
	      imu->cal_acc_range);
	group(&g[n++], REC_CONST, 11, 3, 'h', "GYRO_Z0", "dps", imu->cal_gyro_step_ndps,
	      imu->cal_gyro_range);
	group(&g[n++], REC_CONST, 14, 3, 'H', "GYRO_K", "", 100000u, 0);
	if (imu->hg_range) {
		group(&g[n++], REC_CONST, 17, 6, 'h', "HG_CAL", "g", imu->cal_hg_step_ng,
		      imu->cal_hg_range);
	}
	return n;
}

static void put16(uint8_t *at, uint16_t v)
{
	at[0] = (uint8_t)v;
	at[1] = (uint8_t)(v >> 8);
}

static void put32(uint8_t *at, uint32_t v)
{
	put16(at, (uint16_t)v);
	put16(at + 2, (uint16_t)(v >> 16));
}

unsigned rec_constants(uint8_t step[REC_CONST_BYTES], const struct rec_session *s)
{
	const struct rec_calibration *c = s->imu.cal;

	memset(step, 0, REC_CONST_BYTES);
	put32(step, s->first_period);
	step[4] = s->n;
	step[5] = s->clock;
	put32(step + 6, c && s->cal_time ? s->cal_time : REC_NO_CAL_TIME);
	put16(step + 10, (uint16_t)(c ? s->cal_temp : REC_STEP_MISSING));
	for (int i = 0; i < 6; i++) {
		put16(step + 12 + 2 * i, (uint16_t)(c ? c->acc[i] : REC_STEP_MISSING));
		put16(step + 36 + 2 * i, (uint16_t)(c ? c->hg[i] : REC_STEP_MISSING));
	}
	for (int i = 0; i < 3; i++) {
		/* the unit keeps 32 768 for 1; the record 10 000, MUF's scale a power of ten */
		uint32_t k = c ? ((uint32_t)c->gyro_scale[i] * 10000u + 16384u) / 32768u : 10000u;

		put16(step + 24 + 2 * i, (uint16_t)(c ? c->gyro_zero[i] : REC_STEP_MISSING));
		put16(step + 30 + 2 * i, (uint16_t)(c ? k : UINT16_MAX));
	}
	return s->imu.hg_range ? REC_CONST_BYTES : REC_CONST_BYTES - 12;
}

uint8_t rec_info_who(unsigned povodok, unsigned syncs)
{
	return (uint8_t)(((povodok & 0xFu) << 4) | (syncs & 0xFu));
}

bool rec_step_missing(const struct strelka_step *s)
{
	for (int i = 0; i < 3; i++) {
		if (s->a[i] != REC_STEP_MISSING || s->g[i] != REC_STEP_MISSING) {
			return false;
		}
	}
	return true;
}

int16_t rec_clip(int32_t v)
{
	return (int16_t)(v > INT16_MAX ? INT16_MAX : v < REC_VALUE_LEAST ? REC_VALUE_LEAST : v);
}
