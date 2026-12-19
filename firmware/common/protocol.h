/* NIC-Strelka — what goes over the air and onto the card, to the byte.
 *
 * Every structure here is a page's: the inside link's packets PRINCIPLE.md's (The inside link),
 * the record's blocks RECORD.md's, the SMP header and the fragment over ESB COMMANDS.md's, the
 * live view's message PHONE.md's. Packed, little-endian but for SMP's header, which is
 * big-endian as Zephyr writes it; every size is asserted, so that a page cannot drift from the
 * code. Plain C11, nothing of Zephyr's: the host compiles it for the tests as the units do.
 */
#ifndef STRELKA_PROTOCOL_H
#define STRELKA_PROTOCOL_H

#include <stdint.h>

#define STRELKA_FW_MAJOR 0            /* the design's version the code follows; the build's hash */
#define STRELKA_FW_MINOR 8            /* tells the rest (RECORD.md, The head) */
#define STRELKA_FW_PATCH 9            /* beta 0.89: 0.8.9 */

#define PACKED __attribute__((packed))

/* ---- the set ------------------------------------------------------------------------------- */
#define STRELKA_PERIOD_US      20000u  /* one period: the SYNCs, the slots, the MISS, the PASSes */
#define STRELKA_PERIODS_A_S    50u
#define STRELKA_BELKAS_MAX     63u     /* the Belkas numbered 1–63, slot k the Belka's k */
#define STRELKA_POVODOKS_MAX   4u      /* the Povodoks numbered 0–3, a SYNC slot each */
#define STRELKA_CHANNELS       40u     /* 2402–2480 MHz by 2 MHz, numbered 0–39 */
#define STRELKA_SET_CHANNELS   39u     /* the set works on 0–38; 39, 2480 MHz, is the search's */
#define STRELKA_SEARCH_CHANNEL 39u
#define STRELKA_CHANNEL_MHZ(c) (2402u + 2u * (c))
#define STRELKA_SEARCH_ADDRESS 0x52E6B438u   /* the same in every firmware, for a new Belka */
#define STRELKA_PHY_BIT_S      2000000u      /* 2 Mbit/s on air: 4 µs a byte */
#define STRELKA_US_A_BYTE      4u

/* ---- the inside link's packet ------------------------------------------------------------ */
/* On the air: preamble 2 | address 4 | who 1 | length 1 | S0 1 | period 4 | state 2 | body |
 * CRC 3. The radio sends its fields in the order S0, LENGTH, S1 (the nRF54LM20A datasheet v1.0,
 * 8.17.1), so who rides in the radio's S0, the length in its LENGTH, Strelka's S0 in its S1 of
 * 8 bits; the address is the radio's base of 3 B and its prefix (8.17.2). In RAM the packet
 * begins at who: this structure is the radio's packet pointer's, 258 B at most, the radio's
 * limit on S0, LENGTH, S1 and the payload together (8.17.1). */
#define STRELKA_AIR_PREAMBLE_BYTES 2u   /* PCNF0.PLEN at 16 bits */
#define STRELKA_AIR_ADDRESS_BYTES  4u
#define STRELKA_AIR_CRC_BYTES      3u
#define STRELKA_HEAD_BYTES         15u  /* every byte before the body, the preamble on */
#define STRELKA_RAM_HEAD_BYTES     9u   /* who, length, S0, period, state */
#define STRELKA_BODY_MAX           249u /* the length field counts the period, the state and the
					 * body: 255 B at most */
#define STRELKA_AIR_BYTES(body)    (STRELKA_HEAD_BYTES + (body) + STRELKA_AIR_CRC_BYTES)
#define STRELKA_AIR_US(body)       (STRELKA_AIR_BYTES(body) * STRELKA_US_A_BYTE)

struct PACKED strelka_packet {
	uint8_t who;           /* bits 7–6 the sender, bits 5–0 its number; a Povodok's, below */
	uint8_t length;        /* 6 + the body's bytes */
	uint8_t s0;            /* the high nibble what it carries, the low the state's item */
	uint32_t period;       /* the set's common time, the same 4 B the record carries */
	uint16_t state;        /* from a Povodok the set's, from a Belka its own */
	uint8_t body[STRELKA_BODY_MAX];
};
_Static_assert(sizeof(struct strelka_packet) == 258, "the radio's packet in RAM, 258 B at most");

#define WHO_POVODOK      0x00u      /* bits 7–6: 0 a Povodok, 1 a Povodok repeating, in its SYNC
				     * alone, 2 a Belka, 3 free */
#define WHO_REPEAT       0x40u
#define WHO_BELKA        0x80u
#define WHO_KIND(who)    ((who) & 0xC0u)
#define WHO_NUMBER(who)  ((who) & 0x3Fu)
/* a Povodok's who: its number in bits 1–0; in the first's SYNC, bits 5–2 the flight to the Povodok
 * numbered period % 4, in whole ticks of 62.5 ns, 0 not yet measured (PRINCIPLE.md, The clock
 * loop) — zeros in every other packet of a Povodok's. A Povodok not the first sends its SYNC as
 * one repeating, bits 7–6 1: bits 3–2 the first its time comes from, a lower number than its
 * own, bits 5–4 zero — so that whoever hears two takes the lower first's */
#define WHO_POVODOK_NUMBER(who)  ((who) & 0x03u)
#define WHO_FLIGHT(who)          (((who) >> 2) & 0x0Fu)
#define WHO_SYNC(n, flight)      ((uint8_t)(WHO_POVODOK | (((flight) & 0x0Fu) << 2) | ((n) & 0x03u)))
#define WHO_ROOT(who)            (((who) >> 2) & 0x03u)
#define WHO_SYNC_REPEAT(n, root) ((uint8_t)(WHO_REPEAT | (((root) & 0x03u) << 2) | ((n) & 0x03u)))
#define FLIGHT_TICKS_MAX         15u
#define WHO(kind, n)     ((uint8_t)((kind) | ((n) & 0x3Fu)))

/* S0's high nibble: the live view's code, or the packet's kind */
#define STRELKA_LABEL_MAX   9999u   /* the set's own number, the user's: 1–9999, 0 none */
#define STRELKA_N_MAX       10u     /* the samples summed into a step, at the most (64/1) */
#define STRELKA_RAW_FROM_HZ 4000u   /* from this rate on every sample is a step, N 1 */

#define S0_LIVE_OFF      0x0u
#define S0_QUAT_50       0x1u
#define S0_QUAT_100      0x2u
#define S0_RAW_50_HG     0x3u        /* raw, the accelerometer's three the high-g channel's: a
					 * period the low-g clipped in, both channels kept */
#define S0_RAW_50        0x4u
#define S0_RAW_100       0x5u
#define S0_RAW_100_HG    0x6u
#define S0_CHECK         0xAu        /* the first's train, the set asleep: "say your state" */
#define S0_START         0xBu        /* the first's train: "wake up", the set's channel in the
				      * state (PRINCIPLE.md, The set asleep and awake) */
#define S0_PASS          0xCu
#define S0_HERE          0xDu
#define S0_MISS          0xEu
#define S0_CALL          0xFu
#define S0_HIGH(s0)      ((uint8_t)((s0) >> 4))
#define S0_LOW(s0)       ((uint8_t)((s0) & 0x0Fu))
#define S0(high, low)    ((uint8_t)(((high) << 4) | ((low) & 0x0Fu)))

/* the bodies */
#define SYNC_BODY_BYTES  4u          /* the signature: AES-CCM's tag with the set's key */
#define MISS_BODY_BYTES  8u          /* a bit for each Belka missed, bit k the Belka k */
#define TRAIN_BODY_BYTES 8u          /* a START's or a CHECK's: the signature, then the µs from
				      * the packet's END to its period's start, u32 */
#define HERE_BODY_BYTES  8u          /* the new Belka's chip ID, little-endian */
#define PASS_EACH_BYTES  4u          /* before each missed Belka's steps: number, S0, state */
#define STEP_BYTES       12u         /* six i16: the accelerometer's x, y, z, the gyro's */
#define QUAT_BYTES       4u          /* a turn, the smallest three: 2 bits and three of 10 */
#define LIVE_STEPS_MAX   2u          /* the steps of the last whole period, 1 or 2 */
#define LIVE_BODY_MAX    (LIVE_STEPS_MAX * STEP_BYTES)
_Static_assert(STRELKA_AIR_BYTES(LIVE_BODY_MAX) == 42, "a LIVE of raw steps at 100 Hz is 42 B");
_Static_assert(STRELKA_AIR_BYTES(SYNC_BODY_BYTES) == 22, "a SYNC is 22 B");
_Static_assert(STRELKA_AIR_BYTES(TRAIN_BODY_BYTES) == 26, "a START or a CHECK is 26 B");

struct PACKED strelka_step {
	int16_t a[3];
	int16_t g[3];
};
_Static_assert(sizeof(struct strelka_step) == STEP_BYTES, "a step is 12 B");

struct PACKED strelka_pass_entry {
	uint8_t belka;
	uint8_t s0;            /* the Belka's LIVE's S0: its steps and its state's item */
	uint16_t state;
	/* then its steps, as S0 says: 0, 1 or 2 quaternions or raw steps */
};
_Static_assert(sizeof(struct strelka_pass_entry) == PASS_EACH_BYTES, "a PASS's entry is 4 B");

/* ---- the set's state, in a SYNC ------------------------------------------------------------ */
#define SET_RECORD          (1u << 15)
#define SET_ESB             (1u << 14)   /* a frame waits for a Belka: the SYNCs to pause for ESB,
					  * the channel the sender's on ESB while the move is 0 */
#define SET_DOWNLOADS       (1u << 13)   /* the sender joined to the phone, taking Belkas on ESB */
#define SET_MARGIN(s)       (((s) >> 8) & 0x1Fu)    /* the move 0–2: 0–31 by 2 dB */
#define SET_NOISE_DBM(s)    (-100 + 2 * (int)SET_MARGIN(s))  /* the move 3: −100 to −38 dBm */
#define SET_MOVE(s)         (((s) >> 6) & 0x3u)     /* 0 none, 2 in two periods, 1 the next,
						     * 3 the measurement */
#define SET_CHANNEL(s)      ((s) & 0x3Fu)           /* the spare channel, or the one measured */
#define SET_MOVE_NONE       0u
#define SET_MOVE_NEXT       1u
#define SET_MOVE_TWO        2u
#define SET_MEASUREMENT     3u
#define SET_STATE(record, margin, move, channel) \
	((uint16_t)(((record) ? SET_RECORD : 0u) | (((margin) & 0x1Fu) << 8) | \
		    (((move) & 0x3u) << 6) | ((channel) & 0x3Fu)))

/* ---- a Belka's state, in its LIVE: one item a period ---------------------------------------- */
enum belka_item {
	ITEM_NONE = 0,         /* zeros */
	ITEM_CELL_TEMP = 1,    /* the cell u8 %; the temperature i8 °C */
	ITEM_CELL_MV = 2,      /* the cell u16 mV */
	ITEM_CARD = 3,         /* the card's free room u8 %; the blocks dropped u8 */
	ITEM_SYNCS = 4,        /* the SYNCs' mean signal i8 dBm; the SYNCs missed in the last second */
	ITEM_OFFSET = 5,       /* the clock's offset i16 ns */
	ITEM_STATE = 6,        /* the state u8; the fault u8 */
	ITEM_OUT = 7,          /* the steps out of range since the start: the accelerometer's,
				* the gyro's, u8 each */
	ITEM_CHANNEL = 8,      /* the channel measured, bits 5–0, and the Povodok the Belka takes on
				* ESB, bits 7–6; its noise i8 dBm */
	ITEM_FIRST = 1,
	ITEM_LAST = 8,
};
#define ITEM_BYTES(hi, lo)  ((uint16_t)(((uint16_t)(uint8_t)(hi) << 8) | (uint8_t)(lo)))
#define ITEM_HIGH(v)        ((uint8_t)((v) >> 8))
#define ITEM_LOW(v)         ((uint8_t)(v))
#define ITEM_MEASURED(v)    ((uint8_t)(ITEM_HIGH(v) & 0x3Fu))   /* item 8's channel */
#define ITEM_ESB_POVODOK(v) ((uint8_t)(ITEM_HIGH(v) >> 6))      /* item 8's Povodok on ESB */

enum belka_state {
	BELKA_RECORDING = 0,
	BELKA_RECORDING_ALONE = 1,     /* without a SYNC, on its own clock */
	BELKA_RECORDING_SEARCHING = 2, /* looking for the set's channel */
	BELKA_PAUSED = 3,              /* ten seconds without a SYNC, listening */
	BELKA_WAITING = 4,             /* in the set */
	BELKA_CALIBRATING = 5,
	BELKA_GIVING = 6,              /* its record */
	BELKA_TAKING_FIRMWARE = 7,
	BELKA_ERASING = 8,
};

enum belka_fault {
	FAULT_NONE = 0,
	FAULT_NO_CARD = 1,
	FAULT_CARD_FULL = 2,
	FAULT_WRITE_FAILED = 3,
	FAULT_FS_UNREADABLE = 4,
	FAULT_DROPPED = 5,
	FAULT_SENSOR_SILENT = 6,
	FAULT_CLOCK_FALLBACK = 7,
	FAULT_CELL_LOW = 8,
	FAULT_CHARGER = 9,
	FAULT_PMIC_SILENT = 10,         /* the PMIC, its charger and its gauge, silent on the TWI */
	FAULT_NO_CALIBRATION = 11,
	FAULT_SETTINGS_REFUSED = 12,    /* the last 64/1 refused: it does not record until a good one */
};

/* ---- the search for new Belkas ------------------------------------------------------------- */
#define SEARCH_NUMBERS      65536u   /* the low 16 bits of SplitMix64's draw from the ID, attempt */
#define SEARCH_WINDOW_US    140u     /* a HERE of 26 B and the gap, calc/radio.py (radio-search) */
#define SEARCH_WINDOWS      138u     /* in a period after the CALL, calc/radio.py (radio-search) */
#define SEARCH_PERIODS      475u     /* a round: 65 536 numbers over 138 windows */
_Static_assert(SEARCH_WINDOWS * SEARCH_PERIODS >= SEARCH_NUMBERS, "every number has a window");
_Static_assert(STRELKA_AIR_BYTES(HERE_BODY_BYTES) == 26, "a HERE is 26 B");

/* ---- the record on the card: MUF, Strelka's profile MUFS (RECORD.md) ----------------------- */
#define REC_BLOCK_BYTES     512u
#define REC_PART_BYTES      (0x80000000u - REC_BLOCK_BYTES)  /* a file's whole part, under
						       * 2 GiB: one so long has a next */
#define REC_BODY_BYTES      508u     /* before the CRC-32 */
#define REC_CRC_AT          508u
#define REC_PAYLOAD_AT      28u      /* where a block's steps begin */
#define REC_STEPS           40u      /* steps in a data block, 12 B each */
#define REC_HG_STEPS        80u      /* steps in a high-g block, 6 B each */
#define REC_INFO_STEPS      120u     /* steps in an information block, 4 B each */
#define REC_SLOW_STEPS      120u     /* the temperature and the cell, a step a second, 4 B */
#define REC_TABLE_TEXT      494u     /* the set's table's text in one block, from byte 14 */
#define REC_HEADS           2u       /* the head and its continuation */
#define REC_GROUPS_MAX      17u
#define REC_CONST_BYTES     48u      /* the constants' step, the high-g channel's calibration
				      * the last 12 */
#define REC_STEP_MISSING    INT16_MIN /* a value lost; a reading is never it, clipped to −32 767 */
#define REC_VALUE_LEAST     (INT16_MIN + 1)
#define REC_NO_SIGNAL       INT8_MIN  /* the SYNC's signal when none was heard */
#define REC_NO_POVODOK      0xFu
#define REC_NO_CAL_TIME     UINT32_MAX
#define REC_TIME_RADIO      2u       /* the head's time source: a radio's sync (MUF.md, A.1) */

enum unit_kind {            /* 64/0's `kind`, the head's kinds */
	KIND_BELKA = 0,
	KIND_KRYSKA = 1,
	KIND_ZVJOZDOCKA = 2,        /* the industrial build, the ICM on the Belka's board */
};

enum rec_kind {             /* a block's kind, MUF's (MUF.md, 3, A) and the streams' */
	REC_HEAD = 0x01,
	REC_HEAD_MORE = 0x02,
	REC_END = 0x03,
	REC_TABLE = 0x04,
	REC_INFO = 0x05,            /* the clock and the radio, every step */
	REC_CONST = 0x06,           /* the constants: the calibration and the like */
	REC_INDEX = 0x07,
	REC_DATA = 0x10,            /* the accelerometer and the gyro */
	REC_HG = 0x11,              /* the hoof's high-g channel beside the low-g */
	REC_SLOW = 0x12,            /* the temperature and the cell */
};

/* the head's bytes and the end's (MUF.md, 5, A.3) */
#define REC_HEAD_SESSION_AT 6u
#define REC_HEAD_BELKA_AT   8u
#define REC_HEAD_BLOCKS_AT  22u
#define REC_HEAD_START_AT   24u
#define REC_NUMBER_AT       4u       /* every block's but a head's: its number */
#define REC_FIRST_STEP_AT   8u
#define REC_END_WHY_AT      12u
#define REC_END_STEPS_AT    16u
#define REC_END_BLOCKS_AT   20u
#define REC_END_DROPPED_AT  24u

enum rec_why {              /* the end's why: 1–5 MUF's (MUF.md, A.3), from 16 Strelka's own */
	END_UNFINISHED = 0,         /* none: a file cut off */
	END_SYNC_STOP = 1,          /* a command: the SYNC's state said stop */
	END_MAGNET_A = 2,           /* the button: switched off by magnet A */
	END_CELL_LOW = 3,
	END_CARD_FULL = 4,
	END_FAULT = 5,
	END_APPLICATION = 16,       /* switched off by the application (COMMANDS.md, off) */
	END_SILENT = 17,            /* the set silent: paused, and no SYNC for three times the
				     * setting's minutes — every Povodok switched off */
};

enum rec_clock {            /* the constants' CLOCK */
	CLOCK_STEERED = 0,          /* the sensor steered onto the grid */
	CLOCK_RESAMPLED = 1,        /* the sensor on its own clock, its samples drawn onto it */
};

struct PACKED rec_info_entry {   /* a step of the information stream */
	int16_t offset_ns;      /* the step's data-ready against the grid */
	int8_t signal_dbm;      /* the SYNC's; REC_NO_SIGNAL none heard */
	uint8_t who;            /* the high nibble the Povodok taken, F none; the low the SYNCs
				 * heard in the period, 0–4 */
};
_Static_assert(sizeof(struct rec_info_entry) == 4, "an information step is 4 B");
_Static_assert(REC_PAYLOAD_AT + REC_STEPS * 12 <= REC_BODY_BYTES, "the data's steps fit");
_Static_assert(REC_PAYLOAD_AT + REC_HG_STEPS * 6 <= REC_BODY_BYTES, "the high-g's steps fit");
_Static_assert(REC_PAYLOAD_AT + REC_INFO_STEPS * 4 <= REC_BODY_BYTES, "the information fits");

/* ---- SMP, Zephyr's MCUmgr protocol (COMMANDS.md) ------------------------------------------- */
struct PACKED strelka_smp_hdr {   /* big-endian, as Zephyr writes it; Zephyr's own smp_hdr is its */
	uint8_t op_ver;         /* bits 2–0 the op, bits 4–3 the version, 1 */
	uint8_t flags;          /* zero */
	uint8_t len[2];         /* the CBOR body's length */
	uint8_t group[2];
	uint8_t seq;
	uint8_t id;
};
_Static_assert(sizeof(struct strelka_smp_hdr) == 8, "the SMP header is 8 B");
#define SMP_FRAME_MAX    2048u       /* Zephyr's default for a network transport */
#define SMP_VERSION      1u
#define SMP_OP_READ      0u
#define SMP_OP_READ_RSP  1u
#define SMP_OP_WRITE     2u
#define SMP_OP_WRITE_RSP 3u
#define SMP_OP_VER(op)   ((uint8_t)(((op) & 0x7u) | (SMP_VERSION << 3)))
#define SMP_GROUP_OS     0u
#define SMP_GROUP_IMG    1u
#define SMP_GROUP_FS     8u
#define SMP_GROUP_STRELKA 64u
#define SMP_PORT         1337u       /* Povodok's, the one port: its own frames and, in 64/27,
				      * a unit's */
#define SMP_UNIT_WRAP_BYTES 24u      /* 64/27 around a unit's frame: its own header, 8 B, and the
				      * map {n, f}, 10 B at most as CBOR writes it shortest */
#define SMP_UNIT_FRAME_MAX (SMP_FRAME_MAX + SMP_UNIT_WRAP_BYTES)  /* 64/27's frame, either way */

enum smp_strelka_id {       /* Strelka's group, 64 */
	CMD_INFO = 0,
	CMD_SESSION = 1,
	CMD_SESSIONS = 2,
	CMD_CAL = 3,
	CMD_BLINK = 4,
	CMD_CARD = 5,
	CMD_OFF = 6,
	CMD_FORGET = 7,
	CMD_KEY = 8,
	CMD_JOIN = 9,
	CMD_RECORD = 10,
	CMD_LIVE = 11,
	CMD_SEARCH = 12,
	CMD_TAKE = 13,
	CMD_SET = 14,
	CMD_DROP = 15,
	CMD_AUTH = 16,
	CMD_PASSWORD = 17,
	CMD_TABLE = 18,
	CMD_GIVE = 19,              /* the set given to a Povodok, by its cable or Wi-Fi */
	CMD_WORK = 20,              /* a Povodok out of its service mode until switched off and on */
	CMD_FETCH = 21,             /* a session downloaded from the Belkas, Povodok going round them */
	CMD_CALIBRATE = 22,         /* a Belka's calibration, face by face (common/cal.h) */
	CMD_DIAG = 23,              /* what Povodok knows of the band and the Belkas, for the diagnostics */
	CMD_MOVE = 24,              /* the set moved to a channel at the application's word */
	CMD_SETTINGS = 25,          /* a unit's settings, its table read and written (unit_table.h) */
	CMD_BOOT = 26,              /* a unit's boot log, its starts newest first (bootlog.h) */
	CMD_UNIT = 27,              /* a unit's frame through Povodok: her number and her frame */
};

enum smp_err {              /* Zephyr's mgmt_defines.h */
	SMP_ERR_OK = 0,
	SMP_ERR_UNKNOWN = 1,
	SMP_ERR_NOMEM = 2,
	SMP_ERR_INVAL = 3,
	SMP_ERR_TIMEOUT = 4,
	SMP_ERR_NOENT = 5,
	SMP_ERR_BAD_STATE = 6,
	SMP_ERR_TOO_LARGE = 7,
	SMP_ERR_NOTSUP = 8,
	SMP_ERR_CORRUPT = 9,
	SMP_ERR_BUSY = 10,
	SMP_ERR_ACCESS = 11,
	SMP_ERR_TOO_OLD = 12,
	SMP_ERR_TOO_NEW = 13,
};

enum smp_strelka_err {      /* group 64's own, in an answer's err: {group: 64, rc} */
	STRELKA_ERR_UNREACHABLE = 1, /* the bridged target out of reach */
};

/* ---- the frame over ESB, between Povodok and a Belka (COMMANDS.md) ------------------------ */
#define ESB_PAYLOAD_MAX  252u
#define FRAG_HEAD_BYTES  5u
#define FRAG_MIC_BYTES   4u
#define FRAG_DATA_MAX    (ESB_PAYLOAD_MAX - FRAG_HEAD_BYTES - FRAG_MIC_BYTES)   /* 243 */
#define FRAG_INDEX_MAX   63u
#define FRAG_WHOLE       0u          /* byte 0, bits 7–6 */
#define FRAG_FIRST       1u
#define FRAG_MIDDLE      2u
#define FRAG_LAST        3u
#define FRAG_KIND(b)     ((uint8_t)((b) >> 6))
#define FRAG_INDEX(b)    ((uint8_t)((b) & 0x3Fu))
#define FRAG_BYTE0(kind, index) ((uint8_t)(((kind) << 6) | ((index) & 0x3Fu)))
#define NONCE_BYTES      13u         /* the set's address 4, the sender's who 1, the count 4,
				      * the index 1, the receiver's who 1, two zeros */
_Static_assert(FRAG_DATA_MAX == 243, "a fragment carries 243 B of a frame");
_Static_assert((SMP_FRAME_MAX + FRAG_DATA_MAX - 1) / FRAG_DATA_MAX <= FRAG_INDEX_MAX + 1,
	       "a frame of 2 048 B goes in 9 fragments, within the index's 64");

struct PACKED frag_head {
	uint8_t frag_index;     /* FRAG_BYTE0 */
	uint32_t count;         /* against a replay: one count a direction and a Belka */
};
_Static_assert(sizeof(struct frag_head) == FRAG_HEAD_BYTES, "a fragment's head is 5 B");

/* ---- the live view's message to the phone, over UDP (PHONE.md) ----------------------------- */
#define LIVE_MSG_KIND    1u
#define LIVE_MSG_VERSION 1u
#define UDP_MAX_BYTES    1400u

struct PACKED live_msg_head {
	uint8_t kind;           /* LIVE_MSG_KIND */
	uint8_t version;
	uint16_t session;
	uint32_t period;
	uint16_t state;         /* the set's, from the first Povodok's SYNC */
	uint8_t s0;             /* the SYNC's */
	uint8_t povodoks;       /* a bit for each Povodok heard; bit 0 the first itself */
	uint16_t povodok_state[4];
	uint8_t belkas;         /* the entries that follow */
};
_Static_assert(sizeof(struct live_msg_head) == 21, "the live message's head is 21 B");

struct PACKED live_msg_entry {
	uint8_t belka;
	uint8_t s0;             /* its LIVE's */
	uint8_t by;             /* 0 the first heard it; 1–3 the Povodok that passed it, or that
				 * heard and sent it, gathered by the network */
	uint16_t state;
	/* then its steps, as S0 says */
};
_Static_assert(sizeof(struct live_msg_entry) == 5, "a live entry is 5 B before its steps");

#endif
