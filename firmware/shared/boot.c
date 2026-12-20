/* NIC-Strelka — the boot log kept (boot.h; FIRMWARE.md, The boot log). The record is NIC-SDK's,
 * 64 B with its own CRC. The records in a ZMS of their own, Zephyr's store for the RRAM, in the
 * partition bootlog_partition, 12 KB, three sectors of 4 KB: a record's id its number modulo 64,
 * so that the 65th start takes the first's place; 64 records of 64 B with their entries of 16 B
 * are 5 KB, more than a sector, and ZMS keeps one sector free. A start writes its record three
 * times: begun, its steps done, closed; and the start before once more, when its end is learnt
 * only now. The running start's record in RAM too, its last words, in boot_words, a reserved
 * region of 64 B no image's linker places anything in and MCUboot leaves alone, good by the
 * record's own CRC: it outlives a soft reset and a lockup, not the watchdog's reset, which
 * clears RAM (nRF54LM20A datasheet v1.0, table 22). The step running is in GPREGRET[0], which
 * outlives every reset but a power-on, a brownout and a glitch, so that a start the watchdog
 * ends names the step it stopped in. Built against nRF Connect SDK v3.4.0, not run on hardware:
 * the kit decides it. */
#include <errno.h>
#include <stddef.h>
#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/devicetree.h>
#include <zephyr/dfu/mcuboot.h>
#include <zephyr/fatal.h>
#include <zephyr/kvss/zms.h>
#include <zephyr/logging/log.h>
#include <zephyr/logging/log_ctrl.h>
#include <zephyr/storage/flash_map.h>
#include <hal/nrf_power.h>
#include <hal/nrf_reset.h>
#include "boot.h"
#include "gauge.h"
#include "pmic.h"
#include "protocol.h"

LOG_MODULE_REGISTER(boot, LOG_LEVEL_INF);

#define WORDS_NODE  DT_NODELABEL(boot_words)
#define STEP_MARK   0xB0u           /* GPREGRET[0]: B0h and the step running */
#define STEP_GPREG  0               /* GPREGRET[0]; power.c's mark is in GPREGRET[1] */

BUILD_ASSERT(BOOTLOG_BYTES <= DT_REG_SIZE(WORDS_NODE), "boot_words too small");

extern void sys_arch_reboot(int type);

static uint8_t *const words = (uint8_t *)DT_REG_ADDR(WORDS_NODE);   /* a record, packed */
static struct zms_fs fs;
static bool mounted, begun;
static struct bootlog now;          /* this start's */
static int64_t began_at, step_at;
static K_MUTEX_DEFINE(lock);

static int mount(void)
{
	const struct flash_area *fa;
	struct flash_sector sector;
	uint32_t count = 1;
	int rc = flash_area_open(PARTITION_ID(bootlog_partition), &fa);

	if (rc) {
		return rc;
	}
	rc = flash_area_get_sectors(PARTITION_ID(bootlog_partition), &count, &sector);
	if (rc != 0 && rc != -ENOMEM) {
		flash_area_close(fa);
		return rc;
	}
	fs.flash_device = fa->fa_dev;
	fs.offset = fa->fa_off;
	fs.sector_size = sector.fs_size;
	fs.sector_count = fa->fa_size / sector.fs_size;
	flash_area_close(fa);
	return zms_mount(&fs);
}

static uint32_t seconds(void)
{
	return (uint32_t)((k_uptime_get() - began_at) / 1000);
}

static void words_put(void)
{
	bootlog_pack(&now, words);
}

static uint32_t number_of(const uint8_t rec[BOOTLOG_BYTES])
{
	return rec[0] | (uint32_t)rec[1] << 8 | (uint32_t)rec[2] << 16 | (uint32_t)rec[3] << 24;
}

static void put(const uint8_t rec[BOOTLOG_BYTES])
{
	uint32_t number = number_of(rec);
	ssize_t rc;

	if (!mounted) {
		return;
	}
	rc = zms_write(&fs, bootlog_slot(number), rec, BOOTLOG_BYTES);
	if (rc != (ssize_t)BOOTLOG_BYTES) {
		LOG_WRN("start %u not written (%d)", (unsigned)number, (int)rc);
	}
}

static void put_now(void)
{
	uint8_t rec[BOOTLOG_BYTES];

	k_mutex_lock(&lock, K_FOREVER);
	bootlog_pack(&now, rec);
	k_mutex_unlock(&lock);
	put(rec);
}

/* start `number`'s record: this start's as it stands, or the one kept */
static bool get(uint32_t number, uint8_t out[BOOTLOG_BYTES])
{
	if (number == now.number) {
		k_mutex_lock(&lock, K_FOREVER);
		bootlog_pack(&now, out);
		k_mutex_unlock(&lock);
		return true;
	}
	return mounted && zms_read(&fs, bootlog_slot(number), out, BOOTLOG_BYTES) ==
		(ssize_t)BOOTLOG_BYTES && number_of(out) == number;
}

void boot_begin(void)
{
	static const uint8_t fw[3] = { STRELKA_FW_MAJOR, STRELKA_FW_MINOR, STRELKA_FW_PATCH };
	uint32_t rr = nrf_reset_resetreas_get(NRF_RESET);
	uint32_t mark = nrf_power_gpregret_get(NRF_POWER, STEP_GPREG);
	uint8_t kept[BOOTLOG_BYTES], closed[BOOTLOG_BYTES];
	struct bootlog last, b;
	bool have = false;

	mounted = mount() == 0;
	if (!mounted) {
		LOG_ERR("the boot log's store not mounted");
	}
	for (unsigned id = 0; mounted && id < BOOTLOG_KEPT; id++) {
		if (zms_read(&fs, id, kept, sizeof(kept)) == (ssize_t)sizeof(kept) &&
		    bootlog_unpack(kept, &b) == 0 && (!have || b.number > last.number)) {
			last = b;
			have = true;
		}
	}
	/* the start before closed: its last words if they outlived the reset, its end told by this
	 * reset if none was, and the step it stopped in */
	if (have) {
		struct bootlog w;

		b = last;
		if (bootlog_unpack(words, &w) == 0 && w.number == last.number) {
			b = w;
		}
		if (b.end == BOOTLOG_END_UNKNOWN) {
			b.end = boot_end_from(rr);
			if ((mark & 0xF0u) == STEP_MARK) {
				boot_step_stopped(&b, mark & 0x0Fu);
			}
		}
		bootlog_pack(&last, kept);
		bootlog_pack(&b, closed);
		if (memcmp(kept, closed, sizeof(kept)) != 0) {
			put(closed);
		}
	}
	bootlog_new(&now, have ? last.number + 1u : 1u, (uint16_t)(rr & 0x7FFFu));
	memcpy(now.fw, fw, sizeof(fw));
	now.first_run = have && memcmp(last.fw, fw, sizeof(fw)) != 0;
	/* one image slot (Povodok's) has no test: its image is always the one kept */
	now.confirmed = IS_ENABLED(CONFIG_MCUBOOT_BOOTLOADER_MODE_SINGLE_APP) ||
			boot_is_img_confirmed();
	begun = true;
	began_at = step_at = k_uptime_get();
	nrf_power_gpregret_set(NRF_POWER, STEP_GPREG, STEP_MARK);
	words_put();
	put_now();
	LOG_INF("start %u, RESETREAS 0x%04x", (unsigned)now.number, (unsigned)rr);
}

void boot_step(unsigned step, int rc)
{
	int64_t t = k_uptime_get();

	if (!begun || step >= BOOTLOG_STEPS) {
		return;
	}
	k_mutex_lock(&lock, K_FOREVER);
	boot_step_done(&now, step, (uint32_t)(t - step_at), rc);
	step_at = t;
	if (step + 1u == BOOTLOG_STEPS) {
		now.took_10ms = (uint16_t)MIN((t - began_at) / 10, UINT16_MAX);
	}
	if (step == 0) {
		now.pmic = pmic_reset_cause();
	}
	if (step == 2 && gauge_present()) {
		now.cell_mv = gauge_mv();
	}
	words_put();
	k_mutex_unlock(&lock);
	if (rc < 0) {
		LOG_WRN("step %u failed (%d)", step, rc);
	}
	if (step + 1u < BOOTLOG_STEPS) {
		nrf_power_gpregret_set(NRF_POWER, STEP_GPREG, STEP_MARK | (step + 1u));
	} else {
		nrf_power_gpregret_set(NRF_POWER, STEP_GPREG, 0);
		put_now();
	}
}

void boot_live(uint8_t state, uint8_t fault)
{
	if (!begun) {
		return;
	}
	k_mutex_lock(&lock, K_FOREVER);
	now.own[0] = state;
	now.own[1] = fault;
	now.ran_s = seconds();
	words_put();
	k_mutex_unlock(&lock);
}

void boot_ending(uint8_t end)
{
	if (!begun) {
		return;
	}
	k_mutex_lock(&lock, K_FOREVER);
	if (now.end == BOOTLOG_END_UNKNOWN) {
		now.end = end;
		words_put();
	}
	k_mutex_unlock(&lock);
}

void boot_close(uint8_t end)
{
	if (!begun) {
		return;
	}
	k_mutex_lock(&lock, K_FOREVER);
	if (now.end == BOOTLOG_END_UNKNOWN) {
		now.end = end;
	}
	now.ran_s = seconds();
	words_put();
	k_mutex_unlock(&lock);
	nrf_power_gpregret_set(NRF_POWER, STEP_GPREG, 0);
	put_now();
}

size_t boot_all(uint8_t out[BOOTLOG_KEPT * BOOTLOG_BYTES])
{
	size_t n = 0;

	for (unsigned k = BOOTLOG_KEPT; begun && k-- > 0;) {
		if (now.number >= k && get(now.number - k, out + n)) {
			n += BOOTLOG_BYTES;
		}
	}
	return n;
}

int boot_page(uint32_t from, uint8_t *recs, unsigned max, unsigned *n, bool *more)
{
	uint8_t rec[BOOTLOG_BYTES];
	uint32_t seen = 0;

	*n = 0;
	*more = false;
	for (unsigned k = 0; begun && k < BOOTLOG_KEPT && k <= now.number; k++) {
		if (!get(now.number - k, rec) || seen++ < from) {
			continue;
		}
		if (*n == max) {
			*more = true;
			break;
		}
		memcpy(recs + *n * BOOTLOG_BYTES, rec, BOOTLOG_BYTES);
		(*n)++;
	}
	return 0;
}

/* a fatal error: its reason and where it fell in the last words, then a soft reset, which keeps
 * them, as the SDK's own handler restarts (nrf/lib/fatal_error) */
void k_sys_fatal_error_handler(unsigned int reason, const struct arch_esf *esf)
{
	LOG_PANIC();
	if (begun) {
		now.fatal = reason < 0xFFu ? (uint8_t)reason : 0xFEu;
#if defined(CONFIG_ARM)
		if (esf != NULL) {
			now.pc = esf->basic.pc;
		}
#else
		ARG_UNUSED(esf);
#endif
		if (now.end == BOOTLOG_END_UNKNOWN) {
			now.end = BOOTLOG_END_FAULT;
		}
		now.ran_s = seconds();
		words_put();
	}
	LOG_ERR("fatal error %u: restarting", reason);
	sys_arch_reboot(0);
	CODE_UNREACHABLE;
}
