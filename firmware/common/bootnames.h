/* NIC-Strelka — the units' names for the boot log (FIRMWARE.md, The boot log). The record of
 * 64 B and its line of text are NIC-SDK's, bootlog/bootlog.h, the same in every unit; a unit
 * gives its names: its steps, its reset register's and its PMIC's bits, its fatal reasons, and
 * its own two bytes — its state and its fault. Here too what a unit's start does with a record
 * that is Strelka's own: a step's result from its errno, the end told by the next reset. Plain
 * C11, for the units and the host's tests; the keeping is shared/boot.c's. */
#ifndef STRELKA_BOOTNAMES_H
#define STRELKA_BOOTNAMES_H

#include "bootlog.h"

#define BOOT_A_PAGE    4u           /* 64/26's records a frame */
#define BOOT_LINE_MAX  640u         /* a line's room: the most NIC-SDK's page gives one */

/* RESET.RESETREAS, the bits the firmware reads itself (nRF54LM20A datasheet v1.0, 5.8.11.1;
 * Nordic's nrf54lm20a_types.h): none set, a power-on */
#define BOOT_RR_PIN     (1u << 0)
#define BOOT_RR_DOG0    (1u << 1)
#define BOOT_RR_DOG1    (1u << 2)
#define BOOT_RR_SREQ    (1u << 6)
#define BOOT_RR_LOCKUP  (1u << 7)

/* the steps of a start, in the order main takes them; each unit's own */
enum boot_step_belka {              /* the Belka and Kryska */
	BOOT_B_PMIC, BOOT_B_SETTINGS, BOOT_B_GAUGE, BOOT_B_POWER, BOOT_B_LINK, BOOT_B_CLOCK,
	BOOT_B_SENSOR, BOOT_B_CARD, BOOT_B_FS, BOOT_B_SET_FILE, BOOT_B_USB_SMP, BOOT_B_WATCHDOG,
};
enum boot_step_povodok {
	BOOT_P_PMIC, BOOT_P_SETTINGS, BOOT_P_GAUGE, BOOT_P_POWER, BOOT_P_LINK, BOOT_P_CLOCK,
	BOOT_P_USB, BOOT_P_NET, BOOT_P_BLE, BOOT_P_SMP, BOOT_P_LIVE, BOOT_P_WATCHDOG,
};

/* the names: a Belka's and Kryska's, with its state and fault as 64/0 says them; Povodok's, its
 * state's bit 0 the set recording, bit 1 its service mode */
extern const struct bootlog_names boot_names_belka, boot_names_povodok;

/* step i done after `ms` of its own, its result rc: 0 good; -ENODEV absent, -ETIMEDOUT no answer
 * in time, any other negative errno an error; the first failure's errno kept */
void boot_step_done(struct bootlog *b, unsigned i, uint32_t ms, int rc);
/* the start stopped in step i, told by the start after it: no answer in time */
void boot_step_stopped(struct bootlog *b, unsigned i);
/* how a run that wrote no end of its own ended, told by the next start's RESETREAS */
uint8_t boot_end_from(uint32_t next_resetreas);
/* n records, the oldest first, as BOOT.LOG's text: a start a line, a record whose CRC fails left
 * out. running: the last one's run is not over, its end not written. Each line is handed to put
 * with its length; returns the lines written, or -1 when put returned other than 0. */
int boot_text(const uint8_t *recs, unsigned n, bool running, const struct bootlog_names *names,
	      int (*put)(void *ctx, const char *line, size_t len), void *ctx);

#endif
