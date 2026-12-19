/* NIC-Strelka — the inside link on the radio (PRINCIPLE.md, The inside link; FIRMWARE.md, The
 * inside link): Strelka's frame period by period on TIMER22's time, and ESB in its turns, under the
 * logic of common/belka_link.c and common/povodok_link.c, which says what to send and takes what
 * is heard. The radio follows a plan of actions — a window received, a packet sent, a channel
 * measured — each enabled at its instant by TIMER22's compare through the DPPI and each window
 * ended the same way (shared/link_radio.c); the link's thread runs the logic between them, a
 * packet made ready LINK_PREP_US before it goes (shared/link_belka.c, shared/link_povodok.c).
 * Built against nRF Connect SDK v3.4.0, not run: the figures marked the kit's are the first
 * measured on the development kit, and what it shows writes them here. */
#ifndef STRELKA_LINK_H
#define STRELKA_LINK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "belka_link.h"
#include "povodok_link.h"

/* ESB's turn, the set given over to it by the SYNC's bit 14 (belka_link's and povodok_link's esb),
 * the SYNCs paused until 10 s pass with no frame and no packet (FIRMWARE.md, The inside link):
 * 1. the frame's actions let go, the radio left clean — SHORTS, INTEN, PUBLISH and SUBSCRIBE
 *    cleared — and the frame's radio handler let go, ESB's taking the line
 *    (CONFIG_ESB_DYNAMIC_INTERRUPTS);
 * 2. esb_init() with retransmit_delay LINK_ESB_RETRANSMIT_DELAY_US, then the address's length,
 *    esb_set_base_address_0(), esb_set_prefixes(), esb_set_rf_channel() and esb_set_tx_power():
 *    every init puts ESB's defaults into the radio;
 * 3. the fragments not yet acknowledged written again from Strelka's own queue, ESB's FIFOs being
 *    empty after esb_init(); the fragment's count, not ESB's PID, drops one taken twice;
 * 4. every packet taken for this unit told to the logic (belka_link_spoken,
 *    povodok_link_traffic), and a packet ESB gave up, its repeats spent, to
 *    smp_link_povodok_failed — ESB as Nordic made it, its acknowledgements and repeats;
 * 5. ESB's turn over, the PTX's last packet acknowledged or given up and the PRX stopped by
 *    esb_stop_rx(), esb_disable(); the frame's radio handler connected again, its routes and its
 *    packet's configuration set again.
 * A turn lasts while the logic keeps the set on ESB, period after period, the logic's periods
 * counted on TIMER22's grid all the while. TIMER10 is ESB's while it runs; ESB's DPPI channels
 * come and go with it through nrfx_gppi, and the frame's are taken through nrfx_gppi too. */
#define LINK_ESB_PACKET_US           1188u  /* 252 B, its acknowledgement, the turns:
					     * download-pace */
#define LINK_ESB_RETRANSMIT_DELAY_US 1200u  /* above one packet, as Nordic asks: esb-turns */
#define LINK_ESB_POLL_US             1000u  /* Povodok's packet of one byte, for her answer in the
					     * acknowledgement, this often at most while two
					     * exchanges in a row brought nothing either way */
#define LINK_ESB_TAIL_US             5000u  /* the PTX's last packet, its three repeats and their
					     * delays, before the frame comes back */

/* ESB's address: a Belka's the set's with her number in its prefix, the high byte, so that she
 * alone acknowledges what Povodok sends her, every Belka on its channel listening; a new Belka's
 * in the taking her chip's low 4 B (taking.h). The base is the address's low three bytes, the
 * prefix its high byte, in the frame and on ESB alike */
#define LINK_ESB_ADDRESS(set, n)     ((uint32_t)(set) ^ ((uint32_t)(n) << 24))
#define LINK_ESB_CHANNEL(c)          (2u + 2u * (c))   /* ESB's 2400 + ch MHz for 2402 + 2c */

/* the radio's turns, in µs: the datasheet's (11.14.8) and the margins the kit's */
#define LINK_TX_LEAD_US      40u   /* TXEN before a packet's first bit: the fast ramp-up; the
				    * start to the first bit on the air the kit's */
#define LINK_RX_RAMP_US      40u   /* RXEN before the receiver listens: the fast ramp-up */
#define LINK_RX_EARLY_US     10u   /* listening before a packet's earliest instant */
#define LINK_OFF_US           5u   /* a window closed before the TXEN after it: the receiver off
				    * in 1 µs */
#define LINK_TX_OFF_US        5u   /* a window enabled after one's own packet's last bit: the
				    * transmitter's off time, not read in the sheet yet, the kit's;
				    * the receiver ready 5 µs before the next SYNC */
#define LINK_RETUNE_US       40u   /* between two actions on two channels: the radio's interrupt
				    * sets the next channel */
#define LINK_DRIFT_US         1u   /* a window widened by each period since a SYNC was taken:
				    * 50 ppm of 20 ms, the two crystals apart */
#define LINK_WIDE_PERIODS   500u   /* ten seconds without a SYNC taken: the whole period listened */
/* the thread's: what is heard, the logic and the packet made, before its TXEN — the kit's */
#define LINK_PREP_US        200u
/* Povodok 1's PASS this long into its window, the MISS 50 µs before the window heard and the
 * PASS made from it; Povodoks 2 and 3 at their windows' starts, a PASS heard within LINK_PREP_US
 * of one's own not yet counted in it, its items passed twice */
#define LINK_PASS1_DELAY_US 250u
/* the logic's period ends here: the last PASS over, before the measurement and the next SYNCs */
#define LINK_END_US       19200u
#define LINK_PASS_RX_END_US 19150u   /* the PASSes listened to here */
#define LINK_SEARCH_RX_END_US 19700u /* a searching Povodok's HEREs */
/* the noise: LINK_MEASURE_SAMPLES of RSSI in a row, their mean, once the receiver listens on the
 * channel measured; Povodok's from TT_MEASURE_AT_US, ending in time for the next SYNCs */
#define LINK_MEASURE_SAMPLES   8u
#define LINK_RSSI_SETTLE_US   15u    /* the receiver's RSSI settled after the ramp-up: Nordic's
				      * 802.15.4 driver's RSSI_SETTLE_TIME_US, the kit's to confirm */
#define LINK_MEASURE_GAP_US    5u    /* between two samples */
#define LINK_MEASURE_US       60u    /* after the ramp-up: the settling and the samples, 55 µs */
#define LINK_MEASURE_END_US 19940u

/* every use of the logic's struct outside the link's thread, under this lock: main's and
 * MCUmgr's group 64 (shared/strelka_mgmt_zephyr.c); the link's thread takes it around each call
 * of the logic, waiting LINK_LOCK_US at most and leaving the step undone past it */
#define LINK_LOCK_US 2000u
void link_lock(void);
void link_unlock(void);

struct link_stats {
	uint32_t periods;
	uint32_t late;          /* an action whose instant had passed when it came to be armed */
	uint32_t crc;           /* packets with a bad CRC */
	uint32_t rx_full;       /* packets dropped, the thread behind */
	uint32_t unread;        /* packets frame_read refused */
	uint32_t sig;           /* SYNCs whose signature failed */
	uint32_t lock_missed;   /* steps left undone, the lock held elsewhere */
	uint32_t esb_turns;
	uint32_t stuck;         /* the radio reset, an action's end long past */
};
void link_stats_get(struct link_stats *s);

/* the Belka: the link's thread started on the logic `l`, its chip's ID for the taking's address,
 * the radio at the full power, +8 dBm, or +5 (unit_table.h, UT_FULL) */
int link_belka_start(struct belka_link *l, uint64_t chip, bool full);
/* the Belka's main defines them; the link calls them on its thread. The facts and the live view's
 * body with the lock held: the body of the period's steps for the LIVE of `code`, its bytes */
void link_belka_facts(struct belka_facts *f);
size_t link_belka_live(uint8_t code, uint8_t body[LIVE_BODY_MAX]);
/* each period's end, the lock let go: what belka_link_period_end said — the record started,
 * paused, resumed or stopped, the unit asleep or off */
void link_belka_period(const struct belka_period_out *o);

/* Povodok: the link's thread started on the logic `l`, the radio at the full power or +5 dBm */
int link_povodok_start(struct povodok_link *l, bool full);
/* Povodok's main defines it; the link calls it after the PASSes of each period, the gathering
 * whole, the lock held: the live view's messages go to the phone from it */
void povodok_period_done(void);

#endif
