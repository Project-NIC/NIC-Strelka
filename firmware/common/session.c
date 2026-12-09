#include <string.h>
#include "session.h"

static int to_out(void *ctx, const uint8_t block[MUF_BLOCK])
{
	struct session *s = ctx;

	s->out(block, s->ctx);
	return 0;
}

static void put16(uint8_t *at, uint16_t v)
{
	at[0] = (uint8_t)v;
	at[1] = (uint8_t)(v >> 8);
}

void session_begin(struct session *s, const struct rec_session *cfg, const char *table,
		   session_out_t out, void *ctx)
{
	struct muf_head h;
	struct muf_stream st[5];
	struct muf_group g[REC_GROUPS_MAX];
	uint8_t constants[REC_CONST_BYTES];
	unsigned n_st, n_g, k = 0;

	memset(s, 0, sizeof(*s));
	s->cfg = *cfg;
	s->out = out;
	s->ctx = ctx;
	rec_head(&h, cfg);
	n_st = rec_streams(st, cfg);
	n_g = rec_groups(g, cfg);
	rec_constants(constants, cfg);
	s->data = (uint8_t)k++;                  /* the order rec_streams gives */
	s->hg = cfg->imu.hg_range ? (uint8_t)k++ : 0xFFu;
	s->info = (uint8_t)k++;
	s->slow = (uint8_t)k;
	s->open = muf_begin(&s->w, to_out, s, &h, st, n_st, g, n_g, table, constants, NULL, 0) == 0;
}

/* a reading never the value MUF takes for one lost: the sensor's −32 768 is −32 767 here, a step
 * lost whole keeping its six */
static void clip3(uint8_t *to, const int16_t *v, bool lost)
{
	for (int i = 0; i < 3; i++) {
		put16(to + 2 * i, (uint16_t)(lost ? REC_STEP_MISSING : rec_clip(v[i])));
	}
}

void session_step(struct session *s, const struct strelka_step *step, const int16_t *hg,
		  const struct session_step_info *info, int16_t temp, uint16_t cell_mv)
{
	bool lost;
	uint8_t b[12];

	if (!s->open) {
		return;
	}
	lost = rec_step_missing(step);
	{
		/* the step's fields packed: copied before they are read through a pointer */
		int16_t a[3] = { step->a[0], step->a[1], step->a[2] };
		int16_t g[3] = { step->g[0], step->g[1], step->g[2] };

		clip3(b, a, lost);
		clip3(b + 6, g, lost);
	}
	muf_step(&s->w, s->data, b);
	if (s->hg != 0xFFu) {
		bool hg_lost = !hg || (hg[0] == REC_STEP_MISSING && hg[1] == REC_STEP_MISSING &&
				       hg[2] == REC_STEP_MISSING);

		clip3(b, hg, hg_lost);
		muf_step(&s->w, s->hg, b);
	}
	put16(b, (uint16_t)(lost ? REC_STEP_MISSING : rec_clip(info->offset_ns)));
	b[2] = (uint8_t)info->signal_dbm;
	b[3] = rec_info_who(info->povodok, info->syncs);
	muf_step(&s->w, s->info, b);
	if (s->steps % s->cfg.rate_hz == 0) {    /* a whole second from step 0 */
		put16(b, (uint16_t)temp);
		put16(b + 2, cell_mv);
		muf_step(&s->w, s->slow, b);
	}
	s->steps++;
}

void session_end(struct session *s, uint8_t why, uint32_t dropped)
{
	if (!s->open) {
		return;
	}
	s->w.dropped = dropped;
	muf_end(&s->w, why);
	s->open = false;
}
