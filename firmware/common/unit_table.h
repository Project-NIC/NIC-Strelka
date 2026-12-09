/* NIC-Strelka — a unit's settings as one table (FIRMWARE.md, The settings): 128 B kept whole under
 * one key, each value at its own place and named here, read and written by 64/25 through Povodok,
 * the application's editor made of the names, units and limits the unit gives. What only a
 * Povodok or only a Belka has is marked so; the rest of a unit's keeping — the set, its key, the
 * calibration, the gauge's state, the password — is no setting and stays apart. Plain C, held by
 * tests/test_unit_table.c and tests/test_smp.c. */
#ifndef STRELKA_UNIT_TABLE_H
#define STRELKA_UNIT_TABLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define UNIT_TABLE_BYTES  128u
#define UNIT_TABLE_LAYOUT 1u           /* bytes 2–3: grows, never moves a value */
#define UNIT_TABLE_CRC_AT 124u         /* the CRC-32 of bytes 0–123, as a record's block */

enum unit_table_kind {
	UNIT_BELKA = 1u << 0,          /* the Belka's firmware, Kryska's too */
	UNIT_POVODOK = 1u << 1,
};

enum unit_table_index {               /* the values, in the table's order */
	UT_FULL,
	UT_WARM,
	UT_FACE,
	UT_CAL_LEFT,
	UT_SAVE,
	UT_COUNT,
};

struct unit_table_entry {
	const char *name;              /* as 64/25 gives it */
	const char *unit;              /* "s", "min", or "" */
	uint8_t at, bytes;             /* its place in the table, from byte 4, and its width */
	uint16_t min, max, def;
	uint8_t kinds;                 /* enum unit_table_kind */
};

extern const struct unit_table_entry unit_table[UT_COUNT];

/* every value at its default, the table sealed */
void unit_table_defaults(uint8_t t[UNIT_TABLE_BYTES]);
/* a kept table taken: its CRC good and its layout this one or an earlier, the values it has
 * taken and the later ones at their defaults; false, every one at its default */
bool unit_table_take(uint8_t t[UNIT_TABLE_BYTES], const uint8_t *kept, size_t len);
uint16_t unit_table_get(const uint8_t t[UNIT_TABLE_BYTES], enum unit_table_index i);
/* the value named set, within its limits and for this kind of unit: its index, or -1 no such
 * name here, -2 out of its limits; the table sealed again */
int unit_table_set(uint8_t t[UNIT_TABLE_BYTES], const char *name, size_t name_len, int64_t v,
		   uint8_t kind);

#endif
