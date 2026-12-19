/* NIC-Strelka — the link on a Belka (shared/link.h): her period on TIMER22's grid — the SYNCs'
 * window, her LIVE in her slot, a new Belka's HERE in its window after a CALL, the channel asked
 * measured after her slot, outside the SYNCs, and the logic's period end at LINK_END_US — and
 * ESB's turns as the PRX, her fragments in its acknowledgements. Her grid is the set's from the
 * SYNC whose time the logic took (clock_sync), a new Belka's from the CALL she heard; a window
 * widened by LINK_DRIFT_US for each period since, the whole period listened when none was taken
 * for LINK_WIDE_PERIODS or none ever, her LIVE then not sent, its slot unknown. The SYNCs heard
 * after her LIVE was made — Povodok 3's and 2's for Belka 1, Povodok 3's for Belka 2 — count for
 * her time and the next period's, her LIVE made from the last period's state. Built against nRF
 * Connect SDK v3.4.0, not run. */
#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>
#include <zephyr/logging/log.h>
#include "clock.h"
#include "frame.h"
#include "link.h"
#include "link_radio.h"
#include "smp_link_belka.h"
#include "store.h"
#include "timetable.h"

LOG_MODULE_REGISTER(link, LOG_LEVEL_INF);

#define LINK_STACK 3072
#define LINK_PRIO  K_PRIO_COOP(0)   /* above every other thread's work: the kit's to confirm */
#define SOON       LINK_TICKS(60)   /* an action pushed now armed in time */
#define DRAIN      LINK_TICKS(20)   /* a window's last packet through the interrupt */

static struct belka_link *l;
static uint64_t chip;
static uint8_t key[KEY_BYTES];
static struct belka_period_out out;
static uint64_t P;                       /* this period's start on the local timer */
static uint32_t since = LINK_WIDE_PERIODS + 1u;   /* periods since a SYNC's time was taken */
static struct {
	bool on;
	uint64_t end;
	uint32_t period;
	uint8_t k;
} took;                                  /* the SYNC (a CALL, a new Belka) whose time is taken */
static bool call_now;
static uint64_t call_end;
static uint32_t call_period;
static bool esb_on, queued;
static uint32_t esb_addr;
static uint8_t esb_ch;
static struct strelka_packet tx_live, tx_here;
static struct link_rx rx;
static struct esb_payload rx_pl, tx_pl;
static uint32_t n_periods, n_unread, n_sig, n_turns;

static K_THREAD_STACK_DEFINE(stack, LINK_STACK);
static struct k_thread thread;

static void heard(const struct link_rx *e)
{
	struct frame f;
	bool may, taken;

	if (!frame_read(&e->p, e->len, &f)) {
		n_unread++;
		return;
	}
	if (f.sender != WHO_POVODOK || (f.kind != FRAME_SYNC && f.kind != FRAME_CALL)) {
		return;
	}
	if (f.kind == FRAME_SYNC && !frame_sync_check(&e->p, key, l->cfg.address)) {
		n_sig++;
		return;
	}
	if (!link_lock_try()) {
		return;
	}
	may = l->syncs_heard == 0 || f.root < l->taken_root;
	belka_link_heard(l, &f, e->rssi);
	taken = f.kind == FRAME_SYNC && may && l->taken_povodok == f.number &&
		l->taken_root == f.root && l->period == f.period;
	if (f.kind == FRAME_CALL && l->cfg.number == 0) {
		taken = true;            /* a new Belka's grid from the CALL, for her HERE */
		call_now = true;
		call_end = e->end - CLOCK_RX_END_DELAY_TICKS;
		call_period = f.period;
	}
	link_unlock();
	if (taken) {
		took.on = true;
		took.end = e->end;
		took.period = f.period;
		took.k = f.number;
	}
}

/* every packet as it comes until `t` on the local timer */
static void hear_until(uint64_t t)
{
	while ((int64_t)(t - clock_now()) > 0) {
		if (link_radio_get(&rx, t)) {
			heard(&rx);
		}
	}
	while (link_radio_get(&rx, t)) {
		heard(&rx);
	}
}

static void push(uint8_t kind, uint8_t channel, uint32_t address, uint64_t at, uint64_t end,
		 const struct strelka_packet *tx)
{
	struct link_act a = { .kind = kind, .channel = channel, .address = address, .at = at,
			      .end = end, .tx = tx };

	if ((int64_t)(at - clock_now()) < (int64_t)SOON) {
		link_radio_late();
		return;
	}
	link_radio_push(&a);
}

static void frame_period(void)
{
	uint8_t n = l->cfg.number;
	uint32_t address = n ? l->cfg.address : STRELKA_SEARCH_ADDRESS;
	bool wide = !clock_origin_known() || since > LINK_WIDE_PERIODS;
	uint32_t early = LINK_RX_EARLY_US + LINK_DRIFT_US * MIN(since, LINK_WIDE_PERIODS);
	uint64_t slot = P + LINK_TICKS(TT_SLOT_AT_US(n ? n : 1u));
	uint64_t at, win_end, last;
	struct belka_live_out live = { 0 };
	struct belka_facts facts;
	size_t body = 0;

	/* the SYNCs' window, or the whole period */
	if (wide) {
		at = P;
		win_end = P + LINK_TICKS(LINK_END_US - LINK_PREP_US);
	} else {
		at = P + LINK_TICKS(TT_GUARD_US) - LINK_TICKS(early + LINK_RX_RAMP_US);
		win_end = P + LINK_TICKS(TT_SLOTS_AT_US - LINK_TX_LEAD_US - LINK_OFF_US);
	}
	at = MAX(at, clock_now() + SOON);
	push(LINK_RX, out.listen_channel, address, at, win_end, NULL);
	last = win_end;

	/* her LIVE, made LINK_PREP_US before her slot, or once the window is over */
	if (n) {
		hear_until(MIN(slot - LINK_TICKS(LINK_PREP_US), win_end + DRAIN));
		if (link_lock_try()) {
			link_belka_facts(&facts);
			belka_link_slot(l, &facts, &live);
			if (live.send && !wide) {
				uint8_t steps[LIVE_BODY_MAX] = { 0 };

				body = live_body_bytes(S0_HIGH(live.s0));
				(void)link_belka_live(S0_HIGH(live.s0), steps);
				frame_live(&tx_live, n, S0_HIGH(live.s0), S0_LOW(live.s0),
					   belka_link_period(l), live.state, steps);
			}
			link_unlock();
		}
		if (live.send && !wide) {
			uint64_t end = slot + LINK_TICKS(STRELKA_AIR_US(body));

			push(LINK_TX, out.listen_channel, address, slot - LINK_TICKS(LINK_TX_LEAD_US),
			     end, &tx_live);
			last = end;
		}
	}
	hear_until(win_end + DRAIN);

	/* a new Belka's HERE in the window her draw gives, the CALL's END its zero */
	if (n == 0 && call_now) {
		int16_t w = -1;

		if (link_lock_try()) {
			w = belka_link_here(l);
			link_unlock();
		}
		if (w >= 0) {
			uint64_t t = call_end + LINK_TICKS(TT_HERE_AT_US((uint32_t)w));
			uint64_t txen = t - LINK_TICKS(LINK_TX_LEAD_US);

			if ((int64_t)(txen - clock_now()) > (int64_t)LINK_TICKS(LINK_PREP_US)) {
				frame_here(&tx_here, chip, call_period);
				link_radio_cut(txen - LINK_TICKS(LINK_OFF_US));
				push(LINK_TX, STRELKA_SEARCH_CHANNEL, STRELKA_SEARCH_ADDRESS, txen,
				     t + LINK_TICKS(STRELKA_AIR_US(HERE_BODY_BYTES)), &tx_here);
				last = MAX(last, t + LINK_TICKS(STRELKA_AIR_US(HERE_BODY_BYTES)));
			} else {
				link_radio_late();   /* a window too near the CALL to make it */
			}
		}
	}

	/* the channel asked, after her slot and outside the SYNCs */
	if (n && !wide && out.measure_channel < STRELKA_SEARCH_CHANNEL) {
		uint64_t m = last + LINK_TICKS(LINK_RETUNE_US);

		push(LINK_MEASURE, out.measure_channel, address, m,
		     m + LINK_TICKS(LINK_RX_RAMP_US + LINK_MEASURE_US), NULL);
	}
	hear_until(P + LINK_TICKS(LINK_END_US));
}

/* ---- ESB's turn: the PRX at her address, her fragment in the acknowledgement ---------------- */

static void esb_serve(uint32_t ev)
{
	uint8_t pov = l->esb_povodok;

	if (ev & BIT(ESB_EVENT_RX_RECEIVED)) {
		while (esb_read_rx_payload(&rx_pl) == 0) {
			if (smp_link_belka_packet(pov, rx_pl.data, rx_pl.length)) {
				link_lock();
				belka_link_spoken(l);
				link_unlock();
			}
		}
	}
	if (ev & BIT(ESB_EVENT_TX_SUCCESS)) {
		queued = false;          /* her fragment taken: the PTX's next packet came */
		smp_link_belka_acked();
	}
	if (!queued) {
		size_t len = smp_link_belka_next(pov, tx_pl.data);

		if (len) {
			tx_pl.pipe = 0;
			tx_pl.noack = false;
			tx_pl.length = (uint8_t)len;
			queued = esb_write_payload(&tx_pl) == 0;
		}
	}
}

static void esb_period(void)
{
	uint64_t until = P + LINK_TICKS(LINK_END_US);

	while ((int64_t)(until - clock_now()) > 0) {
		/* a millisecond at most, for a fragment MCUmgr makes meanwhile */
		esb_serve(link_esb_wait(MIN(until, clock_now() + LINK_TICKS(1000))));
	}
}

static void esb_turn(void)
{
	uint32_t address = l->cfg.number ? LINK_ESB_ADDRESS(l->cfg.address, l->cfg.number) :
					   (uint32_t)chip;

	if (out.esb) {
		if (esb_on && (address != esb_addr || out.listen_channel != esb_ch)) {
			link_esb_end();
			esb_on = false;
		}
		if (!esb_on && link_esb_begin(false, out.listen_channel, address) == 0) {
			esb_on = esb_start_rx() == 0;
			esb_addr = address;
			esb_ch = out.listen_channel;
			queued = false;  /* step 3: her fragment written again */
			n_turns++;
			if (!esb_on) {
				link_esb_end();
			}
		}
	} else if (esb_on) {
		link_esb_end();
		esb_on = false;
	}
}

/* the next period's start: the grid's once a SYNC gave it, else a period on; a period on too when
 * the count moved without a SYNC's time taken, the grid set again there */
static uint64_t next_start(uint64_t prev, uint32_t period)
{
	uint64_t want = prev + CLOCK_PERIOD_TICKS;
	int64_t off;

	if (!clock_origin_known()) {
		return want;
	}
	off = (int64_t)(clock_period_start(period) - want);
	if (off > (int64_t)(CLOCK_PERIOD_TICKS / 2u) || off < -(int64_t)(CLOCK_PERIOD_TICKS / 2u)) {
		clock_origin_set(want, period);
		return want;
	}
	return want + (uint64_t)off;
}

static void period_close(void)
{
	struct belka_facts facts;
	int8_t noise;
	uint8_t channel;
	uint32_t period;
	bool measured = link_radio_noise(&noise, &channel);

	link_lock();                     /* the period's end waits for the lock, its count kept */
	if (measured && channel == l->measure_channel) {
		belka_link_measured(l, noise);
	}
	link_belka_facts(&facts);
	belka_link_period_end(l, &facts, &out);
	memcpy(key, store.set.key, KEY_BYTES);
	period = belka_link_period(l);
	link_unlock();
	clock_sync(took.on, took.end, took.period, took.k);
	since = took.on ? 0u : MIN(since + 1u, LINK_WIDE_PERIODS + 1u);
	took.on = false;
	call_now = false;
	link_belka_period(&out);
	n_periods++;
	link_radio_check();
	esb_turn();
	P = next_start(P, period);
}

/* asleep (PRINCIPLE.md, The set asleep and awake): no time kept, TIMER22 and the crystal let go;
 * once a second the crystal started and LINK_TRAIN_LISTEN_US listened on 2480 MHz at the set's
 * address. A train taken gives the grid — the period it names starts its µs after the packet's END
 * — and the periods run again from there, the first SYNC's window as wide as after the train's 4 s;
 * a second with none counted, and at 64/1's `off` the unit told to switch itself off */
static void asleep_loop(void)
{
	struct belka_train_out t;
	struct frame f;

	link_radio_reset();
	clock_release();
	for (;;) {
		uint64_t at, end;
		bool taken = false, off;

		k_sleep(K_SECONDS(1));
		(void)clock_hold();
		at = clock_now() + 2u * SOON;
		end = at + LINK_TICKS(LINK_RX_RAMP_US + LINK_TRAIN_LISTEN_US);
		push(LINK_RX, STRELKA_SEARCH_CHANNEL, l->cfg.address, at, end, NULL);
		while (!taken && link_radio_get(&rx, end + DRAIN)) {
			if (!frame_read(&rx.p, rx.len, &f) ||
			    (f.kind != FRAME_START && f.kind != FRAME_CHECK) ||
			    !frame_sync_check(&rx.p, key, l->cfg.address)) {
				continue;
			}
			link_lock();
			taken = belka_link_train(l, &f, &t);
			link_unlock();
		}
		if (taken) {
			uint64_t start = rx.end - CLOCK_RX_END_DELAY_TICKS +
					 LINK_TICKS(frame_train_us(&f));
			int64_t wait = (int64_t)(start - clock_now()) - (int64_t)LINK_TICKS(2000);

			link_radio_reset();
			clock_origin_set(start, t.period);
			P = start;
			since = LINK_TRAIN_PERIODS;
			memset(&out, 0, sizeof(out));
			out.listen_channel = t.channel;
			out.measure_channel = 0xFF;
			out.unit_asleep = true;
			if (wait > 0) {
				k_sleep(K_USEC(wait / 16));   /* the crystal held till the period */
			}
			return;
		}
		link_radio_reset();
		clock_release();
		link_lock();
		off = belka_link_asleep_second(l);
		link_unlock();
		if (off) {
			struct belka_period_out o = { .off = true, .deep = true, .asleep = true,
						      .unit_asleep = true };

			link_belka_period(&o);
		}
	}
}

static void run(void *a, void *b, void *c)
{
	ARG_UNUSED(a);
	ARG_UNUSED(b);
	ARG_UNUSED(c);
	link_lock();
	memcpy(key, store.set.key, KEY_BYTES);
	out.listen_channel = l->cfg.number ? l->channel : STRELKA_SEARCH_CHANNEL;
	out.measure_channel = 0xFF;
	link_unlock();
	P = clock_now() + LINK_TICKS(1000);
	for (;;) {
		if (out.deep) {
			asleep_loop();           /* back on the grid of the train taken */
		}
		if (out.esb && esb_on) {
			esb_period();
		} else if (out.asleep || out.esb) {
			hear_until(P + LINK_TICKS(LINK_END_US));   /* the radio off */
		} else {
			frame_period();
		}
		period_close();
	}
}

int link_belka_start(struct belka_link *bl, uint64_t id, bool full)
{
	int rc = link_radio_init(full);

	if (rc) {
		return rc;
	}
	l = bl;
	chip = id;
	k_thread_create(&thread, stack, K_THREAD_STACK_SIZEOF(stack), run, NULL, NULL, NULL,
			LINK_PRIO, 0, K_NO_WAIT);
	k_thread_name_set(&thread, "link");
	return 0;
}

void link_stats_get(struct link_stats *s)
{
	memset(s, 0, sizeof(*s));
	link_radio_stats(&s->late, &s->crc, &s->rx_full, &s->stuck);
	s->periods = n_periods;
	s->unread = n_unread;
	s->sig = n_sig;
	s->lock_missed = link_lock_missed();
	s->esb_turns = n_turns;
}
