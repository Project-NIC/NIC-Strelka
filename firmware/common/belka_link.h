/* NIC-Strelka — a Belka's side of the inside link, the logic alone: what the SYNCs say and what
 * the Belka answers, period by period (PRINCIPLE.md, The inside link; FIRMWARE.md, A session).
 * The radio, the timers and the stamps are the unit's; this takes the frames already read and
 * checked, says before the Belka's slot what its LIVE carries, and at each period's end what to
 * do in the next: where to listen, what to measure, and whether the record starts, pauses, goes
 * on or stops. Plain C, run on the host against a simulated set (tests/test_world.c). */
#ifndef STRELKA_BELKA_LINK_H
#define STRELKA_BELKA_LINK_H

#include <stdbool.h>
#include <stdint.h>
#include "frame.h"
#include "link_rules.h"

struct belka_link_cfg {
	uint8_t number;         /* 1–63; 0 a new Belka, on the search's channel and address */
	uint64_t chip;          /* for the search's draw */
	uint32_t address;       /* the set's */
	uint8_t channel;        /* the set's, 0–38 */
	uint16_t stop_s;        /* seconds without a SYNC that pause the record; 0 the default */
	uint16_t off_s;         /* seconds asleep without a train that switch it off; 0 the
				 * default */
	uint16_t warm_s;        /* seconds awake after a session set, 64/1; 0 the default (its
				 * settings' warm, unit_table.h) */
	bool sleep;             /* idle between the state's periods while the live view is off and
				 * nothing is recorded, and asleep when the set sleeps (FIRMWARE.md,
				 * The power); false, awake always and off after off_s without a
				 * SYNC */
};

struct belka_facts {        /* what the unit knows of itself, for the state's items */
	uint8_t cell_pct;
	int8_t temp_c;
	uint16_t cell_mv;
	uint8_t card_free_pct;
	uint8_t dropped;
	int16_t offset_ns;
	uint8_t unit_state;     /* BELKA_CALIBRATING, GIVING, TAKING_FIRMWARE, ERASING win over
				 * the link's own; else 0 */
	uint8_t fault;
	uint8_t acc_out, gyro_out;
	bool live_high_g;       /* both channels kept: this period's raw LIVE the high-g's, the
				 * low-g having clipped — sent as code 3 or 6 (PRINCIPLE.md, The LIVE) */
};

struct belka_live_out {     /* the LIVE of this period's slot */
	bool send;
	uint8_t s0;             /* the live view's code, the item */
	uint16_t state;         /* the item's 2 B */
};

struct belka_period_out {   /* the next period, and what this one was */
	uint8_t listen_channel;
	uint8_t measure_channel;
	bool record_start;      /* from first_period */
	uint32_t first_period;
	bool record_stop;
	uint8_t stop_why;
	bool pause, resume;
	bool asleep;            /* the next period the radio stays off: no SYNC listened, no LIVE,
				 * nothing measured */
	bool unit_asleep;       /* the unit idle or asleep: its sensor and card off, through the
				 * state's periods too (FIRMWARE.md, The power) */
	bool deep;              /* asleep from the next period: no time kept, no period run — the
				 * link listens once a second on 2480 MHz for a train
				 * (belka_link_train), the crystal let go between */
	bool off;               /* the set silent long enough: the unit switches itself off */
	bool esb;               /* the next period on ESB, on listen_channel, its Povodok's — a new
				 * Belka's the search's, for the taking (taking.h): no SYNC
				 * listened, no LIVE, kept on while packets come to it */
	uint8_t state;          /* enum belka_state, the Belka's own */
	/* this period, for the record's information block */
	uint8_t taken_povodok;  /* whose SYNC was taken, REC_NO_POVODOK none */
	uint8_t syncs_heard;
	int8_t signal_dbm;      /* REC_NO_SIGNAL none */
};

struct belka_link {
	struct belka_link_cfg cfg;
	uint32_t period;        /* the set's period, as last heard, counted on since */
	bool period_known;
	/* this period */
	uint8_t syncs_heard, taken_povodok;
	uint8_t taken_root;     /* the taken SYNC's first: a lower first's heard later in the period
				 * is taken in its place */
	/* the lowest first heard of late: a higher first's SYNC is not taken within
	 * LINK_TAKEOVER_LOST_PERIODS of it, two firsts never mixed in one Belka's time; counted in
	 * this Belka's own periods, two firsts that do not hear each other counting theirs apart */
	bool root_known;
	uint8_t root_best;
	uint32_t root_since;    /* periods ended since its last SYNC */
	int8_t taken_signal;
	bool run_seen;          /* a SYNC said the record runs */
	int16_t here_window;
	/* the last second */
	int8_t signal_ring[LINK_PERIODS_A_S];
	uint8_t signal_ring_heard[LINK_PERIODS_A_S];   /* BELKA_RING_*: a period of the last
							 * second heard, missed or asleep */
	uint8_t ring_at;
	uint32_t no_sync_periods;    /* periods listened without a SYNC, a second for each of the
				      * state's SYNCs missed at rest */
	uint8_t rest_missed;         /* at rest: the state's SYNCs missed running */
	uint32_t spoken_until;       /* a packet on ESB taken: on ESB until this period */
	uint32_t warm_left;          /* periods awake still, a session set: the sensor warming */
	bool asleep;            /* this period's radio off */
	bool esb;               /* this period on ESB: the SYNCs paused for SMP (the SYNC's bit 14) */
	bool esb_pending;       /* bit 14 heard: on ESB once the channel of its Povodok is known */
	uint8_t esb_povodok;    /* the Povodok it takes on ESB, and that one's channel there */
	uint8_t esb_channel;
	/* each Povodok's SYNC as last heard: its signal, joined to the phone, its channel on ESB */
	bool pov_seen[STRELKA_POVODOKS_MAX];
	uint32_t pov_period[STRELKA_POVODOKS_MAX];
	int8_t pov_rssi[STRELKA_POVODOKS_MAX];
	bool pov_downloads[STRELKA_POVODOKS_MAX];
	bool pov_esb_seen[STRELKA_POVODOKS_MAX];
	uint32_t pov_esb_period[STRELKA_POVODOKS_MAX];
	uint8_t pov_esb_channel[STRELKA_POVODOKS_MAX];
	/* the set's state as heard */
	uint8_t live_code, item_asked;
	uint8_t spare;
	bool spare_known;
	uint32_t move_period;   /* the period the set moves at */
	bool move_pending;
	/* the record */
	bool recording, paused;
	uint8_t stop_count;     /* SYNCs heard saying it does not run, since one saying it does */
	/* the state's items */
	bool trouble;
	uint8_t sent_state, sent_fault;
	/* the channels */
	uint8_t channel;
	uint8_t try_channel;    /* the channel listened on this period */
	uint8_t sweep;          /* lost: the last of the set's channels tried */
	uint8_t measure_channel;
	int8_t measured_noise;
	uint8_t last_channel;   /* the last period's channel and its noise, for a LIVE sent before
				 * this period's is measured */
	int8_t last_noise;
	uint8_t state;
	/* asleep (PRINCIPLE.md, The set asleep and awake) */
	bool deep;              /* no time kept: the periods stopped until a train */
	uint32_t deep_s;        /* seconds asleep without a train */
	bool train_known;
	uint32_t train_last;    /* the last train's period, or the last period known at falling
				 * asleep: a train is taken only with a later one */
	uint8_t check_left;     /* a CHECK's answers: the periods on 2480 MHz still */
	bool esb_back;          /* back from ESB, no SYNC heard since */
};

struct belka_train_out {    /* a train taken: the period it names and the channel to listen on */
	bool check;             /* a CHECK: the eight answers on 2480 MHz, then asleep again */
	uint32_t period;
	uint8_t channel;
};

#define BELKA_RING_MISSED 0u   /* listened, no SYNC */
#define BELKA_RING_HEARD  1u
#define BELKA_RING_ASLEEP 2u   /* not listened, asleep or on ESB: neither heard nor missed */

void belka_link_init(struct belka_link *l, const struct belka_link_cfg *cfg);
/* the taking: the Belka's number, the set's address and channel, by SMP (COMMANDS.md) */
void belka_link_join(struct belka_link *l, uint8_t number, uint32_t address, uint8_t channel);
/* a frame heard in this period, read and its signature checked by the caller */
void belka_link_heard(struct belka_link *l, const struct frame *f, int8_t rssi);
/* after the SYNCs' slots, before the Belka's own: its LIVE */
void belka_link_slot(struct belka_link *l, const struct belka_facts *facts,
		     struct belka_live_out *live);
/* a new Belka, after the CALL's slot: the window of its HERE in this period, or -1 */
int16_t belka_link_here(const struct belka_link *l);
/* the noise measured on the channel asked for this period */
void belka_link_measured(struct belka_link *l, int8_t noise_dbm);
/* a packet on ESB taken for this Belka (smp_esb.h), a fragment or its acknowledgement: on ESB 10 s
 * on, the SYNCs listened again after 10 s with none */
void belka_link_spoken(struct belka_link *l);
/* a session set, 64/1: awake LINK_WARM_PERIODS on, the sensor running and warming before the
 * calibration, with no record and no live view (FIRMWARE.md, A session) */
void belka_link_warm(struct belka_link *l);
/* the period's end: what the Belka does next */
void belka_link_period_end(struct belka_link *l, const struct belka_facts *facts,
			   struct belka_period_out *out);
uint32_t belka_link_period(const struct belka_link *l);
/* asleep: a START or a CHECK heard, read and its signature checked by the caller; false when not
 * taken — not a train, or its period not above the last taken. Taken, the periods run again from
 * t->period: a START's awake on the set's channel, a CHECK's eight answers on 2480 MHz */
bool belka_link_train(struct belka_link *l, const struct frame *f, struct belka_train_out *t);
/* asleep: a second with no train; true when the unit is to switch itself off, 64/1's `off` */
bool belka_link_asleep_second(struct belka_link *l);

#endif
