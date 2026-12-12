<div align="center">

# The record

**What a Belka writes on its card, to the byte.**

↑ [NIC-Strelka](README.md)

</div>

---

## The file

Each session is one file on the card's own file system, FAT32 or exFAT as the card comes, named
by the session's number and the Belka's, `S00007B03.MUFS` ([`PRINCIPLE.md`](PRINCIPLE.md), *The
memory*). The file is **MUF**, NIC-SDK's record format
([`MUF.md`](https://github.com/Project-NIC/NIC-SDK/blob/main/MUF.md)), in Strelka's profile, its
mark `MUFS`: blocks of 512 B, a sector of the card each, every number little-endian, every block
ending in a CRC-32 over its bytes 0–507 — IEEE's, as zlib's `crc32` and ZIP's, so that any tool
checks it. MUF's core — the head with its streams and groups, the first 12 B of every other block,
the order, the index — is `MUF.md`'s and is not repeated here; this page gives every byte the
profile decides. The firmware writes the file with NIC-SDK's writer, `muf/muf.c`; the tools read it
with NIC-SDK's reader, `tools/muf.py` ([`FIRMWARE.md`](FIRMWARE.md), *The record*).

```
[head] [head+] [table …] [constants]  D D H D I D D H …  S …  [index] … [end] [head] [head+]
```

- **The head and its continuation**, two blocks: who, when, the streams and their groups — each
  value's name, unit, step and range — below.
- **The set's table**, one block or more: what the user filled in the application — where each
  Belka sits, the units of the session and their kinds, the animal, the notes — the same in every
  Belka's file.
- **The constants**, one block: step 0's period, N, the clock and the calibration.
- **The streams' blocks**, each written as it fills, the streams interleaved (`MUF.md`, 9):
  **D** the data, 40 steps a block; **H** the hoof's high-g channel where the session keeps it
  beside the low-g, 80; **I** the information — what the clock and the radio did at each step —
  120; **S** the sensor's temperature and the cell, a step a second, 120.
- **An index** after every 200 numbered blocks, and one for the last range before the end, as
  `MUF.md` suggests it (A.5).
- **The end**, one block: why the record ended and how many steps and blocks it holds.
- **The head's blocks again**, after the end: MUF's mirror (`MUF.md`, 1), a file's head found from
  its end too.

Every block but the head's carries the session and its number — one count over the numbered
blocks, the table's first 0 — a gap a block lost (`MUF.md`, 4); its bytes 12–27, which MUF leaves
to the profile, are zeros but in the table, the end and the index.

**The room.** The file's room is taken whole at its start, and the head's blocks are written in its
last two blocks as soon as they are written at its start, MUF's mirror; when the session ends, the
head's blocks are written right after the end and the file is cut there, the room not written given
back ([`FIRMWARE.md`](FIRMWARE.md), *The record*). A file whose last two blocks are the same as its
first two, the block before them its own, is whole.

**The parts.** A file stops under 2 GiB, at a part's full length of 2 GiB less a block,
2 147 483 136 B, its last two blocks the head's, and the record goes on in its next part,
`S00007B03_2.MUFS`, begun with the head's blocks again (`MUF.md`, 1). A file of that length has a
next part and a shorter one is the record's last, so that Kryska's `_2` for a number recorded
again, its memory far smaller, is never taken for a part. Kryska's SD NAND is the same card,
soldered: the same files ([`kryska/`](kryska/README.md), *The memory*).

**A file without its end** — the cell pulled out — keeps the room it took at its start: what is
written is saved to the card every 3 s, so 3 s at most are lost, and the Belka cuts such a file to
its last block of its own when it next starts, the head's blocks written after it. Until then the
room after its blocks may hold an earlier file's blocks, whole, with their CRCs right: a block is
the file's own only by its session, and Strelka's reading — `tools/strelka_record.py` and the
application's `record.dart` — puts the others aside before MUF's reader sees them. The application
never gives one number twice ([`APP.md`](APP.md), *What it must do*), so another file's block is
never taken for this one's.

## The head

The file's first block and its continuation, MUF's (`MUF.md`, 5); the bytes MUF leaves to the
profile are Strelka's as `MUF.md` suggests them (A.1):

| bytes | the field | Strelka's |
|---|---|---|
| 0–3 | the mark | `MUFS` |
| 4 | the format u8 | 1 |
| 5 | the kind u8 | 0x01 |
| 6–7 | the session u16 | Povodok's number, the same on every Belka of one examination |
| 8 | the unit's number u8 | the Belka's, 1–63, its slot in the set |
| 9–16 | the chip's ID u64 | the unit itself, for its calibration and its repairs |
| 17–19 | the firmware u8 × 3 | major, minor, patch |
| 20 | the streams u8 | 4, or 5 with the high-g channel |
| 21 | the groups u8 | 15, or 17 with the high-g channel |
| 22 | the head's blocks u8 | 2: the head and one continuation |
| 23 | the time's source u8 | 2, a radio's sync: the set's SYNC |
| 24–31 | the session's start u64, µs since 1970, UTC | step 0's time: the phone's time moved from the period it was given at to PERIOD0, 20 ms a period; 0 unknown |
| 32 | the time zone i8, quarter hours from UTC | the phone's: the examination's local time; a zone off the whole hour kept whole, as 3GPP TS 23.040 keeps it in its time stamps (9.2.3.11) |
| 33–48 | the unit's name, 16 B | the sensor's, ASCII, zeros after: `LSM6DSV320X` |
| 49–63 | free | zeros |
| 64–207 | the streams, 8 B each | below; zeros after the last |
| 208–495 | the first 8 groups, 36 B each | below |
| 496–507 | free | zeros |

**The continuation**, kind 0x02 (`MUF.md`, 5): the mark, the format, the kind, the session, then
the groups from the ninth on at 12, 36 B each.

**The streams**, in this order, each line its kind u8, its rate u32 in mHz, its steps a block u8, a
step's bytes u8 and its flags u8, 0:

| kind | the stream | the rate | steps a block | a step's bytes | its groups |
|---|---|---|---|---|---|
| 0x10 | the data | the rate into memory, ×1 000 | 40 | 12 | `ACC`, `GYRO` |
| 0x11 | the high-g channel, where the session keeps it | as the data's | 80 | 6 | `ACC_HG` |
| 0x05 | the information | as the data's | 120 | 4 | `OFFSET`, `SIGNAL`, `RADIO` |
| 0x12 | the temperature and the cell | 1 000, a step a second | 120 | 4 | `TEMP`, `CELL` |
| 0x06 | the constants | 0 | 1 | 36, or 48 with the high-g channel | below |

**The groups**, in this order, each as `MUF.md` has it (6): the stream, the first value's place in
the step and the count, the type's letter, the scale — a value is the raw times
mantissa × 10^exp10 in the unit, the add 0 — the name, the unit and the range as set:

| the name | the stream | the first, the count | the type | the unit | the step | the range |
|---|---|---|---|---|---|---|
| `ACC` | 0x10 | 0, 3 | `h` | g | the sensor's sheet's own at the range: 488 × 10⁻⁶ at ±16 g on the LSM6DSV320X | ±g as set |
| `GYRO` | 0x10 | 3, 3 | `h` | dps | the same: 7 × 10⁻² at ±2 000 °/s | ±°/s as set |
| `ACC_HG` | 0x11 | 0, 3 | `h` | g | 10 417 × 10⁻⁶ at ±320 g; its ref 1, `ACC` | ±g as set: 320, though 32 768 steps make 341 |
| `OFFSET` | 0x05 | 0, 1 | `h` | ns | 1 | — |
| `SIGNAL` | 0x05 | 1, 1 | `b` | dBm | 1 | — |
| `RADIO` | 0x05 | 2, 1 | `B` | — | 1, a byte of fields | — |
| `TEMP` | 0x12 | 0, 1 | `h` | degC | 1 × 10⁻² | — |
| `CELL` | 0x12 | 1, 1 | `H` | mV | 1 | — |
| `PERIOD0` | 0x06 | 0, 1 | `I` | s | 2 × 10⁻², a period | — |
| `N` | 0x06 | 1, 1 | `B` | — | 1 | — |
| `CLOCK` | 0x06 | 2, 1 | `B` | — | 1, a code | — |
| `CAL_TIME` | 0x06 | 3, 1 | `I` | s | 1 | — |
| `CAL_TEMP` | 0x06 | 4, 1 | `h` | degC | 1 × 10⁻² | — |
| `ACC_CAL` | 0x06 | 5, 6 | `h` | g | the sheet's step at the range it was made at | that range |
| `GYRO_Z0` | 0x06 | 11, 3 | `h` | dps | the same | that range |
| `GYRO_K` | 0x06 | 14, 3 | `H` | — | 1 × 10⁻⁴, 10 000 for 1 | — |
| `HG_CAL` | 0x06 | 17, 6 | `h` | g | the high-g channel's step at the range it was made at | that range |

`ACC` is named `ACC_HG` where the session's range is the LSM6DSV320X's high-g channel alone, in the
data stream; `ACC_HG` and `HG_CAL` are there only with the hoof's both channels. A step the sheet
gives finer than 16 bits hold is rounded, a half up, to the most digits that fit: the ICM's
488 281.25 nano-g at ±16 g is kept as 4 883 × 10⁻⁷, 0.004 % off. A reader finds a group by its name
and its unit and turns a value into the unit by the group's scale alone; one it knows not, it
skips. A channel a later Belka adds is a group more, the format the same — EDF, the format of
clinical recordings, describes each of its signals so, its label, its physical dimension and its
range in the file's own header ([EDF](https://www.edfplus.info/specs/edf.html)). The units of the
session, their kinds and each Belka's place are in the set's table.

## The steps

**The data**, 12 B a step: the accelerometer's x, y, z, then the gyro's x, y, z, i16 — the
samples, or the means of N. A block of 40 steps covers 0.8 s at 50 Hz, 0.4 s at 100 Hz. The x, y, z
are the sensor's own, the same on every build: both sensors' axes coincide on the board's land, +Z
out of the sensor's top, +1 g on the axis pointing up, a turn positive by the right-hand rule
([`BOARD.md`](BOARD.md), *U7*).

**The high-g channel**, 6 B a step: its x, y, z, i16, step for step beside the data's.

**The information**, 4 B a step: the step's data-ready offset i16, ns, where it fell less its
place on the grid — the clock's check; the SYNC's signal i8, dBm, −128 none heard; a byte, its
high nibble the Povodok whose SYNC was taken, 0–3, F none, its low nibble the SYNCs heard in the
period, 0–4. The offset is each step's own; the signal and the SYNCs are its period's, the same
for the steps of one period above 50 Hz. The offset reaches ±32 µs, the clock's check under the
SYNC; one beyond it is held at ±32 767.

**The temperature and the cell**, 4 B a step, a step a second from step 0: the sensor's
temperature i16, 0.01 °C — the gyro's bias followed as the unit warms on the animal — and the
cell u16, mV.

**A step lost** keeps its place: its data and its high-g values all −32 768, MUF's missing value
(`MUF.md`, 6), and its offset −32 768. A reading is never −32 768: one at the sensor's least is
kept as −32 767.

Step k of every stream at the data's rate falls on the set's grid at PERIOD0's first step and k
after it: the same instant on every Belka.

## The constants

One step of 36 B, 48 with the high-g channel, written once after the table (`MUF.md`, A.4):

| bytes | the group | what for |
|---|---|---|
| 0–3 | `PERIOD0` u32 | the period of step 0, the set's common time: where the record lies on the grid |
| 4 | `N` u8 | the samples a step, 1 raw |
| 5 | `CLOCK` u8 | 0 steered by the SYNC, the way kept in the code; 1 the sensor on its own clock, its samples drawn onto the grid, every sensor now ([`FIRMWARE.md`](FIRMWARE.md), *The sensor and its clock*) |
| 6–9 | `CAL_TIME` u32, s since 1970 | the calibration's time, how old it is; FFFFFFFFh unknown |
| 10–11 | `CAL_TEMP` i16, 0.01 °C | the temperature it was made at |
| 12–23 | `ACC_CAL` i16 × 6 | the accelerometer's raw readings with x up and down, y up and down, z up and down |
| 24–29 | `GYRO_Z0` i16 × 3 | the gyro's zero at rest, x, y, z |
| 30–35 | `GYRO_K` u16 × 3 | the gyro's scale, x, y, z, 10 000 for 1 |
| 36–47 | `HG_CAL` i16 × 6 | the high-g channel's raw readings, as `ACC_CAL` |

Without a calibration the readings are −32 768 and the scale 65 535, MUF's missing values.

**The calibration** is made on the table before every examination, after the warm-up, the units
turned onto each face of their boxes and left still a moment on each: the accelerometer's readings
with each axis up and down give its zero, their middle, and its scale, half their span; the gyro's
readings at rest give its zero, and its turns between the positions, against the angle the
accelerometer saw, give its scale. The Belka computes it itself, face by face as the application
asks (64/22), and keeps the raw readings: the hoof's high-g channel is calibrated from the same six
faces at once, beside the low-g. A session in ranges other than the calibration's takes them by the
nominal steps: the readings times the calibration's range over the session's.

## The set's table

Right after the head's blocks, as many blocks as it needs, as `MUF.md` suggests it (A.3): MUF's
12 B, kind 0x04; the table's whole length u16, B, at 12–13; 494 B of the text at 14–507, the last
block padded with zeros. What the user filled in the application, as CSV — plain text, opened by
any spreadsheet and read by eye — the same in every Belka's file, so that any one record says where
every unit of the set sat.

**The text**: UTF-8, its fields parted by a semicolon, so that a spreadsheet set to a decimal comma
opens it as it is; a field holding a semicolon, a quote or a new line goes in quotes, as RFC 4180
has it. First the animal, a line a field, its name and its value; then the Belkas, a line each
under a line naming the columns: its number, its chip, its place's code and name, and its kind —
`B` a Belka, `K` Kryska, `Z` Zvjozdočka, `B` where the column is none; the Belkas listed are the
session's units. The session's settings are the head's, not here; the fields themselves are the
application's to offer. The fields' names, the kind, the places' codes and their names are English
in every language, as research has them; what the user wrote stays as written:

```
kind;horse
use;sport, show jumping
name;Bára
weight;520 kg
height;165 cm
history;"Od jara kulhá vpravo vpředu, víc na tvrdém.
Klusána na rovině a na kruhu."
belka;chip;code;place;kind
1;0123456789ABCDEF;HD;head;B
2;0123456789ABCDF0;WI;withers;B
3;0123456789ABCDF1;PE;pelvis;K
```

## The end

The last numbered block, written when the session ends, as `MUF.md` suggests it (A.3); a pause of
ten seconds without a SYNC writes none, the record going on in the same session and the gap seen in
the steps' numbers:

| bytes | the field | Strelka's |
|---|---|---|
| 0–11 | MUF's 12 B | kind 0x03 |
| 12 | why u8 | 1 the SYNC's state said stop, 2 switched off by magnet A, 3 the cell low, 4 the card full, 5 a fault; 16 switched off by the application ([`COMMANDS.md`](COMMANDS.md)), 17 the set silent: paused, and every Povodok gone for three times the switching-off's setting ([`FIRMWARE.md`](FIRMWARE.md), *The power*) |
| 13–15 | free | zeros |
| 16–19 | the data's steps u32 | the record's span, a check that the file is whole |
| 20–23 | the blocks u32 | the numbered blocks given out, this one among them |
| 24–27 | the blocks dropped u32 | lost when the card paused longer than its buffer bears; 0 as a rule |
| 28–507 | free | zeros |
