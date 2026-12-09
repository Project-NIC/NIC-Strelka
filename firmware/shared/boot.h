/* NIC-Strelka — the boot log kept (FIRMWARE.md, The boot log): NIC-SDK's record of 64 B for
 * every start, the last 64 in a ZMS of their own in the RRAM's partition bootlog_partition, the
 * running start's in RAM too. Built against nRF Connect SDK v3.4.0, not run on hardware: the kit
 * decides it. */
#ifndef STRELKA_BOOT_H
#define STRELKA_BOOT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "bootnames.h"

/* the start's record begun, main's first call: RESETREAS read before power_start clears it, the
 * start before closed, the new record written */
void boot_begin(void);
/* a step of the start done, its time since the step before and its result, a negative errno a
 * failure; step 0, the PMIC's, reads its reset cause too, step 2, the gauge's, the cell; the
 * last gives the start's whole time and is written */
void boot_step(unsigned step, int rc);
/* the running unit's state and fault, once a second, and its seconds: in RAM alone */
void boot_live(uint8_t state, uint8_t fault);
/* how the run is ending, enum bootlog_end, kept unless told before; in RAM alone */
void boot_ending(uint8_t end);
/* the record written before the power goes or the unit restarts itself, `end` if none told:
 * power.c's */
void boot_close(uint8_t end);
/* every record kept, the oldest first, this start's as it stands; the bytes, BOOTLOG_KEPT at
 * the most */
size_t boot_all(uint8_t out[BOOTLOG_KEPT * BOOTLOG_BYTES]);
/* 64/26: the records from `from` back, the newest 0, at most max */
int boot_page(uint32_t from, uint8_t *recs, unsigned max, unsigned *n, bool *more);

#endif
