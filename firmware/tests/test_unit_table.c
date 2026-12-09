/* A unit's settings as one table (common/unit_table.c): the defaults; a value set by its name
 * within its limits and for its kind of unit alone; a kept table taken back whole, a spoilt one
 * and one of a later layout not at all, an earlier layout's with the values it lacks at their
 * defaults. */
#include <stdio.h>
#include <string.h>
#include "crc32.h"
#include "test.h"
#include "unit_table.h"

static void reseal(uint8_t *t)
{
	uint32_t crc = strelka_crc32(t, UNIT_TABLE_CRC_AT);

	for (unsigned k = 0; k < 4; k++) {
		t[UNIT_TABLE_CRC_AT + k] = (uint8_t)(crc >> (8 * k));
	}
}

int main(void)
{
	uint8_t t[UNIT_TABLE_BYTES], kept[UNIT_TABLE_BYTES], back[UNIT_TABLE_BYTES];

	CHECK(!unit_table_take(t, NULL, 0));
	for (unsigned i = 0; i < UT_COUNT; i++) {
		CHECK(unit_table_get(t, (enum unit_table_index)i) == unit_table[i].def);
	}
	CHECK(unit_table_get(t, UT_WARM) == 600 && unit_table_get(t, UT_SAVE) == 3);
	OK("every value at its default when nothing is kept");

	CHECK(unit_table_set(t, "face", 4, 7, UNIT_BELKA) == UT_FACE);
	CHECK(unit_table_set(t, "warm", 4, 1200, UNIT_BELKA) == UT_WARM);
	CHECK(unit_table_set(t, "face", 4, 31, UNIT_BELKA) == -2);
	CHECK(unit_table_set(t, "face", 4, -1, UNIT_BELKA) == -2);
	CHECK(unit_table_set(t, "fac", 3, 7, UNIT_BELKA) == -1);
	CHECK(unit_table_set(t, "warm", 4, 900, UNIT_POVODOK) == -1);
	CHECK(unit_table_set(t, "full", 4, 1, UNIT_POVODOK) == UT_FULL);
	CHECK(unit_table_set(t, "cal_left", 8, 20, UNIT_BELKA) == UT_CAL_LEFT);
	CHECK(unit_table_set(t, "save", 4, 9, UNIT_BELKA) == UT_SAVE);
	CHECK(unit_table_get(t, UT_FACE) == 7 && unit_table_get(t, UT_WARM) == 1200 &&
	      unit_table_get(t, UT_FULL) == 1);
	OK("a value set by its name, within its limits, for its kind of unit alone");

	memcpy(kept, t, sizeof(kept));
	CHECK(unit_table_take(back, kept, sizeof(kept)) && memcmp(back, t, sizeof(t)) == 0);
	kept[8] ^= 1;
	CHECK(!unit_table_take(back, kept, sizeof(kept)) && unit_table_get(back, UT_FACE) == 5);
	CHECK(!unit_table_take(back, t, sizeof(t) - 1));
	OK("a kept table taken back whole; a spoilt or short one leaves the defaults");

	memcpy(kept, t, sizeof(kept));
	kept[0] = 8;                                     /* an earlier layout's: to face alone */
	reseal(kept);
	CHECK(unit_table_take(back, kept, sizeof(kept)));
	CHECK(unit_table_get(back, UT_FACE) == 7 && unit_table_get(back, UT_WARM) == 1200 &&
	      unit_table_get(back, UT_CAL_LEFT) == 10 && unit_table_get(back, UT_SAVE) == 3);
	kept[2] = UNIT_TABLE_LAYOUT + 1;                 /* a later layout's: not this firmware's */
	reseal(kept);
	CHECK(!unit_table_take(back, kept, sizeof(kept)));
	OK("an earlier layout's table taken, its missing values at their defaults; a later not");
	printf("UNIT TABLE OK\n");
	return 0;
}
