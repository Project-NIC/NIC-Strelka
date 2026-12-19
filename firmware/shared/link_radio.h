/* NIC-Strelka — the link's radio: Strelka's frame on the RADIO's registers and ESB's turns
 * (shared/link.h). The frame's packet as protocol.h lays it out — who in S0, the length in LENGTH,
 * Strelka's S0 in an S1 of 8 bits, a preamble of 16 bits, the address a base of 3 B and its
 * prefix, a CRC of 3 B — at 2 Mbit/s, the fast ramp-up on. The CRC and the whitening are
 * Bluetooth LE's, the link's choice: the CRC's polynomial x^24 + x^10 + x^9 + x^6 + x^4 + x^3 +
 * x + 1 from 0x555555, the address left out of it; the whitening x^7 + x^4 + 1 from the channel's
 * number with bit 6 set. A plan of actions in time's order: each enabled by TIMER22's COMPARE[2]
 * — TXEN or RXEN, the radio's subscription switched between them — and a window ended by
 * COMPARE[5] on DISABLE, both routed across the domains by nrfx_gppi as RADIO.END is to
 * TIMER22's CAPTURE[1] (shared/clock.h). The radio's interrupt arms the next action's compare
 * once the current one is enabled and sets the next one's registers once the current one is over:
 * a packet's pointer before its START, a new channel with LINK_RETUNE_US between. */
#ifndef STRELKA_LINK_RADIO_H
#define STRELKA_LINK_RADIO_H

#include <stdbool.h>
#include <stdint.h>
#include <esb.h>
#include "protocol.h"

enum link_act_kind {
	LINK_RX,
	LINK_TX,
	LINK_MEASURE,
};

struct link_act {
	uint8_t kind;
	uint8_t channel;                 /* 0–39 */
	uint32_t address;
	uint64_t at;                     /* TXEN's or RXEN's instant on the local timer */
	uint64_t end;                    /* a window's DISABLE; a packet's last bit on the air */
	const struct strelka_packet *tx; /* LINK_TX: ready when pushed, untouched until sent */
};

struct link_rx {                     /* a packet received with a good CRC */
	uint64_t end;                    /* its END, captured by TIMER22 */
	int8_t rssi;
	uint8_t channel;
	uint16_t len;                    /* its bytes in RAM, who to the body's end */
	struct strelka_packet p;
};

/* microseconds into ticks of TIMER22 */
#define LINK_TICKS(us) ((uint64_t)(us) * 16u)

int link_radio_init(bool full);
/* an action at the plan's end, in time's order; one whose instant has passed when its turn comes
 * is let go and counted late */
void link_radio_push(const struct link_act *a);
/* the window in the radio, or armed, ended at `end` instead, sooner: a new Belka's for her HERE */
void link_radio_cut(uint64_t end);
/* the lock of shared/link.h for a step of the link's thread: LINK_LOCK_US at most, false past it,
 * the step left undone and counted */
bool link_lock_try(void);
uint32_t link_lock_missed(void);
/* the end of the last action pushed, 0 none waiting */
uint64_t link_radio_last_end(void);
/* a packet received, waiting until `until` on the local timer at most */
bool link_radio_get(struct link_rx *rx, uint64_t until);
/* the last measurement taken: true and the noise in dBm with its channel */
bool link_radio_noise(int8_t *dbm, uint8_t *channel);
/* everything planned let go and the radio disabled; and a check that the radio is not stuck,
 * an action's end long past */
void link_radio_reset(void);
void link_radio_check(void);
void link_radio_late(void);          /* counted late by the thread */
void link_radio_stats(uint32_t *late, uint32_t *crc, uint32_t *rx_full, uint32_t *stuck);

/* ESB's turn (shared/link.h, steps 1, 2 and 5): begun as the PTX or the PRX on the set's
 * channel `channel` (0–39) at `address`; the address changed while ESB is idle; ended */
int link_esb_begin(bool ptx, uint8_t channel, uint32_t address);
int link_esb_address(uint32_t address);
void link_esb_end(void);
/* ESB's events since the last call, BIT(ESB_EVENT_...), waiting until `until` at most */
uint32_t link_esb_wait(uint64_t until);

#endif
