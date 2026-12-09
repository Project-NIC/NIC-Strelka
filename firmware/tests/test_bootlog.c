/* NIC-Strelka — the boot log on the host (common/bootnames.h), the record and its line NIC-SDK's:
 * a step's result from its errno and the first failure kept, the step a start stopped in, the
 * end told by the next reset, the units' names in the line, records as BOOT.LOG's text; two
 * records and their lines printed for tools/strelka_bootlog.py to print the same */
#include <errno.h>
#include <string.h>

#include "bootnames.h"
#include "protocol.h"
#include "test.h"

static int put(void *ctx, const char *line, size_t len)
{
	(void)len;
	strcat(ctx, line);
	return 0;
}

static int refuse(void *ctx, const char *line, size_t len)
{
	(void)ctx;
	(void)line;
	(void)len;
	return -1;
}

static void show(const char *what, const struct bootlog *b, const struct bootlog_names *names)
{
	uint8_t out[BOOTLOG_BYTES];
	char line[BOOT_LINE_MAX];

	bootlog_pack(b, out);
	CHECK(bootlog_line(b, names, false, line, sizeof(line)) > 0);
	printf("%s ", what);
	for (unsigned i = 0; i < BOOTLOG_BYTES; i++) {
		printf("%02x", out[i]);
	}
	printf(" %s", line);
}

int main(void)
{
	struct bootlog b, p;
	uint8_t recs[3 * BOOTLOG_BYTES];
	char text[3 * BOOT_LINE_MAX] = "";

	bootlog_new(&b, 513, BOOT_RR_SREQ);
	b.fw[1] = STRELKA_FW_MINOR;
	b.fw[2] = STRELKA_FW_PATCH;
	b.pmic = 0x40;                                  /* the soft reset's, SWRESET */
	b.first_run = true;
	b.cell_mv = 3290;
	boot_step_done(&b, BOOT_B_PMIC, 12, 0);
	boot_step_done(&b, BOOT_B_SETTINGS, 4, 0);
	boot_step_done(&b, BOOT_B_SENSOR, 30, -ETIMEDOUT);
	boot_step_done(&b, BOOT_B_CARD, 9000, -ENODEV);
	boot_step_done(&b, BOOT_B_FS, 0, -EIO);         /* the first failure's code stays */
	boot_step_done(&b, BOOTLOG_STEPS, 10, -1);      /* beyond the steps: nothing */
	CHECK(b.step[BOOT_B_PMIC] == bootlog_step(BOOTLOG_GOOD, 12));
	CHECK(b.step[BOOT_B_SENSOR] == bootlog_step(BOOTLOG_TIMEOUT, 30));
	CHECK(b.step[BOOT_B_CARD] == bootlog_step(BOOTLOG_ABSENT, BOOTLOG_MS_MAX));
	CHECK(b.step[BOOT_B_FS] == bootlog_step(BOOTLOG_ERROR, 0) && b.err == ETIMEDOUT);
	CHECK(b.step[BOOT_B_GAUGE] == bootlog_step(BOOTLOG_NOT_REACHED, 0));
	OK("a step's result from its errno, the first failure's kept");

	boot_step_stopped(&b, BOOT_B_SET_FILE);
	boot_step_stopped(&b, BOOTLOG_STEPS);           /* beyond the steps: nothing */
	CHECK(b.step[BOOT_B_SET_FILE] == bootlog_step(BOOTLOG_TIMEOUT, 0));
	OK("the step a start stopped in, marked by the start after");

	CHECK(boot_end_from(BOOT_RR_DOG1) == BOOTLOG_END_WATCHDOG);
	CHECK(boot_end_from(BOOT_RR_LOCKUP) == BOOTLOG_END_FAULT);
	CHECK(boot_end_from(BOOT_RR_SREQ) == BOOTLOG_END_RESTART);
	CHECK(boot_end_from(BOOT_RR_PIN) == BOOTLOG_END_UNKNOWN);
	CHECK(boot_end_from(0) == BOOTLOG_END_UNKNOWN);
	OK("the end told by the next start's reset");

	/* a Belka's start, whole, its sensor failed, switched off by magnet A */
	bootlog_new(&b, 513, BOOT_RR_SREQ);
	b.fw[1] = STRELKA_FW_MINOR;
	b.fw[2] = STRELKA_FW_PATCH;
	b.pmic = 0x40;
	b.first_run = true;
	b.cell_mv = 3290;
	for (unsigned i = 0; i < BOOTLOG_STEPS; i++) {
		boot_step_done(&b, i, 10 * i, i == BOOT_B_SENSOR ? -EIO : 0);
	}
	b.took_10ms = 71;
	b.end = BOOTLOG_END_SWITCH;
	b.own[0] = BELKA_RECORDING_ALONE;
	b.own[1] = FAULT_SETTINGS_REFUSED;
	b.ran_s = 4500;
	/* Povodok's, a fault in its service mode */
	bootlog_new(&p, 77, BOOT_RR_PIN);
	p.fw[1] = STRELKA_FW_MINOR;
	p.fw[2] = STRELKA_FW_PATCH;
	p.confirmed = true;
	p.cell_mv = 4010;
	for (unsigned i = 0; i < BOOTLOG_STEPS; i++) {
		boot_step_done(&p, i, 3 + i, 0);
	}
	p.took_10ms = 11;
	p.end = BOOTLOG_END_FAULT;
	p.fatal = 3;
	p.pc = 0x0003A5C1;
	p.own[0] = 2;
	p.ran_s = 61;

	bootlog_pack(&b, recs);
	b.number = 514;
	b.reset = 0;
	bootlog_pack(&b, recs + BOOTLOG_BYTES);
	b.number = 515;
	bootlog_pack(&b, recs + 2 * BOOTLOG_BYTES);
	recs[BOOTLOG_BYTES + 20] ^= 1;                  /* the middle one's CRC fails: left out */
	CHECK(boot_text(recs, 3, true, &boot_names_belka, put, text) == 2);
	CHECK(strstr(text, "start=513 reset=soft pmic=swreset ") == text);
	CHECK(strstr(text, " steps=pmic:0,settings:10,gauge:20,power:30,link:40,clock:50,"
			   "sensor:60:error,card:70,fs:80,set_file:90,usb_smp:100,watchdog:110 "
			   "took=710ms errno=5 end=switch state=recording_alone "
			   "fault=settings_refused ran=4500s\nstart=515 reset=power "));
	CHECK(!strstr(text, "start=514") && !strstr(strstr(text, "start=515"), " end="));
	CHECK(boot_text(recs, 3, true, &boot_names_belka, refuse, text) == -1);
	OK("the records as BOOT.LOG's text: the oldest first, a damaged one left out, the last running");

	b.number = 513;
	b.reset = BOOT_RR_SREQ;
	show("belka", &b, &boot_names_belka);
	show("povodok", &p, &boot_names_povodok);
	printf("BOOTLOG OK\n");
	return 0;
}
