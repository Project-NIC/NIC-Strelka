#include <string.h>
#include "crc32.h"
#include "unit_table.h"

/* layout 1 (FIRMWARE.md, The settings); a later layout adds after the last, never moves one */
const struct unit_table_entry unit_table[UT_COUNT] = {
	[UT_FULL] = { "full", "", 4, 1, 0, 1, 0, UNIT_BELKA | UNIT_POVODOK },   /* +8 dBm, else +5 */
	[UT_WARM] = { "warm", "s", 5, 2, 60, 3600, 600, UNIT_BELKA },  /* awake after 64/1 */
	[UT_FACE] = { "face", "s", 7, 1, 2, 30, 5, UNIT_BELKA },       /* a face measured */
	[UT_CAL_LEFT] = { "cal_left", "min", 8, 1, 1, 60, 10, UNIT_BELKA },  /* then dropped */
	[UT_SAVE] = { "save", "s", 9, 1, 1, 30, 3, UNIT_BELKA },       /* the card's record saved */
};
#define LAYOUT_END 10u                 /* layout 1's last value's end */

static void put(uint8_t *t, const struct unit_table_entry *e, uint16_t v)
{
	t[e->at] = (uint8_t)v;
	if (e->bytes == 2) {
		t[e->at + 1] = (uint8_t)(v >> 8);
	}
}

static void seal(uint8_t t[UNIT_TABLE_BYTES])
{
	uint32_t crc;

	t[0] = (uint8_t)LAYOUT_END;
	t[1] = 0;
	t[2] = (uint8_t)UNIT_TABLE_LAYOUT;
	t[3] = 0;
	crc = strelka_crc32(t, UNIT_TABLE_CRC_AT);
	for (unsigned k = 0; k < 4; k++) {
		t[UNIT_TABLE_CRC_AT + k] = (uint8_t)(crc >> (8 * k));
	}
}

void unit_table_defaults(uint8_t t[UNIT_TABLE_BYTES])
{
	memset(t, 0, UNIT_TABLE_BYTES);
	for (unsigned i = 0; i < UT_COUNT; i++) {
		put(t, &unit_table[i], unit_table[i].def);
	}
	seal(t);
}

uint16_t unit_table_get(const uint8_t t[UNIT_TABLE_BYTES], enum unit_table_index i)
{
	const struct unit_table_entry *e = &unit_table[i];

	return e->bytes == 2 ? (uint16_t)(t[e->at] | t[e->at + 1] << 8) : t[e->at];
}

bool unit_table_take(uint8_t t[UNIT_TABLE_BYTES], const uint8_t *kept, size_t len)
{
	uint32_t crc;
	unsigned end, layout;

	unit_table_defaults(t);
	if (kept == NULL || len != UNIT_TABLE_BYTES) {
		return false;
	}
	crc = (uint32_t)kept[UNIT_TABLE_CRC_AT] | (uint32_t)kept[UNIT_TABLE_CRC_AT + 1] << 8 |
	      (uint32_t)kept[UNIT_TABLE_CRC_AT + 2] << 16 |
	      (uint32_t)kept[UNIT_TABLE_CRC_AT + 3] << 24;
	end = (unsigned)(kept[0] | kept[1] << 8);
	layout = (unsigned)(kept[2] | kept[3] << 8);
	if (crc != strelka_crc32(kept, UNIT_TABLE_CRC_AT) || layout == 0 ||
	    layout > UNIT_TABLE_LAYOUT || end > UNIT_TABLE_CRC_AT) {
		return false;
	}
	for (unsigned i = 0; i < UT_COUNT; i++) {
		const struct unit_table_entry *e = &unit_table[i];
		uint16_t v;

		if (e->at + e->bytes > end) {
			continue;                /* an earlier layout's: this one at its default */
		}
		v = e->bytes == 2 ? (uint16_t)(kept[e->at] | kept[e->at + 1] << 8) : kept[e->at];
		if (v >= e->min && v <= e->max) {
			put(t, e, v);
		}
	}
	seal(t);
	return true;
}

int unit_table_set(uint8_t t[UNIT_TABLE_BYTES], const char *name, size_t name_len, int64_t v,
		   uint8_t kind)
{
	for (unsigned i = 0; i < UT_COUNT; i++) {
		const struct unit_table_entry *e = &unit_table[i];

		if (!(e->kinds & kind) || strlen(e->name) != name_len ||
		    memcmp(e->name, name, name_len) != 0) {
			continue;
		}
		if (v < e->min || v > e->max) {
			return -2;
		}
		put(t, e, (uint16_t)v);
		seal(t);
		return (int)i;
	}
	return -1;
}
