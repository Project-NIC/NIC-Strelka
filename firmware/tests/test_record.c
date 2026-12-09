/* The record's blocks and a session composed, as RECORD.md has them: the CRC-32's check value,
 * every block's CRC read back, and five sessions written to the files named on the command line
 * — whole, with steps 5 and 77 lost, at 4 kHz with a table of two blocks, without a table, and
 * keeping the high-g channel — which tools/test_firmware.py holds byte for byte against
 * tools/strelka_record.py's composer, NIC-SDK's writer in Python. */
#include <stdio.h>
#include <string.h>
#include "crc32.h"
#include "session.h"
#include "test.h"

static const char TABLE[] = "kind;horse\nname;Bára\nnote;\"Od jara kulhá vpravo vpředu.\n"
			    "Klusána na kruhu.\"\nbelka;chip;code;place;kind\n"
			    "3;1122334455667788;HD;hlava, nánosník;Z\n2;0123456789ABCDF0;WI;kohoutek;K\n";

static void to_file(const uint8_t block[REC_BLOCK_BYTES], void *ctx)
{
	CHECK(rec_block_ok(block));
	fwrite(block, 1, REC_BLOCK_BYTES, (FILE *)ctx);
}

/* a session of `steps` steps composed into memory, the high-g channel kept or not: the head and
 * its continuation, then every block numbered in its order from 0 — the table, the constants, the
 * streams' blocks, the indexes — the end the last, its counts the session's */
static uint8_t mem[64][REC_BLOCK_BYTES];
static unsigned mem_n;

static void to_mem(const uint8_t block[REC_BLOCK_BYTES], void *ctx)
{
	(void)ctx;
	CHECK(mem_n < 64);
	memcpy(mem[mem_n++], block, REC_BLOCK_BYTES);
}

static uint32_t le32(const uint8_t *b)
{
	return (uint32_t)b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24;
}

static void check_counts(int steps, bool hg)
{
	struct rec_session cfg = { .session = 9, .belka = 1, .rate_hz = 100, .n = 1,
				   .first_period = 500, .sensor = "LSM6DSV320X",
				   .imu = { .acc_range = 16, .acc_step_ng = 488000, .gyro_range = 2000,
					    .gyro_step_ndps = 70000000, .hg_range = hg ? 320 : 0,
					    .hg_step_ng = 10417000 } };
	static struct session s;
	unsigned ends = 0, hgs = 0;

	mem_n = 0;
	session_begin(&s, &cfg, "belka;chip\n1;0\n", to_mem, NULL);
	for (int k = 0; k < steps; k++) {
		struct strelka_step step = { { 1, 2, 3 }, { 4, 5, 6 } };
		struct session_step_info info = { 0, -60, 0, 1, false, false };
		int16_t high[3] = { 7, 8, 9 };

		session_step(&s, &step, hg ? high : NULL, &info, 2500, 3300);
	}
	session_end(&s, END_SYNC_STOP, 0);
	CHECK(rec_is_head(mem[0]) && mem[0][REC_HEAD_BLOCKS_AT] == REC_HEADS &&
	      mem[1][5] == REC_HEAD_MORE && mem[2][0] == REC_TABLE && mem[3][0] == REC_CONST);
	for (unsigned i = REC_HEADS; i < mem_n; i++) {
		CHECK(rec_block_ok(mem[i]) && le32(mem[i] + REC_NUMBER_AT) == i - REC_HEADS);
		hgs += mem[i][0] == REC_HG;
		if (mem[i][0] == REC_END) {
			CHECK(i == mem_n - 1 && le32(mem[i] + REC_END_STEPS_AT) == (uint32_t)steps &&
			      le32(mem[i] + REC_END_BLOCKS_AT) == mem_n - REC_HEADS &&
			      mem[i][REC_END_WHY_AT] == END_SYNC_STOP);
			ends++;
		}
	}
	CHECK(ends == 1 && hgs == (hg ? (unsigned)(steps + REC_HG_STEPS - 1) / REC_HG_STEPS : 0));
}

/* the table four times over, 584 B: two blocks of the table */
static char long_table[4 * sizeof(TABLE)];

static void write_session(const char *path, const int *lose, int lost, uint32_t rate, uint8_t n,
			  const char *table, bool hg)
{
	FILE *f = fopen(path, "wb");
	struct rec_calibration cal = { { 0 }, { 32768, 32768, 32768 }, { 0 },
				       { 96, -96, 97, -95, 98, -94 } };
	struct rec_session cfg = {
		.session = 7, .belka = 3, .chip = 0x1122334455667788ull, .fw = { 0, 5, 0 },
		.rate_hz = rate, .n = n, .first_period = 1000, .time_us = 1700000000000000ull,
		.time_period = 990, .tz_min = 120, .clock = CLOCK_STEERED, .sensor = "LSM6DSV320X",
		.cal_temp = 2550, .cal_time = 0,
		.imu = {
			.acc_range = 16, .acc_step_ng = 488000, .gyro_range = 2000,
			.gyro_step_ndps = 70000000, .hg_range = hg ? 320 : 0, .hg_step_ng = 10417000,
			.cal = &cal, .cal_acc_range = 16, .cal_acc_step_ng = 488000,
			.cal_gyro_range = 2000, .cal_gyro_step_ndps = 70000000, .cal_hg_range = 320,
			.cal_hg_step_ng = 10417000,
		},
	};
	static struct session s;

	CHECK(f != NULL);
	session_begin(&s, &cfg, table, to_file, f);
	for (int k = 0; k < 130; k++) {
		int m = k % 300;
		struct strelka_step step = { { (int16_t)m, (int16_t)-m, 16384 },
					     { 0, (int16_t)(100 * m), (int16_t)(100 - 100 * m) } };
		struct session_step_info info = { k % 7 - 3, (int8_t)(-60 - k % 5), (uint8_t)(k % 4),
						  (uint8_t)(1 + k % 4), false, false };

		int16_t high[3] = { (int16_t)m, (int16_t)(2 * m), 96 };

		for (int i = 0; i < lost; i++) {
			if (lose[i] == k) {
				for (int j = 0; j < 3; j++) {
					step.a[j] = step.g[j] = high[j] = REC_STEP_MISSING;
				}
			}
		}
		if (k == 9) {
			step.a[1] = INT16_MIN;           /* a reading at the sensor's least */
		}
		session_step(&s, &step, hg ? high : NULL, &info, 2512, 3290);
	}
	session_end(&s, END_SYNC_STOP, 0);
	CHECK(s.steps == 130 && !s.open);
	fclose(f);
}

int main(int argc, char **argv)
{
	int16_t m;
	int8_t e;

	CHECK(argc == 6);
	CHECK(strelka_crc32("123456789", 9) == 0xCBF43926u);
	CHECK(strelka_crc32_more(strelka_crc32("1234", 4), "56789", 5) == 0xCBF43926u);
	OK("the CRC-32's check value");

	rec_scale(488000, &m, &e);
	CHECK(m == 488 && e == -6);
	rec_scale(10417000, &m, &e);
	CHECK(m == 10417 && e == -6);
	rec_scale(976562, &m, &e);
	CHECK(m == 9766 && e == -7);
	rec_scale(20000000, &m, &e);
	CHECK(m == 2 && e == -2);
	rec_scale(0, &m, &e);
	CHECK(m == 1 && e == 0);
	CHECK(rec_clip(INT16_MIN) == -32767 && rec_clip(40000) == 32767 && rec_clip(-5) == -5);
	OK("a step as MUF's mantissa and power of ten, exact or rounded; a reading never the lost one");

	/* every length from 1 to 400 steps, each stream's last block cut short anywhere */
	for (int steps = 1; steps <= 400; steps++) {
		check_counts(steps, false);
		check_counts(steps, true);
	}
	OK("every block numbered in its order in sessions of 1 to 400 steps, the high-g kept or not, "
	   "the end the last with the session's counts");

	write_session(argv[1], NULL, 0, 100, 10, TABLE, false);
	{
		int lose[2] = { 5, 77 };

		write_session(argv[2], lose, 2, 100, 10, TABLE, false);
		write_session(argv[5], lose, 2, 100, 10, TABLE, true);
	}
	for (int i = 0; i < 4; i++) {
		strcat(long_table, TABLE);
	}
	write_session(argv[3], NULL, 0, 4000, 1, long_table, false);
	write_session(argv[4], NULL, 0, 100, 10, NULL, false);
	OK("five sessions composed for Python: 100 Hz whole and with steps lost, 4 kHz with N 1 "
	   "and a table of two blocks, one without a table, and one keeping the high-g channel");
	printf("RECORD OK\n");
	return 0;
}
