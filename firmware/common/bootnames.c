/* NIC-Strelka — the units' names for the boot log, a step's result, the end told by the next
 * reset, and the text from a unit's records (bootnames.h; FIRMWARE.md, The boot log). */
#include "bootnames.h"

#include <errno.h>

/* RESET.RESETREAS, bits 0–14 (nRF54LM20A datasheet v1.0, 5.8.11.1) */
static const char *const reset[16] = {
	"pin", "watchdog0", "watchdog1", "ctrlap_soft", "ctrlap_hard", "ctrlap_pin", "soft",
	"lockup", "system_off", "lpcomp", "debug", "grtc", "nfc", "tamper", "vbus", "",
};
/* the nPM1300's RSTCAUSE, bits 0–6, its fields' own names (nPM1300 PS v1.1, 7.8.1.4) */
static const char *const pmic[8] = {
	"shipmodeexit", "bootmonitortimeout", "watchdogtimeout", "longpresstimeout",
	"thermalshutdown", "vsyslow", "swreset", "",
};
static const char *const step_belka[BOOTLOG_STEPS] = {
	"pmic", "settings", "gauge", "power", "link", "clock", "sensor", "card", "fs", "set_file",
	"usb_smp", "watchdog",
};
static const char *const step_povodok[BOOTLOG_STEPS] = {
	"pmic", "settings", "gauge", "power", "link", "clock", "usb", "net", "ble", "smp", "live",
	"watchdog",
};
/* Zephyr's K_ERR_*, from 0 */
static const char *const fatal[] = {
	"cpu_exception", "spurious_irq", "stack_chk_fail", "kernel_oops", "kernel_panic",
};
/* enum belka_state and enum belka_fault (protocol.h) */
static const char *const state_belka[] = {
	"recording", "recording_alone", "recording_searching", "paused", "waiting", "calibrating",
	"giving", "taking_firmware", "erasing",
};
static const char *const fault_belka[] = {
	"none", "no_card", "card_full", "write_failed", "fs_unreadable", "dropped", "sensor_silent",
	"clock_fallback", "cell_low", "charger", "pmic_silent", "no_calibration",
	"settings_refused",
};
/* Povodok's state: bit 0 the set recording, bit 1 its service mode */
static const char *const state_povodok[] = { "idle", "recording", "service", "recording+service" };

const struct bootlog_names boot_names_belka = {
	reset, pmic, step_belka, fatal, 5, { "state", "fault" }, { state_belka, fault_belka },
	{ 9, 13 },
};
const struct bootlog_names boot_names_povodok = {
	reset, pmic, step_povodok, fatal, 5, { "state", NULL }, { state_povodok, NULL }, { 4, 0 },
};

void boot_step_done(struct bootlog *b, unsigned i, uint32_t ms, int rc)
{
	if (i >= BOOTLOG_STEPS) {
		return;
	}
	b->step[i] = bootlog_step(rc >= 0 ? BOOTLOG_GOOD : rc == -ENODEV ? BOOTLOG_ABSENT :
				  rc == -ETIMEDOUT ? BOOTLOG_TIMEOUT : BOOTLOG_ERROR, ms);
	if (rc < 0 && b->err == 0) {
		b->err = rc < -255 ? 255 : (uint8_t)-rc;
	}
}

void boot_step_stopped(struct bootlog *b, unsigned i)
{
	if (i < BOOTLOG_STEPS) {
		b->step[i] = bootlog_step(BOOTLOG_TIMEOUT, b->step[i] & BOOTLOG_MS_MAX);
	}
}

uint8_t boot_end_from(uint32_t next_resetreas)
{
	if (next_resetreas & (BOOT_RR_DOG0 | BOOT_RR_DOG1)) {
		return BOOTLOG_END_WATCHDOG;
	}
	if (next_resetreas & BOOT_RR_LOCKUP) {
		return BOOTLOG_END_FAULT;
	}
	if (next_resetreas & BOOT_RR_SREQ) {
		return BOOTLOG_END_RESTART;
	}
	return BOOTLOG_END_UNKNOWN;
}

int boot_text(const uint8_t *recs, unsigned n, bool running, const struct bootlog_names *names,
	      int (*put)(void *ctx, const char *line, size_t len), void *ctx)
{
	static char line[BOOT_LINE_MAX];
	struct bootlog b;
	int lines = 0;

	for (unsigned i = 0; i < n; i++) {
		int len;

		if (bootlog_unpack(recs + i * BOOTLOG_BYTES, &b)) {
			continue;
		}
		len = bootlog_line(&b, names, running && i + 1 == n, line, sizeof(line));
		if (len < 0 || put(ctx, line, (size_t)len)) {
			return -1;
		}
		lines++;
	}
	return lines;
}
