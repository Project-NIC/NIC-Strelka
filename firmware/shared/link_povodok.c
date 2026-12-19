/* NIC-Strelka — the link on a Povodok (shared/link.h): its period on TIMER22's grid — its SYNC in
 * its slot (a CALL while searching), the SYNCs and the slots listened, the first's MISS or this
 * one's PASS in its window, the logic's period end at LINK_END_US, the channel asked measured at
 * TT_MEASURE_AT_US — and ESB's turns as the PTX: its fragments to the Belka spoken to, a packet
 * of one byte when it has none, so that her answer comes back in the acknowledgement, ESB sending
 * no empty payload. The first's grid is its own; another's is the set's from the SYNC whose time
 * the logic took, the first's flight taken off; one that has taken none, and is not the first,
 * listens the whole period and sends nothing. The noise measured at a period's end is the
 * logic's at the next one's. Built against nRF Connect SDK v3.4.0, not run. */
#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>
#include <zephyr/logging/log.h>
#include "clock.h"
#include "frame.h"
#include "link.h"
#include "link_radio.h"
#include "smp_link_povodok.h"
#include "store.h"
#include "timetable.h"

LOG_MODULE_REGISTER(link, LOG_LEVEL_INF);

#define LINK_STACK   3072
#define LINK_PRIO    K_PRIO_COOP(0)     /* above every other thread's work: the kit's to confirm */
#define SOON         LINK_TICKS(60)     /* an action pushed now armed in time */
#define DRAIN        LINK_TICKS(20)     /* a window's last packet through the interrupt */
#define HEAD_LENGTH  6u                 /* LENGTH's bytes before the body: the period, the state */
#define PASS_PACKETS 2u                 /* in one window */

static struct povodok_link *l;
static uint8_t key[KEY_BYTES];
static struct povodok_sync_out so;
static struct povodok_period_out out;
static struct {
	bool first, net;
	uint8_t number;
	uint32_t address, period;
} me;                                    /* the logic's, as it stood at the period's start */
static uint64_t P;                       /* this period's start on the local timer */
static uint32_t since = LINK_WIDE_PERIODS + 1u;   /* periods since a SYNC's time was taken */
static uint8_t asked = 0xFF;             /* the channel measured at the last period's end */
static struct {
	bool on;
	uint64_t end;
	uint32_t period;
	uint8_t k;
} took;                                  /* the SYNC whose time is taken, the flight off its END */
static struct strelka_packet tx_sync, tx_miss, tx_pass[PASS_PACKETS];
#define TRAIN_RING 8u                    /* a train's packets in the plan, two kept free */
static struct strelka_packet tx_train[TRAIN_RING];
static struct povodok_pass_item items[STRELKA_BELKAS_MAX];
static struct link_rx rx;
static struct esb_payload rx_pl, tx_pl;
static bool esb_on, esb_taking, tx_busy;
static uint32_t esb_addr;
static uint8_t esb_ch, esb_peer, quiet;
static uint64_t poll_at;
static uint32_t n_periods, n_unread, n_sig, n_turns;

static K_THREAD_STACK_DEFINE(stack, LINK_STACK);
static struct k_thread thread;

static void heard(const struct link_rx *e)
{
	struct frame f;
	bool content, time, taken = false;
	uint8_t root, first_number, flight = 0;

	if (!frame_read(&e->p, e->len, &f)) {
		n_unread++;
		return;
	}
	if (f.sender == WHO_POVODOK && f.kind == FRAME_SYNC &&
	    !frame_sync_check(&e->p, key, me.address)) {
		n_sig++;
		return;
	}
	if (!link_lock_try()) {
		return;
	}
	content = l->content_taken;
	time = l->time_taken;
	root = l->taken_root;
	first_number = l->first_number;
	povodok_link_heard(l, &f, e->rssi);
	if (f.sender == WHO_POVODOK && f.kind == FRAME_SYNC) {
		/* its time taken: a SYNC the logic took the set's time or content from */
		taken = l->period == f.period &&
			(l->content_taken != content || l->time_taken != time ||
			 l->taken_root != root || l->first_number != first_number);
		if (l->first && f.number != me.number) {
			/* the flight: the END against the END expected on this grid (PRINCIPLE.md) */
			uint64_t want = P + LINK_TICKS(TT_SYNC_AT_US(f.number) + TT_SYNC_AIR_US);

			povodok_link_stamp(l, f.number,
					   (int32_t)(e->end - CLOCK_RX_END_DELAY_TICKS - want));
		}
		if (taken && f.number == l->flight_first) {
			flight = povodok_link_flight(l);
		}
	}
	link_unlock();
	if (taken) {
		took.on = true;
		took.end = e->end - flight;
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

	if ((int64_t)(at - clock_now()) < (int64_t)SOON || (int64_t)(end - at) <= 0) {
		if ((int64_t)(end - at) > 0) {
			link_radio_late();
		}
		return;
	}
	link_radio_push(&a);
}

/* the SYNC this period, or the CALL, signed with the set's key */
static void make_sync(void)
{
	static const uint8_t zero[SYNC_BODY_BYTES];
	uint8_t k = me.number;

	if (so.call) {
		frame_call(&tx_sync, k, S0_LOW(so.s0), so.period, so.state, zero);
	} else if (so.repeat) {
		frame_sync_repeat(&tx_sync, k, so.root, S0_HIGH(so.s0), S0_LOW(so.s0), so.period,
				  so.state, zero);
	} else {
		frame_sync(&tx_sync, k, so.flight, S0_HIGH(so.s0), S0_LOW(so.s0), so.period, so.state,
			   zero);
	}
	frame_sync_sign(&tx_sync, key, me.address);
}

/* the items this Povodok passes, as many as fit before `limit` in PASS_PACKETS back to back,
 * the first's first bit at `t`; the packets made, each one's last bit in `ends` */
static unsigned make_passes(uint64_t t, uint64_t limit, uint64_t ends[PASS_PACKETS])
{
	unsigned n = povodok_link_pass(l, items, STRELKA_BELKAS_MAX);
	unsigned j = 0, used = 0;

	while (j < n && used < PASS_PACKETS) {
		struct strelka_packet *p = &tx_pass[used];
		unsigned in = 0;

		frame_pass_begin(p, me.number, so.period, so.state);
		while (j < n) {
			uint8_t before = p->length;

			if (!frame_pass_add(p, items[j].belka, items[j].s0, items[j].state,
					    items[j].steps)) {
				break;
			}
			if ((int64_t)(t + LINK_TICKS(STRELKA_AIR_US(p->length - HEAD_LENGTH)) -
				      limit) > 0) {
				p->length = before;   /* past the window: left for another */
				break;
			}
			j++;
			in++;
		}
		if (in == 0) {
			break;
		}
		ends[used] = t + LINK_TICKS(STRELKA_AIR_US(p->length - HEAD_LENGTH));
		t = ends[used] + LINK_TICKS(TT_TURN_US);
		used++;
	}
	return used;
}

static void frame_period(void)
{
	uint8_t k = me.number;
	uint8_t ch = out.listen_channel;
	uint32_t address = ch == STRELKA_SEARCH_CHANNEL && !out.check ? STRELKA_SEARCH_ADDRESS :
				   me.address;  /* a CHECK's answers on 2480 MHz at the set's */
	bool wide = !me.first && since > LINK_WIDE_PERIODS;
	uint32_t early = LINK_RX_EARLY_US +
			 (me.first ? 0u : LINK_DRIFT_US * MIN(since, LINK_WIDE_PERIODS));
	uint64_t rx_end = P + LINK_TICKS(LINK_PASS_RX_END_US);
	uint64_t at, dead, txen = 0;

	if (wide) {
		push(LINK_RX, ch, address, MAX(P, clock_now() + SOON), rx_end, NULL);
		hear_until(P + LINK_TICKS(LINK_END_US));
		return;
	}
	at = MAX(P + LINK_TICKS(TT_GUARD_US) - LINK_TICKS(early + LINK_RX_RAMP_US),
		 clock_now() + SOON);

	/* the SYNCs before its own, its own, those after it */
	if (so.send) {
		uint64_t sync = P + LINK_TICKS(TT_SYNC_AT_US(k));
		uint64_t sync_end = sync + LINK_TICKS(TT_SYNC_AIR_US);

		make_sync();
		push(LINK_RX, ch, address, at, sync - LINK_TICKS(LINK_TX_LEAD_US + LINK_OFF_US), NULL);
		push(LINK_TX, ch, address, sync - LINK_TICKS(LINK_TX_LEAD_US), sync_end, &tx_sync);
		at = sync_end + LINK_TICKS(LINK_TX_OFF_US);
	}

	/* the window's end: a CALL's HEREs, the MISS, this one's PASS, or the slots' end */
	if (so.call) {
		dead = P + LINK_TICKS(LINK_SEARCH_RX_END_US);
	} else if (out.check) {
		dead = rx_end;                   /* a CHECK's answers: the slots, no MISS */
	} else if (me.net) {
		dead = P + LINK_TICKS(TT_MISS_AT_US - LINK_OFF_US);
	} else if (me.first) {
		txen = P + LINK_TICKS(TT_MISS_AT_US - LINK_TX_LEAD_US);
		dead = txen - LINK_TICKS(LINK_OFF_US);
	} else if (k >= 1u) {
		txen = P + LINK_TICKS(TT_PASS_AT_US(k) + (k == 1u ? LINK_PASS1_DELAY_US : 0u) -
				      LINK_TX_LEAD_US);
		dead = txen - LINK_TICKS(LINK_OFF_US);
	} else {
		dead = rx_end;
	}
	push(LINK_RX, ch, address, at, dead, NULL);
	at = dead + LINK_TICKS(LINK_OFF_US);

	if (txen && me.first) {
		/* the MISS, made from the slots heard to LINK_PREP_US before it */
		uint8_t missed[MISS_BODY_BYTES];
		bool miss = false;
		uint64_t end = txen + LINK_TICKS(LINK_TX_LEAD_US + STRELKA_AIR_US(MISS_BODY_BYTES));

		hear_until(txen + LINK_TICKS(LINK_TX_LEAD_US) - LINK_TICKS(LINK_PREP_US));
		if (link_lock_try()) {
			miss = povodok_link_miss(l, missed);
			if (miss) {
				frame_miss(&tx_miss, k, so.period, so.state, missed);
			}
			link_unlock();
		}
		if (miss) {
			push(LINK_TX, ch, address, txen, end, &tx_miss);
			at = end + LINK_TICKS(LINK_TX_OFF_US);
		}
	} else if (txen) {
		/* this one's PASS, made from what was heard to LINK_PREP_US before it */
		uint64_t first_bit = txen + LINK_TICKS(LINK_TX_LEAD_US);
		uint64_t limit = P + LINK_TICKS(MIN(TT_PASS_AT_US(k) + TT_PASS_WINDOW_US,
						    LINK_PASS_RX_END_US) - TT_TURN_US);
		uint64_t ends[PASS_PACKETS];
		unsigned used = 0;

		hear_until(first_bit - LINK_TICKS(LINK_PREP_US));
		if (link_lock_try()) {
			used = make_passes(first_bit, limit, ends);
			link_unlock();
		}
		for (unsigned i = 0; i < used; i++) {
			uint64_t bit = i ? ends[i - 1u] + LINK_TICKS(TT_TURN_US) : first_bit;

			push(LINK_TX, ch, address, bit - LINK_TICKS(LINK_TX_LEAD_US), ends[i],
			     &tx_pass[i]);
			at = ends[i] + LINK_TICKS(LINK_TX_OFF_US);
		}
	}

	/* the PASSes after it, to the logic's period end */
	if (!so.call && !me.net && (int64_t)(rx_end - at) > 0) {
		push(LINK_RX, ch, address, at, rx_end, NULL);
	}
	hear_until(P + LINK_TICKS(LINK_END_US));
}

/* a START's or a CHECK's period (PRINCIPLE.md, The set asleep and awake): a packet every
 * LINK_TRAIN_PITCH_US on 2480 MHz at the set's address to the period's end, each with its own time
 * from its END to the start of the period it names; signed once, its time outside the signature,
 * TRAIN_RING − 2 at most waiting in the plan */
static void train_period(void)
{
	static const uint8_t zero[SYNC_BODY_BYTES];
	uint64_t target = clock_period_start(out.train_period);
	uint64_t stop = P + LINK_TICKS(LINK_END_US);
	uint64_t air = LINK_TICKS(STRELKA_AIR_US(TRAIN_BODY_BYTES));
	uint64_t t = MAX(P + LINK_TICKS(TT_GUARD_US), clock_now() + 2u * SOON);
	uint64_t ends[TRAIN_RING];
	unsigned i = 0;

	frame_train(&tx_train[0], me.number, out.train == LINK_TRAIN_START, out.train_period,
		    out.train_channel, zero);
	frame_sync_sign(&tx_train[0], key, me.address);
	for (unsigned k = 1; k < TRAIN_RING; k++) {
		tx_train[k] = tx_train[0];
	}
	while ((int64_t)(stop - (t + LINK_TICKS(LINK_TX_LEAD_US) + air)) > 0) {
		struct strelka_packet *p = &tx_train[i % TRAIN_RING];
		uint64_t last = t + LINK_TICKS(LINK_TX_LEAD_US) + air;

		if (i >= TRAIN_RING - 2u) {
			hear_until(ends[(i - (TRAIN_RING - 2u)) % TRAIN_RING]);   /* its slot free */
		}
		frame_train_time(p, (uint32_t)((target - last) / 16u));
		push(LINK_TX, STRELKA_SEARCH_CHANNEL, me.address, t, last, p);
		ends[i % TRAIN_RING] = last;
		t += LINK_TICKS(LINK_TRAIN_PITCH_US);
		i++;
	}
	hear_until(stop);
}

/* ---- ESB's turn: the PTX, its fragment to the Belka spoken to, her answer in the ACK -------- */

static void esb_serve(uint32_t ev)
{
	if (ev & BIT(ESB_EVENT_RX_RECEIVED)) {
		while (esb_read_rx_payload(&rx_pl) == 0) {
			quiet = 0;
			link_lock();
			if (esb_taking) {
				smp_link_povodok_taking_packet(rx_pl.data, rx_pl.length);
			} else {
				smp_link_povodok_packet(esb_peer, rx_pl.data, rx_pl.length);
			}
			link_unlock();
		}
	}
	if (ev & BIT(ESB_EVENT_TX_SUCCESS)) {
		tx_busy = false;
		link_lock();
		if (esb_taking) {
			smp_link_povodok_taking_acked();
		} else {
			smp_link_povodok_acked();
		}
		link_unlock();
	}
	if (ev & BIT(ESB_EVENT_TX_FAILED)) {
		tx_busy = false;
		(void)esb_flush_tx();
		if (!esb_taking) {
			link_lock();
			smp_link_povodok_failed();
			link_unlock();
		}
	}
}

/* the next packet, unless one is on its way, the period's tail is the frames', or the last two
 * exchanges brought nothing and the last one byte went less than LINK_ESB_POLL_US ago */
static void esb_send(uint64_t until)
{
	uint32_t address;
	size_t len = 0;
	bool late;

	if (tx_busy) {
		return;
	}
	link_lock();
	late = !povodok_link_esb_ahead(l) &&
	       (int64_t)(until - clock_now()) < (int64_t)LINK_TICKS(LINK_ESB_TAIL_US);
	if (late) {
		link_unlock();
		return;
	}
	if (esb_taking) {
		address = smp_link_povodok_taking_address();
		len = smp_link_povodok_taking_next(tx_pl.data);
	} else {
		esb_peer = smp_link_povodok_peer();
		address = LINK_ESB_ADDRESS(me.address, esb_peer);
		if (esb_peer) {
			len = smp_link_povodok_next(tx_pl.data);
		}
	}
	link_unlock();
	if (!esb_taking && esb_peer == 0) {
		return;
	}
	if (len == 0) {
		if (quiet >= 2u && (int64_t)(poll_at - clock_now()) > 0) {
			return;
		}
		tx_pl.data[0] = 0;
		len = 1;                 /* her answer fetched; a fragment's 13 B at least, she drops it */
		poll_at = clock_now() + LINK_TICKS(LINK_ESB_POLL_US);
		quiet = MIN(quiet + 1u, 2u);
	} else {
		quiet = 0;
	}
	if (address != esb_addr) {
		if (link_esb_address(address) != 0) {
			return;
		}
		esb_addr = address;
	}
	tx_pl.pipe = 0;
	tx_pl.noack = false;
	tx_pl.length = (uint8_t)len;
	tx_busy = esb_write_payload(&tx_pl) == 0;
}

static void esb_period(void)
{
	uint64_t until = P + LINK_TICKS(LINK_END_US);
	uint32_t ev = 0;

	for (;;) {
		esb_serve(ev);
		esb_send(until);
		if ((int64_t)(until - clock_now()) <= 0) {
			return;
		}
		/* a millisecond at most, for a fragment MCUmgr makes meanwhile */
		ev = link_esb_wait(MIN(until, clock_now() + LINK_TICKS(1000)));
	}
}

/* the packet on its way finished, its repeats within LINK_ESB_TAIL_US, then ESB let go */
static void esb_leave(void)
{
	uint64_t until = clock_now() + LINK_TICKS(LINK_ESB_TAIL_US);

	while (tx_busy && (int64_t)(until - clock_now()) > 0) {
		esb_serve(link_esb_wait(MIN(until, clock_now() + LINK_TICKS(1000))));
	}
	if (tx_busy) {
		tx_busy = false;
		if (!esb_taking) {
			link_lock();
			smp_link_povodok_failed();
			link_unlock();
		}
	}
	link_esb_end();
	esb_on = false;
}

static void esb_turn(void)
{
	bool want = out.esb || out.taking;

	if (esb_on && (!want || out.listen_channel != esb_ch || out.taking != esb_taking)) {
		esb_leave();
	}
	if (want && !esb_on) {
		esb_addr = me.address;   /* each packet's own set before it goes */
		if (link_esb_begin(true, out.listen_channel, esb_addr) == 0) {
			esb_on = true;
			esb_ch = out.listen_channel;
			esb_taking = out.taking;
			tx_busy = false;
			quiet = 0;
			n_turns++;
		}
	}
}

/* the next period's start: the grid's, or the last one's a period on when the count moved
 * without a SYNC's time taken, so that the grid stays where it was */
static uint64_t next_start(uint64_t prev, uint32_t period)
{
	uint64_t want = prev + CLOCK_PERIOD_TICKS;
	int64_t off = (int64_t)(clock_period_start(period) - want);

	if (off > (int64_t)(CLOCK_PERIOD_TICKS / 2u) || off < -(int64_t)(CLOCK_PERIOD_TICKS / 2u)) {
		clock_origin_set(want, period);
		return want;
	}
	return want + (uint64_t)off;
}

static void snapshot(void)
{
	me.first = l->first;
	me.net = l->net;
	me.number = l->cfg.number;
	me.address = l->cfg.address;
	me.period = l->period;
	memcpy(key, store.set.key, KEY_BYTES);
}

static void period_close(bool framed)
{
	int8_t noise;
	uint8_t channel;
	bool measured = link_radio_noise(&noise, &channel) && channel == asked;

	link_lock();                     /* the period's end waits for the lock, its count kept */
	if (framed) {
		povodok_period_done();
	}
	povodok_link_period_end(l, measured ? noise : LINK_NOISE_UNKNOWN, &out);
	smp_link_povodok_period();
	povodok_link_period_begin(l, &so);
	snapshot();
	link_unlock();
	clock_sync(took.on, took.end, took.period, took.k);
	since = took.on ? 0u : MIN(since + 1u, LINK_WIDE_PERIODS + 1u);
	took.on = false;
	n_periods++;
	link_radio_check();
	esb_turn();

	/* the channel asked, at this period's end, before the next SYNCs */
	asked = 0xFF;
	if (!esb_on && !(out.esb || out.taking) && (me.first || since <= LINK_WIDE_PERIODS) &&
	    out.measure_channel < STRELKA_SEARCH_CHANNEL) {
		push(LINK_MEASURE, out.measure_channel, me.address, P + LINK_TICKS(TT_MEASURE_AT_US),
		     P + LINK_TICKS(LINK_MEASURE_END_US), NULL);
		asked = out.measure_channel;
	}
	P = next_start(P, me.period);
}

static void run(void *a, void *b, void *c)
{
	ARG_UNUSED(a);
	ARG_UNUSED(b);
	ARG_UNUSED(c);
	link_lock();
	out.listen_channel = l->cfg.channel;
	out.measure_channel = 0xFF;
	smp_link_povodok_period();
	povodok_link_period_begin(l, &so);
	snapshot();
	link_unlock();
	P = clock_now() + LINK_TICKS(1000);
	clock_origin_set(P, me.period);   /* its own grid until a SYNC's time is taken */
	for (;;) {
		bool framed = false;

		if (esb_on) {
			esb_period();
		} else if (out.esb || out.taking) {
			hear_until(P + LINK_TICKS(LINK_END_US));   /* ESB refused: the radio off */
		} else if (out.train) {
			train_period();
		} else {
			frame_period();
			framed = true;
		}
		period_close(framed);
	}
}

int link_povodok_start(struct povodok_link *pl, bool full)
{
	int rc = link_radio_init(full);

	if (rc) {
		return rc;
	}
	l = pl;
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
