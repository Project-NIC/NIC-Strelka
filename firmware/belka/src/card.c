#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/devicetree.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/fs/fs.h>
#include <zephyr/storage/disk_access.h>
#include <zephyr/sys/byteorder.h>
#include <zephyr/sys/util.h>
#include <zephyr/logging/log.h>
#include <ff.h>
#include "card.h"
#include "store.h"
#include "record.h"

LOG_MODULE_REGISTER(card, LOG_LEVEL_INF);

#define DISK        "SD"
#define MOUNT       "/SD:"
#define RING_BLOCKS 256                    /* 128 KB: a quarter of the RAM (calc/params.py) */
#define BUF_NODE    DT_NODELABEL(card_buffer)
#define WRITER_PRIO 10                     /* below the sensor's and the radio's threads */
#define DAY_S       86400u                 /* the room asked: a day of the record at its rate */
#define ROOM_TRIES  3                      /* that room, then a quarter of it, twice: on FAT32
					    * each try that fails reads the whole FAT */
#define FILE_CAP    ((uint64_t)REC_PART_BYTES)  /* a file under 2 GiB, Zephyr's off_t being 32
						 * bits: the record goes on in the next part
						 * (FIRMWARE.md, The record) */

#define CARD_START_MS 3                    /* U6's start, 1.15 ms at the most, and the card's 1 ms
					    * after it (BOARD.md, J3) */
#define CARD_OFF_MS   10                   /* the card kept off, its capacitance unknown */
/* the card's supply, U6's EN, and SPIM20's CS, the card's own (FIRMWARE.md, The pins) */
static const struct gpio_dt_spec card_en = GPIO_DT_SPEC_GET(DT_PATH(zephyr_user), card_en_gpios);
static const struct gpio_dt_spec card_cs =
	GPIO_DT_SPEC_GET_BY_IDX(DT_NODELABEL(spi20), cs_gpios, 0);

static FATFS fat_fs;
static struct fs_mount_t mnt = {
	.type = FS_FATFS,
	.fs_data = &fat_fs,
	.mnt_point = MOUNT,
};
static struct fs_file_t file;
static bool present, mounted, file_open, closing;
static uint8_t fault;
static uint32_t dropped;
static uint64_t room, written;             /* the room taken at the start, the bytes written */
static uint8_t probe[REC_BLOCK_BYTES];     /* a block read back, on the way in */
static uint16_t open_session;              /* the record being written, for its next part */
static uint8_t open_belka, part;           /* part 1 the file as named, 2 and on _2, _3 … */
static uint32_t open_rate;
/* the session's head and its continuation, repeated at each part's start, in its room's last
 * blocks and after its last block when it is closed or cut (RECORD.md, The file) */
static uint8_t head_copy[REC_HEADS][REC_BLOCK_BYTES];
static unsigned heads_kept;
static bool mirrored;                      /* this part's room has them at its end */

static unsigned heads_of(const uint8_t *head)
{
	return MIN(head[REC_HEAD_BLOCKS_AT], REC_HEADS);
}

static bool heads_whole(void)
{
	return heads_kept && heads_kept == heads_of(head_copy[0]);
}

/* the buffer in RAM_01, shared with the FLPR, so that either core could hold the card without
 * moving it (belka/boards/flpr.overlay; FIRMWARE.md, The sensor on the FLPR); the card's 1 MB/s
 * untouched by the few cycles' wait a running FLPR may add to RAM_01 */
BUILD_ASSERT(DT_REG_SIZE(BUF_NODE) >= RING_BLOCKS * REC_BLOCK_BYTES, "the card's buffer holds it");
static uint8_t (*const ring)[REC_BLOCK_BYTES] = (uint8_t (*)[REC_BLOCK_BYTES])DT_REG_ADDR(BUF_NODE);
static volatile uint32_t head, tail;       /* head the next free, tail the next to write */
static K_SEM_DEFINE(blocks_ready, 0, RING_BLOCKS);
static K_SEM_DEFINE(ring_empty, 0, 1);

static void cut_unfinished(void);

int card_mount(void)
{
	static bool cut;
	int rc;

	if (mounted) {
		return 0;
	}
	rc = fs_mount(&mnt);
	if (rc) {
		fault = FAULT_FS_UNREADABLE;
		LOG_WRN("the card's file system unreadable (%d)", rc);
		return rc < 0 ? rc : -EIO;
	}
	mounted = true;
	fault = FAULT_NONE;
	LOG_INF("the card mounted, %u MB free", card_free_mb());
	if (!cut) {
		cut = true;
		cut_unfinished();        /* a file the power cut, at the first mount */
	}
	return 0;
}

int card_unmount(void)
{
	if (!mounted || file_open) {
		return file_open ? -EBUSY : 0;
	}
	fs_unmount(&mnt);
	/* FatFs's unmount lets the disk go, which the SD stack takes as its power-off — the supply
	 * left on, its EN this file's — and marks it uninitialised; the USB disk class answers "not
	 * ready" for a disk in that state, so it is identified again at once, for the host */
	(void)disk_access_ioctl(DISK, DISK_IOCTL_CTRL_INIT, NULL);
	mounted = false;
	return 0;
}

static bool asleep;
static int64_t off_at;

int card_sleep(void)
{
	int rc;

	if (asleep || !present) {
		return 0;                /* none in the slot: left as the start left it */
	}
	if (file_open || closing) {
		return -EBUSY;
	}
	/* the file system let go and the disk with it, the card idle and still powered (the SDK's
	 * fat_fs.c and sd_ops.c, the stack's power-off reaching no supply) */
	if (mounted) {
		rc = fs_unmount(&mnt);
		if (rc) {
			return rc;
		}
		mounted = false;
	} else {
		(void)disk_access_ioctl(DISK, DISK_IOCTL_CTRL_DEINIT, NULL);
	}
	/* the lines let go before the supply goes: the driver's teardown puts CLK and DI in their
	 * sleep state, inputs without drive (the SDK's spi_nrfx_spim_common.c, pm_suspend), CS, an
	 * output high, let go here; then EN low (BOARD.md, J3) */
	rc = device_deinit(DEVICE_DT_GET(DT_NODELABEL(spi20)));
	if (rc == 0) {
		rc = gpio_pin_configure_dt(&card_cs, GPIO_DISCONNECTED);
	}
	(void)gpio_pin_set_dt(&card_en, 0);
	off_at = k_uptime_get();
	asleep = true;
	return rc;
}

int card_wake(void)
{
	if (!asleep) {
		return 0;
	}
	asleep = false;
	/* kept off 10 ms at the least, its own capacitance unknown; then as at the start: the
	 * supply, its start waited, SPIM20 and CS, the stack's 74 clocks and CMD0 (BOARD.md, J3) */
	int64_t off_ms = k_uptime_get() - off_at;

	if (off_ms < CARD_OFF_MS) {
		k_msleep((int32_t)(CARD_OFF_MS - off_ms));
	}
	(void)gpio_pin_set_dt(&card_en, 1);
	k_msleep(CARD_START_MS);
	(void)device_init(DEVICE_DT_GET(DT_NODELABEL(spi20)));   /* CS an output high again */
	return disk_access_ioctl(DISK, DISK_IOCTL_CTRL_INIT, NULL);
}

bool card_mounted(void)
{
	return mounted;
}

/* block i of an open file read into probe, its CRC whole; FatFs's own calls, as a file of exFAT
 * may pass the 2 GiB of Zephyr's off_t */
static bool block_at(FIL *fp, uint64_t i)
{
	UINT got;

	return f_lseek(fp, (FSIZE_t)(i * REC_BLOCK_BYTES)) == FR_OK &&
	       f_read(fp, probe, REC_BLOCK_BYTES, &got) == FR_OK && got == REC_BLOCK_BYTES &&
	       rec_block_ok(probe);
}

/* what the file's own blocks must agree with: its session from its head, the head's blocks, and
 * the number of the first block after them */
struct own {
	uint16_t session;
	unsigned heads;
	uint32_t first_number;
};

/* a block of this file's after its head's: its CRC whole, a kind numbered, its session the
 * head's, and its number never behind its place — blocks dropped only put it ahead — so that an
 * older file left in the same clusters is not taken for it (RECORD.md, The file) */
static bool ours(FIL *fp, uint64_t i, const struct own *o)
{
	if (!block_at(fp, i) || sys_get_le16(probe + 2) != o->session) {
		return false;
	}
	switch (probe[0]) {
	case REC_END: case REC_TABLE: case REC_INFO: case REC_CONST: case REC_INDEX:
	case REC_DATA: case REC_HG: case REC_SLOW:
		return sys_get_le32(probe + REC_NUMBER_AT) >= o->first_number + (i - o->heads);
	default:
		return false;
	}
}

/* the head's blocks written at the file's pointer */
static bool write_heads(struct fs_file_t *f, uint8_t (*heads)[REC_BLOCK_BYTES], unsigned n)
{
	for (unsigned i = 0; i < n; i++) {
		if (fs_write(f, heads[i], REC_BLOCK_BYTES) != REC_BLOCK_BYTES) {
			return false;
		}
	}
	return true;
}

/* a file the power left in its room cut to its last block of its own and its head's blocks
 * written after it: a file closed, ending in them after a block of its own, left as it is; else
 * halved down to the last one, the blocks written being one run after the head and the room after
 * them another file's, zeros or the head's blocks at the room's end */
static void cut_to_whole(const char *path)
{
	static uint8_t heads[REC_HEADS][REC_BLOCK_BYTES];
	struct fs_file_t f;
	FIL *fp;
	uint64_t n, lo, hi;
	struct own o;

	fs_file_t_init(&f);
	if (fs_open(&f, path, FS_O_RDWR)) {
		return;
	}
	fp = f.filep;
	n = fp->obj.objsize / REC_BLOCK_BYTES;
	if (n < 1 || !block_at(fp, 0) || !rec_is_head(probe)) {
		goto out;                        /* no head of ours: left as it is */
	}
	o.heads = heads_of(probe);
	o.session = sys_get_le16(probe + REC_HEAD_SESSION_AT);
	memcpy(heads[0], probe, REC_BLOCK_BYTES);
	for (unsigned i = 1; i < o.heads; i++) {
		if (!block_at(fp, i) || probe[5] != REC_HEAD_MORE) {
			goto out;
		}
		memcpy(heads[i], probe, REC_BLOCK_BYTES);
	}
	o.first_number = 0;
	if (n > o.heads && block_at(fp, o.heads) && sys_get_le16(probe + 2) == o.session) {
		o.first_number = sys_get_le32(probe + REC_NUMBER_AT);   /* a later part's */
	}
	if (n >= 2 * o.heads + 1 && ours(fp, n - o.heads - 1, &o)) {
		bool closed = true;

		for (unsigned i = 0; closed && i < o.heads; i++) {
			closed = block_at(fp, n - o.heads + i) &&
				 memcmp(probe, heads[i], REC_BLOCK_BYTES) == 0;
		}
		if (closed) {
			goto out;                /* closed, or written to its room's end */
		}
	}
	lo = o.heads - 1;                        /* ours: the head's last block */
	hi = n;                                  /* not */
	while (hi - lo > 1) {
		uint64_t mid = lo + (hi - lo) / 2;

		if (ours(fp, mid, &o)) {
			lo = mid;
		} else {
			hi = mid;
		}
	}
	if (f_lseek(fp, (FSIZE_t)((lo + 1) * REC_BLOCK_BYTES)) == FR_OK &&
	    write_heads(&f, heads, o.heads) && f_truncate(fp) == FR_OK) {
		LOG_INF("%s cut to its %llu blocks of its own", path, (unsigned long long)(lo + 1));
	}
out:
	fs_close(&f);
}

/* at the start, after a power cut or a reset that left a record open */
static void cut_unfinished(void)
{
	static struct fs_dirent entry;
	struct fs_dir_t dir;
	char path[80];

	fs_dir_t_init(&dir);
	if (fs_opendir(&dir, MOUNT)) {
		return;
	}
	while (fs_readdir(&dir, &entry) == 0 && entry.name[0] != '\0') {
		size_t len = strlen(entry.name);

		if (entry.type == FS_DIR_ENTRY_FILE && len > 5 &&
		    strcmp(entry.name + len - 5, ".MUFS") == 0) {
			snprintf(path, sizeof(path), MOUNT "/%s", entry.name);
			cut_to_whole(path);
		}
	}
	fs_closedir(&dir);
}

int card_init(void)
{
	int rc;

	/* the card's supply first, U6's EN, and its start waited: U6's 1.15 ms at the most and
	 * the card's 1 ms after (BOARD.md, J3); then SPIM20, the slot and the disk, in this order,
	 * their init deferred in the devicetree: until now CS was let go, not held high into a card
	 * not yet powered (FIRMWARE.md, The pins) */
	(void)gpio_pin_configure_dt(&card_en, GPIO_OUTPUT_ACTIVE);
	k_msleep(CARD_START_MS);
	(void)device_init(DEVICE_DT_GET(DT_NODELABEL(spi20)));
	(void)device_init(DEVICE_DT_GET(DT_NODELABEL(sdhc0)));
	(void)device_init(DEVICE_DT_GET(DT_CHILD(DT_NODELABEL(sdhc0), mmc)));
	rc = disk_access_init(DISK);

	if (rc) {
		fault = FAULT_NO_CARD;
		LOG_WRN("no card (%d)", rc);
		return rc < 0 ? rc : -ENODEV;
	}
	present = true;
	return 0;
}

uint8_t card_fault(void)
{
	return fault;
}

bool card_present(void)
{
	return present;
}

uint8_t card_fs(void)
{
	return present ? 2 : 0;            /* the card's format read, to come */
}

static bool free_room(struct fs_statvfs *st)
{
	return mounted && fs_statvfs(MOUNT, st) == 0;
}

/* the card's free bytes, the room taken and not yet written counted with them */
static uint64_t free_bytes(const struct fs_statvfs *st)
{
	uint64_t bytes = (uint64_t)st->f_bfree * st->f_frsize;

	if (file_open && room > written) {
		bytes += room - written;
	}
	return bytes;
}

uint8_t card_free_pct(void)
{
	struct fs_statvfs st;
	uint64_t all;

	if (!free_room(&st) || st.f_blocks == 0) {
		return 0;
	}
	all = (uint64_t)st.f_blocks * st.f_frsize;
	return (uint8_t)MIN(free_bytes(&st) * 100 / all, 100u);
}

uint32_t card_free_mb(void)
{
	struct fs_statvfs st;

	if (!free_room(&st)) {
		return 0;
	}
	return (uint32_t)(free_bytes(&st) / (1024 * 1024));
}

/* the bytes of a day's record at its rate: four blocks every 120 steps (RECORD.md, The file) */
static uint64_t day_bytes(uint32_t rate_hz)
{
	return (uint64_t)rate_hz * DAY_S * (4u * REC_BLOCK_BYTES) / REC_INFO_STEPS;
}

/* the file's room taken in one run, FatFs's f_expand (CONFIG_FS_FATFS_EXTRA_NATIVE_API): a day of
 * the record, or the card's free room if less, FAT32's limit on FAT32; a quarter of it twice more
 * where no such run is free; else none, the file growing as it goes */
static void take_room(uint32_t rate_hz)
{
	FIL *fp = file.filep;
	struct fs_statvfs st;
	uint64_t want = day_bytes(rate_hz);

	room = 0;
	if (fs_statvfs(MOUNT, &st) == 0) {
		uint64_t cluster = (uint64_t)fp->obj.fs->csize * 512u;
		uint64_t avail = (uint64_t)st.f_bfree * st.f_frsize;

		/* one cluster kept free, so that the end has its block when the card is full */
		want = MIN(want, avail > cluster ? avail - cluster : 0);
	}
	want = MIN(want, FILE_CAP);
	for (int i = 0; i < ROOM_TRIES; i++) {
		want -= want % REC_BLOCK_BYTES;
		if (want < REC_BLOCK_BYTES) {
			break;
		}
		if (f_expand(fp, (FSIZE_t)want, 1) == FR_OK) {
			room = want;
			LOG_INF("%llu MB taken for the record", (unsigned long long)(room >> 20));
			return;
		}
		want /= 4;
	}
	LOG_WRN("no run of free room: the file grows as it goes");
}

/* the file of a part opened and its room taken: part 1 as the record names it, the next parts
 * _2, _3 and on, each begun with the session's head again, so that each reads on its own */
static void part_name(char *name, size_t cap)
{
	if (part == 1) {
		snprintf(name, cap, "S%05uB%02u.MUFS", open_session, open_belka);
	} else {
		snprintf(name, cap, "S%05uB%02u_%u.MUFS", open_session, open_belka, part);
	}
}

bool card_recording(char *name, size_t cap, uint64_t *bytes)
{
	if (!file_open) {
		return false;
	}
	part_name(name, cap);
	*bytes = written;
	return true;
}

static int open_part(void)
{
	char path[48], name[32];
	int rc;

	part_name(name, sizeof(name));
	snprintf(path, sizeof(path), MOUNT "/%s", name);
	fs_file_t_init(&file);
	rc = fs_open(&file, path, FS_O_CREATE | FS_O_WRITE | FS_O_TRUNC);
	if (rc) {
		fault = FAULT_WRITE_FAILED;
		return rc;
	}
	written = 0;
	mirrored = false;
	take_room(open_rate);
	return 0;
}

/* the head's blocks after the part's last block, the room after them given back */
static void close_part(void)
{
	if (heads_whole() && write_heads(&file, head_copy, heads_kept)) {
		written += (uint64_t)heads_kept * REC_BLOCK_BYTES;
	}
	(void)f_truncate((FIL *)file.filep);
	room = 0;
	fs_close(&file);
}

/* the head's blocks in the room's last blocks too, once they are written at its start */
static void mirror(void)
{
	uint64_t at = room - (uint64_t)heads_kept * REC_BLOCK_BYTES;

	mirrored = true;
	if (room < (2u * heads_kept + 1u) * REC_BLOCK_BYTES || written > at) {
		return;
	}
	if (fs_seek(&file, (off_t)at, FS_SEEK_SET) != 0 || !write_heads(&file, head_copy, heads_kept) ||
	    fs_seek(&file, (off_t)written, FS_SEEK_SET) != 0) {
		LOG_WRN("the head's blocks not put at the room's end");
		(void)fs_seek(&file, (off_t)written, FS_SEEK_SET);
	}
}

/* the writer's: this part full, closed at its last byte, the next opened with the head first */
static void next_part(void)
{
	close_part();
	part++;
	if (open_part() == 0 && heads_whole() && write_heads(&file, head_copy, heads_kept)) {
		written = (uint64_t)heads_kept * REC_BLOCK_BYTES;
		mirror();
		LOG_INF("the record goes on in part %u", part);
	} else {
		fault = FAULT_WRITE_FAILED;
	}
}

/* a number recorded again: the parts after the first that its file had before deleted, so that
 * every part is its first one's (FIRMWARE.md, The record) */
static void drop_parts(void)
{
	char path[48];

	for (unsigned k = 2; k < 256; k++) {
		snprintf(path, sizeof(path), MOUNT "/S%05uB%02u_%u.MUFS", open_session, open_belka,
			 k);
		if (fs_unlink(path)) {
			break;                   /* the next not there: none after it either */
		}
	}
}

int card_open(uint16_t session, uint8_t belka, uint32_t rate_hz)
{
	int rc;

	if (!mounted || file_open) {
		return -1;
	}
	open_session = session;
	open_belka = belka;
	open_rate = rate_hz;
	part = 1;
	heads_kept = 0;
	rc = open_part();
	if (rc) {
		return rc;
	}
	drop_parts();
	head = tail = 0;
	dropped = 0;
	closing = false;
	fault = FAULT_NONE;                  /* a full or failed write before is this file's
					      * to find again, not the last one's */
	file_open = true;
	return 0;
}

void card_put(const uint8_t block[REC_BLOCK_BYTES])
{
	uint32_t next = (head + 1) % RING_BLOCKS;

	if (!file_open || closing) {
		return;
	}
	if (next == tail || (fault == FAULT_CARD_FULL && block[0] != REC_END)) {
		dropped++;                       /* the buffer full, the card busy too long; or
						  * the card itself full — its end still tried */
		return;
	}
	if (heads_kept < REC_HEADS && memcmp(block, "MUFS", 4) == 0 &&
	    block[5] == (heads_kept ? REC_HEAD_MORE : REC_HEAD)) {
		memcpy(head_copy[heads_kept++], block, REC_BLOCK_BYTES);
	}
	memcpy(ring[head], block, REC_BLOCK_BYTES);
	head = next;
	k_sem_give(&blocks_ready);
}

uint32_t card_dropped(void)
{
	return dropped;
}

void card_close(void)
{
	if (file_open) {
		closing = true;                  /* the writer closes it once the ring is out */
		k_sem_give(&blocks_ready);
	}
}

bool card_busy(void)
{
	return file_open;
}

/* 1 every session's file deleted, 2 the card formatted; the file system is the record's
 * meanwhile (main.c refuses both while the Belka records) */
int card_erase(uint8_t what)
{
	struct fs_dir_t dir;
	static struct fs_dirent ent;
	int rc = 0;

	if (!present) {
		return -ENODEV;
	}
	if (file_open) {
		return -EBUSY;
	}
	fault = FAULT_NONE;
	if (what == 2) {
		card_unmount();
		rc = fs_mkfs(FS_FATFS, (uintptr_t)"SD:", NULL, 0);   /* FatFs wants the colon */
		card_mount();
		return rc ? -EIO : 0;
	}
	if (what != 1) {
		return -EINVAL;
	}
	if (!mounted) {
		return -ENODEV;
	}
	fs_dir_t_init(&dir);
	if (fs_opendir(&dir, MOUNT)) {
		return -EIO;
	}
	while (fs_readdir(&dir, &ent) == 0 && ent.name[0]) {
		size_t len = strlen(ent.name);
		char path[sizeof(MOUNT) + MAX_FILE_NAME + 1];

		if (ent.type == FS_DIR_ENTRY_FILE && len > 5 &&
		    strcmp(ent.name + len - 5, ".MUFS") == 0) {
			snprintf(path, sizeof(path), MOUNT "/%s", ent.name);
			if (fs_unlink(path)) {
				rc = -EIO;
			}
		}
	}
	fs_closedir(&dir);
	return rc;
}

/* what is written saved to the card every few seconds, 3 by default: the settings' save, the
 * most a power cut loses (unit_table.h) */
static int64_t save_ms(void)
{
	return (int64_t)unit_table_get(store.table, UT_SAVE) * 1000;
}

static void writer(void *a, void *b, void *c)
{
	int64_t last_sync = k_uptime_get();

	ARG_UNUSED(a); ARG_UNUSED(b); ARG_UNUSED(c);
	for (;;) {
		k_sem_take(&blocks_ready, K_MSEC(save_ms()));
		while (file_open && tail != head) {
			ssize_t n;

			if (written + (1u + REC_HEADS) * REC_BLOCK_BYTES > FILE_CAP &&
			    fault == FAULT_NONE) {
				next_part();     /* 2 GiB: the record goes on in the next file */
			}
			n = fs_write(&file, ring[tail], REC_BLOCK_BYTES);

			if (n != REC_BLOCK_BYTES) {
				/* FatFs gives a short write, not -ENOSPC, when the volume is full */
				fault = n >= 0 ? FAULT_CARD_FULL : FAULT_WRITE_FAILED;
				LOG_ERR("a write failed (%d)", (int)n);
			}
			if (n > 0) {
				written += (uint64_t)n;
			}
			tail = (tail + 1) % RING_BLOCKS;
			if (!mirrored && heads_whole() &&
			    written >= (uint64_t)heads_kept * REC_BLOCK_BYTES) {
				mirror();
			}
		}
		if (tail == head) {
			k_sem_give(&ring_empty);
			if (closing && file_open) {
				close_part();    /* the head's blocks after the end, the room
						  * not written given back */
				file_open = false;
				closing = false;
				continue;
			}
		}
		if (file_open && k_uptime_get() - last_sync >= save_ms()) {
			fs_sync(&file);              /* a power cut loses 3 s at most; the file
						      * keeps its room, cut at the next start */
			last_sync = k_uptime_get();
		}
	}
}

K_THREAD_DEFINE(card_writer, 2048, writer, NULL, NULL, NULL, WRITER_PRIO, 0, 0);
