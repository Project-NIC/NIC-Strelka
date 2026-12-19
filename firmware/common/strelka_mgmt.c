#include <string.h>
#include "bootnames.h"
#include "crypto.h"
#include "frame.h"
#include "link_rules.h"
#include "strelka_mgmt.h"

/* ---- the request's map, its keys in any order ---------------------------------------------- */

struct field {
	const char *key;
	bool (*dec)(zcbor_state_t *d, void *out);
	void *out;
	bool found;
};

struct bstr_fixed {         /* a byte string of one length */
	uint8_t *out;
	size_t len;
};
struct i16_list {
	int16_t *out;
	unsigned n;
};
struct u16_list {
	uint16_t *out;
	unsigned n;
};

static bool dec_u8(zcbor_state_t *d, void *out)
{
	uint32_t v;

	if (!zcbor_uint32_decode(d, &v) || v > UINT8_MAX) {
		return false;
	}
	*(uint8_t *)out = (uint8_t)v;
	return true;
}

static bool dec_u16(zcbor_state_t *d, void *out)
{
	uint32_t v;

	if (!zcbor_uint32_decode(d, &v) || v > UINT16_MAX) {
		return false;
	}
	*(uint16_t *)out = (uint16_t)v;
	return true;
}

static bool dec_u32(zcbor_state_t *d, void *out)
{
	return zcbor_uint32_decode(d, (uint32_t *)out);
}

static bool dec_u64(zcbor_state_t *d, void *out)
{
	return zcbor_uint64_decode(d, (uint64_t *)out);
}

static bool dec_i16(zcbor_state_t *d, void *out)
{
	int32_t v;

	if (!zcbor_int32_decode(d, &v) || v < INT16_MIN || v > INT16_MAX) {
		return false;
	}
	*(int16_t *)out = (int16_t)v;
	return true;
}

static bool dec_bool(zcbor_state_t *d, void *out)
{
	return zcbor_bool_decode(d, (bool *)out);
}

static bool dec_tstr(zcbor_state_t *d, void *out)
{
	return zcbor_tstr_decode(d, (struct zcbor_string *)out);
}

static bool dec_bstr_fixed(zcbor_state_t *d, void *out)
{
	struct bstr_fixed *f = out;
	struct zcbor_string s;

	if (!zcbor_bstr_decode(d, &s) || s.len != f->len) {
		return false;
	}
	memcpy(f->out, s.value, s.len);
	return true;
}

static bool dec_i16_list(zcbor_state_t *d, void *out)
{
	struct i16_list *l = out;

	if (!zcbor_list_start_decode(d)) {
		return false;
	}
	for (unsigned i = 0; i < l->n; i++) {
		if (!dec_i16(d, &l->out[i])) {
			return false;
		}
	}
	return zcbor_list_end_decode(d);
}

static bool dec_u16_list(zcbor_state_t *d, void *out)
{
	struct u16_list *l = out;

	if (!zcbor_list_start_decode(d)) {
		return false;
	}
	for (unsigned i = 0; i < l->n; i++) {
		if (!dec_u16(d, &l->out[i])) {
			return false;
		}
	}
	return zcbor_list_end_decode(d);
}

struct vlist {               /* a list of up to max, its length counted */
	void *out;
	unsigned max, n;
	bool wide;              /* u32, else u8 */
};

static bool dec_vlist(zcbor_state_t *d, void *out)
{
	struct vlist *l = out;

	if (!zcbor_list_start_decode(d)) {
		return false;
	}
	for (l->n = 0; !zcbor_array_at_end(d); l->n++) {
		if (l->n >= l->max ||
		    !(l->wide ? dec_u32(d, (uint32_t *)l->out + l->n) :
				dec_u8(d, (uint8_t *)l->out + l->n))) {
			return false;
		}
	}
	return zcbor_list_end_decode(d);
}

/* the map read, a field unknown skipped; an empty body is an empty map; false when malformed */
static bool decode_map(zcbor_state_t *d, struct field *fields, size_t n)
{
	if (d->payload >= d->payload_end) {
		return true;
	}
	if (!zcbor_map_start_decode(d)) {
		return false;
	}
	while (!zcbor_array_at_end(d)) {
		struct zcbor_string key;
		bool known = false;

		if (!zcbor_tstr_decode(d, &key)) {
			return false;
		}
		for (size_t i = 0; i < n; i++) {
			if (key.len == strlen(fields[i].key) &&
			    memcmp(key.value, fields[i].key, key.len) == 0) {
				if (fields[i].found || !fields[i].dec(d, fields[i].out)) {
					return false;    /* a key twice is malformed */
				}
				fields[i].found = true;
				known = true;
				break;
			}
		}
		if (!known && !zcbor_any_skip(d, NULL)) {
			return false;
		}
	}
	return zcbor_map_end_decode(d);
}

static bool all_found(const struct field *fields, size_t n)
{
	for (size_t i = 0; i < n; i++) {
		if (!fields[i].found) {
			return false;
		}
	}
	return true;
}

#define FIELDS(f) f, sizeof(f) / sizeof((f)[0])

/* ---- the answer's pairs --------------------------------------------------------------------- */

static bool put_u(zcbor_state_t *e, const char *key, uint32_t v)
{
	return zcbor_tstr_encode_ptr(e, key, strlen(key)) && zcbor_uint32_put(e, v);
}

static bool put_i(zcbor_state_t *e, const char *key, int32_t v)
{
	return zcbor_tstr_encode_ptr(e, key, strlen(key)) && zcbor_int32_put(e, v);
}

static bool put_bool(zcbor_state_t *e, const char *key, bool v)
{
	return zcbor_tstr_encode_ptr(e, key, strlen(key)) && zcbor_bool_put(e, v);
}

static bool put_bstr(zcbor_state_t *e, const char *key, const uint8_t *v, size_t n)
{
	return zcbor_tstr_encode_ptr(e, key, strlen(key)) &&
	       zcbor_bstr_encode_ptr(e, (const char *)v, n);
}

static bool put_tstr(zcbor_state_t *e, const char *key, const char *v, size_t n)
{
	return zcbor_tstr_encode_ptr(e, key, strlen(key)) && zcbor_tstr_encode_ptr(e, v, n);
}

/* the chip's ID as b(8), little-endian as the HERE and the record carry it */
static bool put_chip(zcbor_state_t *e, const char *key, uint64_t chip)
{
	uint8_t b[8];

	for (int i = 0; i < 8; i++) {
		b[i] = (uint8_t)(chip >> (8 * i));
	}
	return put_bstr(e, key, b, 8);
}

static uint64_t chip_of(const uint8_t b[8])
{
	uint64_t chip = 0;

	for (int i = 7; i >= 0; i--) {
		chip = (chip << 8) | b[i];
	}
	return chip;
}

/* a code from the ops: a group's own written as err, Zephyr's returned */
static int answer_rc(zcbor_state_t *e, int rc)
{
	if (STRELKA_RC_IS_OWN(rc)) {
		bool ok = zcbor_tstr_put_lit(e, "err") && zcbor_map_start_encode(e, 2) &&
			  put_u(e, "group", SMP_GROUP_STRELKA) &&
			  put_u(e, "rc", (uint32_t)(rc - 256)) && zcbor_map_end_encode(e, 2);

		return ok ? SMP_ERR_OK : SMP_ERR_TOO_LARGE;
	}
	return rc;
}

#define ENCODED(ok) ((ok) ? SMP_ERR_OK : SMP_ERR_TOO_LARGE)

/* ---- the commands --------------------------------------------------------------------------- */

static int h_info(zcbor_state_t *e, const struct strelka_ops *ops, void *ctx)
{
	struct strelka_info i;
	int rc;
	bool ok;

	memset(&i, 0, sizeof(i));
	rc = ops->info(&i, ctx);
	if (rc) {
		return answer_rc(e, rc);
	}
	ok = put_chip(e, "chip", i.chip) && put_u(e, "n", i.n) &&
	     put_u(e, "who", WHO_KIND(i.who) >> 6) &&     /* 0 a Povodok, 2 a Belka */
	     (WHO_KIND(i.who) != WHO_BELKA || put_u(e, "kind", i.kind)) &&
	     zcbor_tstr_put_lit(e, "fw") && zcbor_list_start_encode(e, 3) &&
	     zcbor_uint32_put(e, i.fw[0]) && zcbor_uint32_put(e, i.fw[1]) &&
	     zcbor_uint32_put(e, i.fw[2]) && zcbor_list_end_encode(e, 3) &&
	     put_bstr(e, "build", i.build, 4) && put_u(e, "sensor", i.sensor) &&
	     zcbor_tstr_put_lit(e, "card") && zcbor_map_start_encode(e, 4) &&
	     put_bool(e, "in", i.card_in) && put_u(e, "mb", i.card_mb) &&
	     put_u(e, "free", i.card_free_mb) && put_u(e, "fs", i.card_fs) &&
	     zcbor_map_end_encode(e, 4) &&
	     zcbor_tstr_put_lit(e, "cell") && zcbor_map_start_encode(e, 2) &&
	     put_u(e, "pct", i.cell_pct) && put_u(e, "mv", i.cell_mv) &&
	     zcbor_map_end_encode(e, 2) &&
	     put_i(e, "temp", i.temp_centi) && put_u(e, "state", i.state) &&
	     put_u(e, "fault", i.fault) && put_u(e, "cal", i.cal_time) &&
	     (i.label == 0 || put_u(e, "label", i.label));
	return ENCODED(ok);
}

/* the session's accelerometer ranges: 16 or 32, and the hoof's 64 to 320 (COMMANDS.md, 64/1); the
 * unit refuses one its sensor does not have */
/* every range a sensor of the set has, the unit itself refusing one its own has not: the
 * accelerometer ±2 g to ±320 g, the gyro ±125 to ±4 000 °/s in whole degrees */
static bool acc_ok(uint16_t g)
{
	return g == 2 || g == 4 || g == 8 || g == 16 || g == 32 || g == 64 || g == 128 || g == 256 ||
	       g == 320;
}

static bool gyro_ok(uint16_t dps)
{
	return dps == 125 || dps == 250 || dps == 500 || dps == 1000 || dps == 2000 || dps == 4000;
}

static int h_session(zcbor_state_t *d, zcbor_state_t *e, const struct strelka_ops *ops, void *ctx)
{
	struct strelka_session s;
	struct bstr_fixed units = { s.units, UNITS_BYTES }, kinds = { s.kinds, KINDS_BYTES };
	struct field f[] = {
		{ "s", dec_u16, &s.s, false }, { "rate", dec_u16, &s.rate_hz, false }, { "n", dec_u8, &s.n, false },
		{ "acc", dec_u16, &s.acc_g, false }, { "gyro", dec_u16, &s.gyro_dps, false },
		{ "live", dec_u8, &s.live, false }, { "stop", dec_u16, &s.stop_s, false },
		{ "t", dec_u64, &s.t_us, false }, { "tz", dec_i16, &s.tz_min, false }, { "p", dec_u32, &s.p, false },
		{ "net", dec_bool, &s.net, false }, { "off", dec_u16, &s.off_s, false },
		{ "units", dec_bstr_fixed, &units, false }, { "kinds", dec_bstr_fixed, &kinds, false },
		{ "hg", dec_u16, &s.hg, false },
	};

	memset(&s, 0, sizeof(s));
	s.stop_s = LINK_STOP_S_DEFAULT;
	s.off_s = LINK_OFF_S_DEFAULT;
	if (!decode_map(d, FIELDS(f)) || !all_found(f, 6)) {
		return SMP_ERR_INVAL;
	}
	s.p_given = f[9].found;
	/* the units chosen; both absent, every unit — Povodok without a phone, the tools */
	s.units_given = f[12].found;
	if (f[13].found && !f[12].found) {
		return SMP_ERR_INVAL;
	}
	/* N, the samples summed into a step: 1–10, and 1 from the raw rates on, 4 kHz, where each
	 * sample is kept as it is (FIRMWARE.md, The principle) */
	if (s.rate_hz == 0 || s.n == 0 || s.n > STRELKA_N_MAX ||
	    (s.rate_hz >= STRELKA_RAW_FROM_HZ && s.n != 1) || !acc_ok(s.acc_g) ||
	    !gyro_ok(s.gyro_dps) || !live_session_code_ok(s.live) || s.stop_s == 0 ||
	    s.off_s == 0) {
		return SMP_ERR_INVAL;
	}
	/* both channels: the low-g at ±16 g at most beside the high-g's range above it */
	if (s.hg && (s.hg <= 16 || !acc_ok(s.hg) || s.acc_g > 16)) {
		return SMP_ERR_INVAL;
	}
	return answer_rc(e, ops->session(&s, ctx));
}

static int h_sessions(zcbor_state_t *d, zcbor_state_t *e, const struct strelka_ops *ops, void *ctx)
{
	uint32_t from = 0;
	struct field f[] = { { "from", dec_u32, &from, false } };
	/* static: some 0.9 KB, too much for MCUmgr's work queue's stack, whose one thread
	 * answers one request at a time */
	static struct strelka_session_entry list[STRELKA_SESSIONS_A_PAGE];
	unsigned n = 0;
	bool more = false, ok;
	int rc;

	if (!decode_map(d, FIELDS(f))) {
		return SMP_ERR_INVAL;
	}
	rc = ops->sessions(from, list, STRELKA_SESSIONS_A_PAGE, &n, &more, ctx);
	if (rc) {
		return answer_rc(e, rc);
	}
	ok = zcbor_tstr_put_lit(e, "list") && zcbor_list_start_encode(e, STRELKA_SESSIONS_A_PAGE);
	for (unsigned i = 0; ok && i < n; i++) {
		ok = zcbor_map_start_encode(e, 7) && put_u(e, "s", list[i].s) &&
		     put_tstr(e, "file", list[i].file, strnlen(list[i].file, STRELKA_FILE_NAME_MAX)) &&
		     put_u(e, "steps", list[i].steps) && put_u(e, "blocks", list[i].blocks) &&
		     put_u(e, "p0", list[i].p0) && put_u(e, "end", list[i].end) &&
		     zcbor_tstr_put_lit(e, "bytes") && zcbor_uint64_put(e, list[i].bytes) &&
		     zcbor_map_end_encode(e, 7);
	}
	ok = ok && zcbor_list_end_encode(e, STRELKA_SESSIONS_A_PAGE) && put_bool(e, "more", more);
	return ENCODED(ok);
}

static bool put_cal(zcbor_state_t *e, const struct strelka_cal *c)
{
	bool ok = zcbor_tstr_put_lit(e, "acc") && zcbor_list_start_encode(e, 6);

	for (unsigned i = 0; ok && i < 6; i++) {
		ok = zcbor_int32_put(e, c->acc[i]);
	}
	ok = ok && zcbor_list_end_encode(e, 6) && zcbor_tstr_put_lit(e, "gscale") &&
	     zcbor_list_start_encode(e, 3);
	for (unsigned i = 0; ok && i < 3; i++) {
		ok = zcbor_uint32_put(e, c->gscale[i]);
	}
	ok = ok && zcbor_list_end_encode(e, 3) && zcbor_tstr_put_lit(e, "gzero") &&
	     zcbor_list_start_encode(e, 3);
	for (unsigned i = 0; ok && i < 3; i++) {
		ok = zcbor_int32_put(e, c->gzero[i]);
	}
	ok = ok && zcbor_list_end_encode(e, 3) && zcbor_tstr_put_lit(e, "range") &&
	     zcbor_list_start_encode(e, 2);
	for (unsigned i = 0; ok && i < 2; i++) {
		ok = zcbor_uint32_put(e, c->range[i]);
	}
	ok = ok && zcbor_list_end_encode(e, 2) && put_i(e, "temp", c->temp) && put_u(e, "t", c->t);
	bool hg = c->hg_range != 0;

	for (unsigned i = 0; i < 6; i++) {
		hg = hg || c->hg[i] != 0;
	}
	if (ok && hg) {                          /* the high-g channel's, where it was calibrated */
		ok = zcbor_tstr_put_lit(e, "hg") && zcbor_list_start_encode(e, 6);
		for (unsigned i = 0; ok && i < 6; i++) {
			ok = zcbor_int32_put(e, c->hg[i]);
		}
		ok = ok && zcbor_list_end_encode(e, 6) && put_u(e, "hgrange", c->hg_range);
	}
	return ok;
}

static int h_cal(uint8_t op, zcbor_state_t *d, zcbor_state_t *e, const struct strelka_ops *ops,
		 void *ctx)
{
	struct strelka_cal c;
	int rc;

	memset(&c, 0, sizeof(c));
	if (op == SMP_OP_READ) {
		rc = ops->cal_read(&c, ctx);
		return rc ? answer_rc(e, rc) : ENCODED(put_cal(e, &c));
	}
	{
		struct i16_list acc = { c.acc, 6 }, gzero = { c.gzero, 3 }, hg = { c.hg, 6 };
		struct u16_list gscale = { c.gscale, 3 }, range = { c.range, 2 };
		struct field f[] = {
			{ "acc", dec_i16_list, &acc, false }, { "gscale", dec_u16_list, &gscale, false },
			{ "gzero", dec_i16_list, &gzero, false }, { "temp", dec_i16, &c.temp, false },
			{ "t", dec_u32, &c.t, false },
			{ "range", dec_u16_list, &range, false },    /* absent, the session's own */
			{ "hg", dec_i16_list, &hg, false },          /* absent, no high-g channel */
			{ "hgrange", dec_u16, &c.hg_range, false },
		};

		if (!decode_map(d, FIELDS(f)) || !all_found(f, 5)) {
			return SMP_ERR_INVAL;
		}
	}
	return answer_rc(e, ops->cal_write(&c, ctx));
}

static int h_calibrate(uint8_t op, zcbor_state_t *d, zcbor_state_t *e,
		       const struct strelka_ops *ops, void *ctx)
{
	struct strelka_calibrate q = { 0 };
	struct strelka_cal c;
	uint8_t face = 0, got = 0;
	bool done = false;
	int rc;

	if (op == SMP_OP_READ) {
		memset(&c, 0, sizeof(c));
		rc = ops->calibrated(&face, &got, &done, &c, ctx);
		if (rc) {
			return answer_rc(e, rc);
		}
		return ENCODED(put_u(e, "face", face) && put_u(e, "got", got) &&
			       (!done || put_cal(e, &c)));
	}
	struct field f[] = {
		{ "face", dec_u8, &q.face, false }, { "acc", dec_u16, &q.acc_g, false },
		{ "gyro", dec_u16, &q.gyro_dps, false }, { "t", dec_u32, &q.t, false },
		{ "hg", dec_u16, &q.hg, false },          /* absent, the high-g channel not kept */
	};

	if (!decode_map(d, FIELDS(f)) || !all_found(f, 1) || q.face > 5 ||
	    (q.face == 0 && !all_found(f, 4)) || (q.hg && (q.hg <= 16 || !acc_ok(q.hg)))) {
		return SMP_ERR_INVAL;
	}
	return answer_rc(e, ops->calibrate(&q, ctx));
}

static int h_blink(zcbor_state_t *d, zcbor_state_t *e, const struct strelka_ops *ops, void *ctx)
{
	uint32_t s = 0;
	struct field f[] = { { "s", dec_u32, &s, false } };

	if (!decode_map(d, FIELDS(f)) || !all_found(FIELDS(f))) {
		return SMP_ERR_INVAL;
	}
	return answer_rc(e, ops->blink(s, ctx));
}

static int h_card(zcbor_state_t *d, zcbor_state_t *e, const struct strelka_ops *ops, void *ctx)
{
	uint8_t what = 0;
	struct field f[] = { { "do", dec_u8, &what, false } };

	if (!decode_map(d, FIELDS(f)) || !all_found(FIELDS(f)) || what < 1 || what > 3) {
		return SMP_ERR_INVAL;
	}
	return answer_rc(e, ops->card(what, ctx));
}

static int h_key(zcbor_state_t *d, zcbor_state_t *e, const struct strelka_ops *ops, void *ctx)
{
	uint8_t pub[32], out[32];
	struct bstr_fixed pub_f = { pub, 32 };
	struct field f[] = { { "pub", dec_bstr_fixed, &pub_f, false } };
	int rc;

	if (!decode_map(d, FIELDS(f)) || !all_found(FIELDS(f))) {
		return SMP_ERR_INVAL;
	}
	rc = ops->key(pub, out, ctx);
	return rc ? answer_rc(e, rc) : ENCODED(put_bstr(e, "pub", out, 32));
}

static int h_join(zcbor_state_t *d, zcbor_state_t *e, const struct strelka_ops *ops, void *ctx)
{
	struct strelka_join j;
	struct bstr_fixed addr = { j.addr, 4 }, key = { j.key, KEY_BYTES }, nonce = { j.nonce, 13 },
			  mic = { j.mic, 4 };
	struct field f[] = {
		{ "n", dec_u8, &j.n, false }, { "addr", dec_bstr_fixed, &addr, false }, { "ch", dec_u8, &j.ch, false },
		{ "key", dec_bstr_fixed, &key, false }, { "nonce", dec_bstr_fixed, &nonce, false },
		{ "mic", dec_bstr_fixed, &mic, false },
	};

	memset(&j, 0, sizeof(j));
	if (!decode_map(d, FIELDS(f)) || !all_found(FIELDS(f)) || j.n < 1 ||
	    j.n > STRELKA_BELKAS_MAX || j.ch >= STRELKA_SET_CHANNELS) {
		return SMP_ERR_INVAL;
	}
	return answer_rc(e, ops->join(&j, ctx));
}

static int h_bool(const char *key, zcbor_state_t *d, zcbor_state_t *e,
		  int (*op)(bool, void *), void *ctx)
{
	bool v = false;
	struct field f[] = { { key, dec_bool, &v, false } };

	if (!decode_map(d, FIELDS(f)) || !all_found(FIELDS(f))) {
		return SMP_ERR_INVAL;
	}
	return answer_rc(e, op(v, ctx));
}

static int h_live(zcbor_state_t *d, zcbor_state_t *e, const struct strelka_ops *ops, void *ctx)
{
	uint8_t code = 0;
	struct field f[] = { { "live", dec_u8, &code, false } };

	if (!decode_map(d, FIELDS(f)) || !all_found(FIELDS(f)) || !live_session_code_ok(code)) {
		return SMP_ERR_INVAL;
	}
	return answer_rc(e, ops->live(code, ctx));
}

static int h_found(zcbor_state_t *e, const struct strelka_ops *ops, void *ctx)
{
	struct strelka_found list[STRELKA_FOUND_MAX];
	unsigned n = 0;
	int rc = ops->found(list, STRELKA_FOUND_MAX, &n, ctx);
	bool ok;

	if (rc) {
		return answer_rc(e, rc);
	}
	ok = zcbor_tstr_put_lit(e, "found") && zcbor_list_start_encode(e, STRELKA_FOUND_MAX);
	for (unsigned i = 0; ok && i < n; i++) {
		ok = zcbor_map_start_encode(e, 3) && put_chip(e, "chip", list[i].chip) &&
		     put_i(e, "rssi", list[i].rssi) && put_u(e, "ago", list[i].ago_s) &&
		     zcbor_map_end_encode(e, 3);
	}
	return ENCODED(ok && zcbor_list_end_encode(e, STRELKA_FOUND_MAX));
}

static int h_take(zcbor_state_t *d, zcbor_state_t *e, const struct strelka_ops *ops, void *ctx)
{
	uint8_t chip[8], n = 0;
	struct bstr_fixed chip_f = { chip, 8 };
	struct field f[] = { { "chip", dec_bstr_fixed, &chip_f, false }, { "n", dec_u8, &n, false } };

	if (!decode_map(d, FIELDS(f)) || !all_found(FIELDS(f)) || n < 1 || n > STRELKA_BELKAS_MAX) {
		return SMP_ERR_INVAL;
	}
	return answer_rc(e, ops->take(chip_of(chip), n, ctx));
}

static int h_set(zcbor_state_t *e, const struct strelka_ops *ops, void *ctx)
{
	static struct strelka_set set;    /* 63 Belkas' lines: too much for a stack */
	int rc;
	bool ok;

	memset(&set, 0, sizeof(set));
	rc = ops->set(&set, ctx);
	if (rc) {
		return answer_rc(e, rc);
	}
	ok = zcbor_tstr_put_lit(e, "belkas") && zcbor_list_start_encode(e, STRELKA_BELKAS_MAX);
	for (unsigned i = 0; ok && i < set.n && i < STRELKA_BELKAS_MAX; i++) {
		const struct strelka_set_belka *b = &set.belka[i];

		ok = zcbor_map_start_encode(e, 8) && put_u(e, "n", b->n) &&
		     put_chip(e, "chip", b->chip) && put_u(e, "ago", b->ago) && put_u(e, "by", b->by) &&
		     put_u(e, "state", b->state) && put_u(e, "fault", b->fault) &&
		     (!b->rc_known || put_u(e, "rc", b->rc)) &&
		     (!b->esb_known || put_u(e, "esb", b->esb)) &&
		     zcbor_map_end_encode(e, 8);
	}
	ok = ok && zcbor_list_end_encode(e, STRELKA_BELKAS_MAX) &&
	     put_u(e, "povodoks", set.povodoks) && put_u(e, "ch", set.ch) &&
	     put_u(e, "spare", set.spare);
	return ENCODED(ok);
}

static bool put_i8_list(zcbor_state_t *e, const int8_t *v, unsigned n)
{
	bool ok = zcbor_list_start_encode(e, n);

	for (unsigned i = 0; ok && i < n; i++) {
		ok = zcbor_int32_put(e, v[i]);
	}
	return ok && zcbor_list_end_encode(e, n);
}

/* a Belka's line: its items decoded as PRINCIPLE.md has them, an item unknown left out */
static bool put_diag_belka(zcbor_state_t *e, const struct strelka_diag_belka *b)
{
	const uint16_t *it = b->item;
	const bool *k = b->known;
	bool ok = zcbor_map_start_encode(e, 16) && put_u(e, "n", b->n) &&
		  (b->rssi == REC_NO_SIGNAL || put_i(e, "rssi", b->rssi)) && put_u(e, "ago", b->ago);

	if (ok && k[ITEM_CELL_TEMP]) {
		ok = put_u(e, "cell", ITEM_HIGH(it[ITEM_CELL_TEMP])) &&
		     put_i(e, "temp", (int8_t)ITEM_LOW(it[ITEM_CELL_TEMP]));
	}
	if (ok && k[ITEM_CELL_MV]) {
		ok = put_u(e, "mv", it[ITEM_CELL_MV]);
	}
	if (ok && k[ITEM_CARD]) {
		ok = put_u(e, "free", ITEM_HIGH(it[ITEM_CARD])) &&
		     put_u(e, "dropped", ITEM_LOW(it[ITEM_CARD]));
	}
	if (ok && k[ITEM_SYNCS]) {
		ok = put_i(e, "sync", (int8_t)ITEM_HIGH(it[ITEM_SYNCS])) &&
		     put_u(e, "missed", ITEM_LOW(it[ITEM_SYNCS]));
	}
	if (ok && k[ITEM_OFFSET]) {
		ok = put_i(e, "offset", (int16_t)it[ITEM_OFFSET]);
	}
	if (ok && k[ITEM_OUT]) {
		ok = zcbor_tstr_put_lit(e, "out") && zcbor_list_start_encode(e, 2) &&
		     zcbor_uint32_put(e, ITEM_HIGH(it[ITEM_OUT])) &&
		     zcbor_uint32_put(e, ITEM_LOW(it[ITEM_OUT])) && zcbor_list_end_encode(e, 2);
	}
	if (ok && k[ITEM_CHANNEL]) {
		ok = put_u(e, "ch", ITEM_MEASURED(it[ITEM_CHANNEL])) &&
		     put_i(e, "noise", (int8_t)ITEM_LOW(it[ITEM_CHANNEL]));
	}
	return ok && zcbor_map_end_encode(e, 16);
}

static int h_diag(zcbor_state_t *d, zcbor_state_t *e, const struct strelka_ops *ops, void *ctx)
{
	static struct strelka_diag_band band;
	struct strelka_diag_belka list[STRELKA_DIAG_A_PAGE];
	uint32_t from = 0;
	unsigned n = 0;
	bool more = false, ok;
	struct field f[] = { { "from", dec_u32, &from, false } };
	int rc;

	if (!decode_map(d, FIELDS(f))) {
		return SMP_ERR_INVAL;
	}
	memset(&band, 0, sizeof(band));
	memset(list, 0, sizeof(list));
	rc = ops->diag(from, &band, list, STRELKA_DIAG_A_PAGE, &n, &more, ctx);
	if (rc) {
		return answer_rc(e, rc);
	}
	ok = zcbor_tstr_put_lit(e, "belkas") && zcbor_list_start_encode(e, STRELKA_DIAG_A_PAGE);
	for (unsigned i = 0; ok && i < n && i < STRELKA_DIAG_A_PAGE; i++) {
		ok = put_diag_belka(e, &list[i]);
	}
	ok = ok && zcbor_list_end_encode(e, STRELKA_DIAG_A_PAGE) && put_bool(e, "more", more);
	if (ok && from == 0) {
		ok = put_u(e, "ch", band.ch) && put_u(e, "spare", band.spare) &&
		     zcbor_tstr_put_lit(e, "margin") &&
		     zcbor_list_start_encode(e, STRELKA_POVODOKS_MAX);
		for (unsigned i = 0; ok && i < STRELKA_POVODOKS_MAX; i++) {
			ok = zcbor_uint32_put(e, band.margin[i]);
		}
		ok = ok && zcbor_list_end_encode(e, STRELKA_POVODOKS_MAX) &&
		     zcbor_tstr_put_lit(e, "noise") &&
		     zcbor_list_start_encode(e, STRELKA_POVODOKS_MAX);
		for (unsigned i = 0; ok && i < STRELKA_POVODOKS_MAX; i++) {
			ok = put_i8_list(e, band.noise[i], STRELKA_CHANNELS);
		}
		ok = ok && zcbor_list_end_encode(e, STRELKA_POVODOKS_MAX) &&
		     zcbor_tstr_put_lit(e, "bnoise") && put_i8_list(e, band.bnoise, STRELKA_CHANNELS);
	}
	return ENCODED(ok);
}

static int h_drop(zcbor_state_t *d, zcbor_state_t *e, const struct strelka_ops *ops, void *ctx)
{
	uint8_t n = 0;
	struct field f[] = { { "n", dec_u8, &n, false } };

	if (!decode_map(d, FIELDS(f)) || !all_found(FIELDS(f)) || n < 1 || n > STRELKA_BELKAS_MAX) {
		return SMP_ERR_INVAL;
	}
	return answer_rc(e, ops->drop(n, ctx));
}

/* 64/26: a page of the boot log, its records as they are kept, and whether more lie behind */
static int h_boot(zcbor_state_t *d, zcbor_state_t *e, const struct strelka_ops *ops, void *ctx)
{
	uint8_t recs[BOOT_A_PAGE * BOOTLOG_BYTES];
	uint32_t from = 0;
	unsigned n = 0;
	bool more = false;
	struct field f[] = { { "from", dec_u32, &from, false } };
	int rc;

	if (!decode_map(d, FIELDS(f))) {
		return SMP_ERR_INVAL;
	}
	rc = ops->boot(from, recs, BOOT_A_PAGE, &n, &more, ctx);
	if (rc) {
		return answer_rc(e, rc);
	}
	if (n > BOOT_A_PAGE) {
		n = BOOT_A_PAGE;
	}
	return ENCODED(put_bstr(e, "recs", recs, n * BOOTLOG_BYTES) && put_bool(e, "more", more));
}

/* the lock's MAC checked against the application's public key agreed with the pair begun at the
 * nonce's reading; the agreed secret, the SHA-256 of X25519's, left in `secret` */
static int mac_with(const struct strelka_ops *ops, struct smp_lock *lock, void *ctx,
		    const uint8_t pub[32], const uint8_t mac[SMP_MAC_BYTES], uint8_t secret[32])
{
	uint8_t hash[32];
	int rc = ops->password_hash(hash, ctx);

	if (rc) {
		return rc;
	}
	if (!lock->nonce_set || strelka_x25519_agree(&lock->pair, pub, secret)) {
		lock->nonce_set = false;
		return SMP_ERR_ACCESS;
	}
	return smp_lock_check(lock, hash, secret, mac) ? SMP_ERR_OK : SMP_ERR_ACCESS;
}

/* the MAC owed for the nonce and the secret, as 64/16 and 64/17 take it: the application's public
 * key agreed with the pair begun at the nonce's reading */
static int mac_checked(zcbor_state_t *d, const struct strelka_ops *ops, struct smp_lock *lock,
		       void *ctx, uint8_t new_hash[32], bool *new_given)
{
	uint8_t mac[SMP_MAC_BYTES], hash[32], pub[32], secret[32];
	struct bstr_fixed mac_f = { mac, SMP_MAC_BYTES }, new_f = { new_hash, 32 },
			  pub_f = { pub, 32 };
	struct field f[] = { { "mac", dec_bstr_fixed, &mac_f, false },
			     { "new", dec_bstr_fixed, &new_f, false },
			     { "pub", dec_bstr_fixed, &pub_f, false } };
	int rc;

	if (!decode_map(d, FIELDS(f)) || !f[0].found || !f[2].found) {
		return SMP_ERR_INVAL;
	}
	if (new_given) {
		*new_given = f[1].found;
	}
	rc = ops->password_hash(hash, ctx);
	if (rc) {
		return rc;
	}
	if (!lock->nonce_set || strelka_x25519_agree(&lock->pair, pub, secret)) {
		lock->nonce_set = false;
		return SMP_ERR_ACCESS;
	}
	return smp_lock_check(lock, hash, secret, mac) ? SMP_ERR_OK : SMP_ERR_ACCESS;
}

static int h_auth(uint8_t op, zcbor_state_t *d, zcbor_state_t *e, const struct strelka_ops *ops,
		  struct smp_lock *lock, void *ctx)
{
	int rc;

	if (lock == NULL || ops->password_hash == NULL) {
		return SMP_ERR_NOTSUP;
	}
	if (op == SMP_OP_READ) {
		uint8_t pub[32], priv[32];
		int bad;

		/* the nonce, and the unit's own long-term pair taken into this connection's lock
		 * (a fresh one where a unit has none): a second reading before the answer spends
		 * the first, another connection's touches nothing */
		if (strelka_random(lock->nonce, SMP_NONCE_BYTES) != 0) {
			return SMP_ERR_UNKNOWN;
		}
		if (ops->identity != NULL) {
			bad = ops->identity(priv, ctx) || strelka_x25519_import(&lock->pair, priv, pub);
			memset(priv, 0, sizeof(priv));
		} else {
			bad = strelka_x25519_begin(&lock->pair, pub);
		}
		if (bad) {
			return SMP_ERR_UNKNOWN;
		}
		lock->nonce_set = true;
		return ENCODED(put_bstr(e, "nonce", lock->nonce, SMP_NONCE_BYTES) &&
			       put_bstr(e, "pub", pub, 32));
	}
	rc = mac_checked(d, ops, lock, ctx, NULL, NULL);
	if (rc == SMP_ERR_OK) {
		lock->open = true;
		lock->failures = 0;
	} else if (rc == SMP_ERR_ACCESS && lock->failures < UINT8_MAX) {
		lock->failures++;                /* the transport slows the answer, closes at three */
	}
	lock->fresh = rc == SMP_ERR_OK;  /* for the next frame: 64/5 and 64/7 need it */
	return rc;
}

static int h_password(zcbor_state_t *d, zcbor_state_t *e, const struct strelka_ops *ops,
		      struct smp_lock *lock, void *ctx)
{
	uint8_t new_hash[32];
	bool new_given = false;
	int rc;

	if (lock == NULL || ops->password_hash == NULL || ops->password_set == NULL) {
		return SMP_ERR_NOTSUP;
	}
	rc = mac_checked(d, ops, lock, ctx, new_hash, &new_given);
	if (rc) {
		return rc;
	}
	if (!new_given) {
		return SMP_ERR_INVAL;
	}
	return answer_rc(e, ops->password_set(new_hash, ctx));
}

/* 64/19: the set given to a Povodok — its number, the set's address, channel and key — under a
 * fresh lock of its own as 64/17 is, the key sealed by AES-CCM with the first 16 B of the secret
 * that lock agreed, so that it crosses no cable and no network open */
static int h_give(zcbor_state_t *d, zcbor_state_t *e, const struct strelka_ops *ops,
		  struct smp_lock *lock, void *ctx)
{
	uint8_t mac[SMP_MAC_BYTES], pub[32], secret[32], sealed[KEY_BYTES], nonce[13];
	uint8_t mic[TAG_BYTES];
	struct strelka_give g;
	struct bstr_fixed mac_f = { mac, SMP_MAC_BYTES }, pub_f = { pub, 32 },
			  addr_f = { g.addr, 4 }, key_f = { sealed, KEY_BYTES },
			  nonce_f = { nonce, 13 }, mic_f = { mic, TAG_BYTES };
	struct field f[] = {
		{ "pub", dec_bstr_fixed, &pub_f, false }, { "mac", dec_bstr_fixed, &mac_f, false },
		{ "n", dec_u8, &g.n, false }, { "addr", dec_bstr_fixed, &addr_f, false },
		{ "ch", dec_u8, &g.ch, false }, { "key", dec_bstr_fixed, &key_f, false },
		{ "nonce", dec_bstr_fixed, &nonce_f, false }, { "mic", dec_bstr_fixed, &mic_f, false },
		{ "label", dec_u16, &g.label, false },
	};
	int rc;

	if (lock == NULL || ops->password_hash == NULL) {
		return SMP_ERR_NOTSUP;
	}
	g.label = 0;                             /* optional: none given, none */
	if (!decode_map(d, FIELDS(f)) || !all_found(f, 8) || g.n > 3 ||
	    g.ch >= STRELKA_SET_CHANNELS || g.label > STRELKA_LABEL_MAX) {
		return SMP_ERR_INVAL;
	}
	rc = mac_with(ops, lock, ctx, pub, mac, secret);
	if (rc) {
		return rc;
	}
	if (strelka_ccm_decrypt(secret, nonce, NULL, 0, sealed, KEY_BYTES, g.key, mic)) {
		return SMP_ERR_ACCESS;
	}
	return answer_rc(e, ops->give(&g, ctx));
}

static int h_table(zcbor_state_t *d, zcbor_state_t *e, const struct strelka_ops *ops, void *ctx)
{
	struct strelka_table_piece p;
	struct zcbor_string csv = { 0 };
	struct field f[] = {
		{ "off", dec_u32, &p.off, false }, { "len", dec_u32, &p.len, false }, { "csv", dec_tstr, &csv, false },
	};

	memset(&p, 0, sizeof(p));
	if (!decode_map(d, FIELDS(f)) || !all_found(FIELDS(f)) || csv.len > STRELKA_TABLE_PIECE_MAX ||
	    p.off > p.len || csv.len > p.len - p.off) {    /* no wrap in 32 bits */
		return SMP_ERR_INVAL;
	}
	p.csv = csv.value;
	p.csv_len = csv.len;
	return answer_rc(e, ops->table(&p, ctx));
}

/* 64/21: the session, the Belkas, and each one's first byte and its part, as many as the
 * Belkas */
static int h_fetch(zcbor_state_t *d, zcbor_state_t *e, const struct strelka_ops *ops, void *ctx)
{
	struct strelka_fetch f;
	struct vlist belkas, from, part;
	struct field fields[] = {
		{ "s", dec_u16, &f.s, false },
		{ "belkas", dec_vlist, &belkas, false },
		{ "from", dec_vlist, &from, false },
		{ "part", dec_vlist, &part, false },
	};

	memset(&f, 0, sizeof(f));
	belkas = (struct vlist){ f.belka, STRELKA_BELKAS_MAX, 0, false };
	from = (struct vlist){ f.from, STRELKA_BELKAS_MAX, 0, true };
	part = (struct vlist){ f.part, STRELKA_BELKAS_MAX, 0, false };
	if (!decode_map(d, FIELDS(fields)) || !fields[0].found ||
	    (fields[2].found && (!fields[1].found || from.n != belkas.n)) ||
	    (fields[3].found && (!fields[1].found || part.n != belkas.n))) {
		return SMP_ERR_INVAL;
	}
	for (unsigned i = 0; i < belkas.n; i++) {
		if (f.belka[i] == 0 || f.belka[i] > STRELKA_BELKAS_MAX) {
			return SMP_ERR_INVAL;
		}
	}
	f.n = belkas.n;
	return answer_rc(e, ops->fetch(&f, ctx));
}

/* 64/25: the read, the unit's settings as its table names them; the write, the values given by
 * name, each within its limits or none kept */
static int h_settings(uint8_t op, zcbor_state_t *d, zcbor_state_t *e,
		      const struct strelka_ops *ops, void *ctx)
{
	uint8_t t[UNIT_TABLE_BYTES], kind = 0;
	int rc = ops->settings(t, &kind, ctx);
	bool ok;

	if (rc) {
		return answer_rc(e, rc);
	}
	if (op == SMP_OP_WRITE) {
		struct zcbor_string key;
		int64_t v;

		if (d->payload < d->payload_end) {           /* an empty body, nothing changed */
			if (!zcbor_map_start_decode(d)) {
				return SMP_ERR_INVAL;
			}
			while (!zcbor_array_at_end(d)) {
				if (!zcbor_tstr_decode(d, &key) || !zcbor_int64_decode(d, &v) ||
				    unit_table_set(t, (const char *)key.value, key.len, v, kind) < 0) {
					return SMP_ERR_INVAL;   /* unknown here, or out of its limits */
				}
			}
			if (!zcbor_map_end_decode(d)) {
				return SMP_ERR_INVAL;
			}
		}
		return answer_rc(e, ops->settings_write(t, ctx));
	}
	ok = zcbor_tstr_put_lit(e, "list") && zcbor_list_start_encode(e, UT_COUNT);
	for (unsigned i = 0; ok && i < UT_COUNT; i++) {
		const struct unit_table_entry *u = &unit_table[i];

		if (u->kinds & kind) {
			ok = zcbor_map_start_encode(e, 6) &&
			     put_tstr(e, "name", u->name, strlen(u->name)) &&
			     put_tstr(e, "unit", u->unit, strlen(u->unit)) && put_u(e, "min", u->min) &&
			     put_u(e, "max", u->max) && put_u(e, "def", u->def) &&
			     put_u(e, "v", unit_table_get(t, (enum unit_table_index)i)) &&
			     zcbor_map_end_encode(e, 6);
		}
	}
	ok = ok && zcbor_list_end_encode(e, UT_COUNT);
	return ENCODED(ok);
}

/* ---- the dispatch --------------------------------------------------------------------------- */

#define NEEDS(fn) do { if ((fn) == NULL) { return SMP_ERR_NOTSUP; } } while (0)

int strelka_mgmt_handle(uint8_t op, uint8_t id, zcbor_state_t *d, zcbor_state_t *e,
			const struct strelka_ops *ops, struct smp_lock *lock, void *ctx)
{
	bool read = op == SMP_OP_READ, write = op == SMP_OP_WRITE;

	if (!read && !write) {
		return SMP_ERR_INVAL;
	}
	switch (id) {
	case CMD_INFO:
		if (!read) { break; }
		NEEDS(ops->info);
		return h_info(e, ops, ctx);
	case CMD_SESSION:
		if (!write) { break; }
		NEEDS(ops->session);
		return h_session(d, e, ops, ctx);
	case CMD_SESSIONS:
		if (!read) { break; }
		NEEDS(ops->sessions);
		return h_sessions(d, e, ops, ctx);
	case CMD_CAL:
		if (read) {
			NEEDS(ops->cal_read);
		} else {
			NEEDS(ops->cal_write);
		}
		return h_cal(op, d, e, ops, ctx);
	case CMD_BLINK:
		if (!write) { break; }
		NEEDS(ops->blink);
		return h_blink(d, e, ops, ctx);
	case CMD_CARD:
		if (!write) { break; }
		NEEDS(ops->card);
		return h_card(d, e, ops, ctx);
	case CMD_OFF:
		if (!write) { break; }
		NEEDS(ops->off);
		return answer_rc(e, ops->off(ctx));
	case CMD_FORGET:
		if (!write) { break; }
		NEEDS(ops->forget);
		return answer_rc(e, ops->forget(ctx));
	case CMD_KEY:
		if (!write) { break; }
		NEEDS(ops->key);
		return h_key(d, e, ops, ctx);
	case CMD_JOIN:
		if (!write) { break; }
		NEEDS(ops->join);
		return h_join(d, e, ops, ctx);
	case CMD_RECORD:
		if (!write) { break; }
		NEEDS(ops->record);
		return h_bool("run", d, e, ops->record, ctx);
	case CMD_LIVE:
		if (!write) { break; }
		NEEDS(ops->live);
		return h_live(d, e, ops, ctx);
	case CMD_SEARCH:
		if (read) {
			NEEDS(ops->found);
			return h_found(e, ops, ctx);
		}
		NEEDS(ops->search);
		return h_bool("run", d, e, ops->search, ctx);
	case CMD_TAKE:
		if (!write) { break; }
		NEEDS(ops->take);
		return h_take(d, e, ops, ctx);
	case CMD_SET:
		if (!read) { break; }
		NEEDS(ops->set);
		return h_set(e, ops, ctx);
	case CMD_DROP:
		if (!write) { break; }
		NEEDS(ops->drop);
		return h_drop(d, e, ops, ctx);
	case CMD_AUTH:
		return h_auth(op, d, e, ops, lock, ctx);
	case CMD_PASSWORD:
		if (!write) { break; }
		return h_password(d, e, ops, lock, ctx);
	case CMD_TABLE:
		if (!write) { break; }
		NEEDS(ops->table);
		return h_table(d, e, ops, ctx);
	case CMD_GIVE:
		if (!write) { break; }
		NEEDS(ops->give);
		return h_give(d, e, ops, lock, ctx);
	case CMD_WORK:
		if (!write) { break; }
		NEEDS(ops->work);
		return answer_rc(e, ops->work(ctx));
	case CMD_FETCH:
		if (!write) { break; }
		NEEDS(ops->fetch);
		return h_fetch(d, e, ops, ctx);
	case CMD_MOVE:
		if (!write) { break; }
		NEEDS(ops->move);
		{
			uint8_t ch = 0xFF;
			struct field f[] = { { "ch", dec_u8, &ch, false } };

			if (!decode_map(d, FIELDS(f)) || !all_found(FIELDS(f)) ||
			    ch >= STRELKA_SET_CHANNELS) {
				return SMP_ERR_INVAL;
			}
			return answer_rc(e, ops->move(ch, ctx));
		}
	case CMD_DIAG:
		if (!read) { break; }
		NEEDS(ops->diag);
		return h_diag(d, e, ops, ctx);
	case CMD_BOOT:
		if (!read) { break; }
		NEEDS(ops->boot);
		return h_boot(d, e, ops, ctx);
	case CMD_CALIBRATE:
		if (read) {
			NEEDS(ops->calibrated);
		} else {
			NEEDS(ops->calibrate);
		}
		return h_calibrate(op, d, e, ops, ctx);
	case CMD_SETTINGS:
		NEEDS(ops->settings);
		if (write) {
			NEEDS(ops->settings_write);
		}
		return h_settings(op, d, e, ops, ctx);
	default:
		break;
	}
	return SMP_ERR_NOTSUP;
}

size_t strelka_mgmt_frame(const uint8_t *frame, size_t len, uint8_t *out, size_t cap,
			  const struct strelka_ops *ops, struct smp_lock *lock, void *ctx)
{
	struct smp_head h, rsp;
	int rc;

	if (len < SMP_HDR_BYTES || cap < SMP_HDR_BYTES + 4) {
		return 0;
	}
	smp_head_read(frame, &h);
	if (len != SMP_HDR_BYTES + h.len || (h.op != SMP_OP_READ && h.op != SMP_OP_WRITE)) {
		return 0;                        /* not a request: nothing answered */
	}
	if (h.version > SMP_VERSION) {
		return smp_error_frame(out, cap, &h, SMP_ERR_TOO_NEW);   /* 0 and 1 both taken, as
								     * Zephyr's own tools send 0 */
	}
	if (!smp_lock_passes(lock, &h)) {
		return smp_error_frame(out, cap, &h, SMP_ERR_ACCESS);
	}
	if (h.group != SMP_GROUP_STRELKA) {
		return smp_error_frame(out, cap, &h, SMP_ERR_NOTSUP);
	}
	{
		ZCBOR_STATE_D(d, 4, frame + SMP_HDR_BYTES, h.len, 1, 0);
		ZCBOR_STATE_E(e, 4, out + SMP_HDR_BYTES, cap - SMP_HDR_BYTES, 1);

		if (!zcbor_map_start_encode(e, 16)) {
			return 0;
		}
		rc = strelka_mgmt_handle(h.op, h.id, d, e, ops, lock, ctx);
		if (rc != SMP_ERR_OK) {
			return smp_error_frame(out, cap, &h, rc);
		}
		if (!zcbor_map_end_encode(e, 16)) {
			return smp_error_frame(out, cap, &h, SMP_ERR_TOO_LARGE);
		}
		smp_head_answer(&h, (uint16_t)(e->payload - (out + SMP_HDR_BYTES)), &rsp);
	}
	smp_head_write(out, &rsp);
	return SMP_HDR_BYTES + rsp.len;
}

/* ---- Povodok's own requests to a Belka over ESB (common/smp_round.c) ------------------------ */

/* the header written before a body encoded by `body`; the frame's length, 0 when it does not fit */
static size_t request(uint8_t *out, size_t cap, uint8_t op, uint8_t id, uint8_t seq,
		      bool (*body)(zcbor_state_t *e, const void *arg), const void *arg)
{
	struct smp_head h = { .op = op, .version = SMP_VERSION, .group = SMP_GROUP_STRELKA,
			      .seq = seq, .id = id };

	if (cap < SMP_HDR_BYTES + 1) {
		return 0;
	}
	{
		ZCBOR_STATE_E(e, 2, out + SMP_HDR_BYTES, cap - SMP_HDR_BYTES, 1);

		if (!zcbor_map_start_encode(e, 16) || !body(e, arg) ||
		    !zcbor_map_end_encode(e, 16)) {
			return 0;
		}
		h.len = (uint16_t)(e->payload - (out + SMP_HDR_BYTES));
	}
	smp_head_write(out, &h);
	return SMP_HDR_BYTES + h.len;
}

static bool body_none(zcbor_state_t *e, const void *arg)
{
	(void)e;
	(void)arg;
	return true;
}

static bool body_session(zcbor_state_t *e, const void *arg)
{
	const struct strelka_session *s = arg;

	return put_u(e, "s", s->s) && put_u(e, "rate", s->rate_hz) && put_u(e, "n", s->n) &&
	       put_u(e, "acc", s->acc_g) && put_u(e, "gyro", s->gyro_dps) &&
	       put_u(e, "live", s->live) && put_u(e, "stop", s->stop_s) &&
	       put_u(e, "off", s->off_s) && zcbor_tstr_put_lit(e, "t") &&
	       zcbor_uint64_put(e, s->t_us) && put_i(e, "tz", s->tz_min) &&
	       (!s->p_given || put_u(e, "p", s->p)) && put_bool(e, "net", s->net) &&
	       (!s->units_given || (put_bstr(e, "units", s->units, UNITS_BYTES) &&
				    put_bstr(e, "kinds", s->kinds, KINDS_BYTES))) &&
	       (s->hg == 0 || put_u(e, "hg", s->hg));
}

static bool body_table(zcbor_state_t *e, const void *arg)
{
	const struct strelka_table_piece *p = arg;

	return put_u(e, "off", p->off) && put_u(e, "len", p->len) &&
	       put_tstr(e, "csv", (const char *)p->csv, p->csv_len);
}

size_t strelka_info_request(uint8_t seq, uint8_t *out, size_t cap)
{
	return request(out, cap, SMP_OP_READ, CMD_INFO, seq, body_none, NULL);
}

size_t strelka_session_request(const struct strelka_session *s, uint8_t seq, uint8_t *out,
			       size_t cap)
{
	return request(out, cap, SMP_OP_WRITE, CMD_SESSION, seq, body_session, s);
}

size_t strelka_table_request(const struct strelka_table_piece *p, uint8_t seq, uint8_t *out,
			     size_t cap)
{
	return request(out, cap, SMP_OP_WRITE, CMD_TABLE, seq, body_table, p);
}

static bool body_key(zcbor_state_t *e, const void *arg)
{
	return put_bstr(e, "pub", arg, 32);
}

static bool body_join(zcbor_state_t *e, const void *arg)
{
	const struct strelka_join *j = arg;

	return put_u(e, "n", j->n) && put_bstr(e, "addr", j->addr, 4) && put_u(e, "ch", j->ch) &&
	       put_bstr(e, "key", j->key, KEY_BYTES) && put_bstr(e, "nonce", j->nonce, 13) &&
	       put_bstr(e, "mic", j->mic, 4);
}

size_t strelka_key_request(const uint8_t pub[32], uint8_t seq, uint8_t *out, size_t cap)
{
	return request(out, cap, SMP_OP_WRITE, CMD_KEY, seq, body_key, pub);
}

size_t strelka_join_request(const struct strelka_join *j, uint8_t seq, uint8_t *out, size_t cap)
{
	return request(out, cap, SMP_OP_WRITE, CMD_JOIN, seq, body_join, j);
}

/* the answer's code and what is asked of it — 64/0's chip, 64/8's key: {"rc": n},
 * {"err": {"group": g, "rc": n}} or none */
static int answer_read(const uint8_t *frame, size_t len, uint8_t id, uint8_t seq, uint64_t *chip,
		       uint8_t *pub)
{
	struct smp_head h;
	struct zcbor_string key;
	uint32_t rc = 0;
	bool has_chip = false, has_pub = false;

	if (len < SMP_HDR_BYTES) {
		return -1;
	}
	smp_head_read(frame, &h);
	if ((h.op != SMP_OP_READ_RSP && h.op != SMP_OP_WRITE_RSP) || h.group != SMP_GROUP_STRELKA ||
	    h.id != id || h.seq != seq || SMP_HDR_BYTES + (size_t)h.len != len) {
		return -1;                       /* not the answer to the request asked */
	}
	{
		ZCBOR_STATE_D(d, 3, frame + SMP_HDR_BYTES, h.len, 1, 0);

		if (!zcbor_map_start_decode(d)) {
			return -1;
		}
		while (!zcbor_array_at_end(d)) {
			bool ok;

			if (!zcbor_tstr_decode(d, &key)) {
				return -1;
			}
			if (key.len == 2 && memcmp(key.value, "rc", 2) == 0) {
				ok = zcbor_uint32_decode(d, &rc);
			} else if (key.len == 3 && memcmp(key.value, "err", 3) == 0) {
				struct field f[] = { { "group", dec_u32, &(uint32_t){ 0 }, false },
						     { "rc", dec_u32, &rc, false } };

				ok = decode_map(d, FIELDS(f)) && all_found(FIELDS(f));
			} else if (key.len == 4 && memcmp(key.value, "chip", 4) == 0 &&
				   chip != NULL) {
				uint8_t b[8];
				struct bstr_fixed bf = { b, 8 };

				ok = has_chip = dec_bstr_fixed(d, &bf);
				if (ok) {
					*chip = chip_of(b);
				}
			} else if (key.len == 3 && memcmp(key.value, "pub", 3) == 0 && pub != NULL) {
				struct bstr_fixed bf = { pub, 32 };

				ok = has_pub = dec_bstr_fixed(d, &bf);
			} else {
				ok = zcbor_any_skip(d, NULL);
			}
			if (!ok) {
				return -1;
			}
		}
	}
	if (rc == 0 && ((chip != NULL && !has_chip) || (pub != NULL && !has_pub))) {
		return -1;                       /* 64/0 without its chip, 64/8 without its key */
	}
	return rc > 255 ? 255 : (int)rc;
}

int strelka_answer(const uint8_t *frame, size_t len, uint8_t id, uint8_t seq, uint64_t *chip)
{
	return answer_read(frame, len, id, seq, chip, NULL);
}

int strelka_key_answer(const uint8_t *frame, size_t len, uint8_t seq, uint8_t pub[32])
{
	return answer_read(frame, len, CMD_KEY, seq, NULL, pub);
}
