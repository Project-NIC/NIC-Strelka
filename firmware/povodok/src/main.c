/* NIC-Strelka — Povodok: it commands the set, gathers it and talks to the phone (FIRMWARE.md). The
 * skeleton with the phone's side on it: the PMIC and the power, the light, the magnets, USB, the
 * clock for the set's grid; SMP over TCP on 1337, a unit's frames in 64/27, the lock on every
 * connection (shared/smp_tcp.c) and Strelka's group 64 (common/strelka_mgmt.c), its commands acting
 * on the link's logic (common/povodok_link.c) and on the settings kept across power-ons. The radio
 * itself — the SYNCs on the air, ESB to the Belkas — is shared/link.h, on a thread of its own, and
 * every use of `link` elsewhere holds its lock. What goes to the Belkas over ESB — a frame from
 * 64/27, the table, the session, 64/0 of a number not taken, the download on port 1401 — is
 * shared/smp_link_povodok.c, which the link calls, and so is the taking over the radio, 64/8 and
 * 64/9 (common/taking.c), begun by 64/13 there; the live view's messages (shared/live_udp.c) go as
 * the link calls povodok_period_done. The phone's way in is shared/phone_net.c — the USB network
 * adapter with DHCP for the phone, the Wi-Fi joined with the name and password that Bluetooth LE
 * brought in the first minutes (shared/ble_prov.c). Built against nRF Connect SDK v3.4.0, not run
 * on hardware. */
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/hwinfo.h>
#include <zephyr/drivers/watchdog.h>
#include <zephyr/sys/reboot.h>
#include <zephyr/logging/log.h>
#include <zephyr/mgmt/mcumgr/mgmt/callbacks.h>
#include <zephyr/retention/bootmode.h>
#include <zephyr/net/dns_sd.h>
#include "ble_prov.h"
#include "boot.h"
#include "clock.h"
#include "crypto.h"
#include "gauge.h"
#include "light.h"
#include "pmic.h"
#include "power.h"
#include "link.h"
#include "live_msg.h"
#include "live_udp.h"
#include "magnet.h"
#include "phone_net.h"
#include "povodok_link.h"
#include "protocol.h"
#include "smp_link_povodok.h"
#include "smp_tcp.h"
#include "store.h"
#include "strelka_mgmt_zephyr.h"
#include "usb.h"

LOG_MODULE_REGISTER(povodok, LOG_LEVEL_INF);

#define TABLE_MAX 4096                     /* the set's table's text held for the Belkas */

static uint64_t chip_id;
/* the set, the number 0–3 (0 the first by design), the password's hash and the gauge's
 * state: store.h's, kept across power-ons */
static uint8_t password_hash[32];          /* the kept one, or the factory's */

/* found on the network by name, as printers are (PHONE.md, The link): the service _strelka._tcp
 * on 1337, the instance "Strelka P1 A1B2C3D4" — the Povodok's number from 1, as written on its
 * box, and the set's address — or "Strelka 12 P1 A1B2C3D4" with the set's own number, made in
 * main, so that the application finds every Povodok of its set, the network's way of gathering
 * among them, without searching the addresses */
static char sd_instance[40] = "Strelka";
/* the service mode, from every start until the application's 64/20: Bluetooth LE on for the
 * network, the set's setting allowed; out of it, Bluetooth LE off and every setting refused with 6,
 * until the unit is switched off and on (FIRMWARE.md, The service mode) */
static bool service = true;
DNS_SD_REGISTER_TCP_SERVICE(strelka_sd, sd_instance, "_strelka", "local", DNS_SD_EMPTY_TXT,
			    SMP_PORT);
static struct povodok_link link;
static struct strelka_session session;     /* 64/1, to go to every Belka by the link */
static uint8_t table[TABLE_MAX];
static uint32_t table_len;
static bool measuring;                     /* the SYNC's state, bit 15: the record runs */

/* ---- the light's blink and the delayed deeds ------------------------------------------------ */

/* the standing pattern: Povodok's own, green and red in turn, the cell low off the cable; on the
 * cable the PMIC's only while it charges or its charger is at fault (FIRMWARE.md, The magnets and
 * the light) */
static enum light standing_light(void)
{
	switch (pmic_charge()) {
	case PMIC_CHARGING:
	case PMIC_CHARGE_FAULT:
		return LIGHT_CHARGER;
	case PMIC_OFF_CABLE:
		return gauge_pct() < 20 && gauge_present() ? LIGHT_RED_BLINK : LIGHT_GREEN_RED;
	default:
		return LIGHT_GREEN_RED;
	}
}

static void blink_over(struct k_work *w)
{
	ARG_UNUSED(w);
	light_set(standing_light());
}
static K_WORK_DELAYABLE_DEFINE(blink_work, blink_over);

static volatile bool go_off;

static void off_now(struct k_work *w)
{
	ARG_UNUSED(w);
	go_off = true;           /* main's thread takes it, off the system work queue */
}
static K_WORK_DELAYABLE_DEFINE(off_work, off_now);

/* the restart after the factory settings, or after a set given: the unit stays on (power.h) */
static bool factory_restart;

static void reboot_now(struct k_work *w)
{
	ARG_UNUSED(w);
	power_restart(factory_restart);
}
static K_WORK_DELAYABLE_DEFINE(reboot_work, reboot_now);

/* MCUmgr's restart, 0/5, with its boot_mode 1: into MCUboot's serial recovery, the firmware over
 * the cable from the application (FIRMWARE.md, The firmware's own updates) — only on the cable,
 * for the USB driver waits 200 ms for VBUS at MCUboot's start and no more, and a recovery begun
 * without it would wait for good on a port never up; and not while the set records */
static enum mgmt_cb_return on_reset(uint32_t event, enum mgmt_cb_return prev, int32_t *rc,
				    uint16_t *group, bool *abort_more, void *data, size_t size)
{
	const struct os_mgmt_reset_data *r = data;

	ARG_UNUSED(event);
	ARG_UNUSED(prev);
	ARG_UNUSED(group);
	ARG_UNUSED(abort_more);
	ARG_UNUSED(size);
	if (r->boot_mode == BOOT_MODE_TYPE_BOOTLOADER &&
	    (measuring || (pmic_present() && !pmic_vbus()))) {
		*rc = MGMT_ERR_EBADSTATE;
		return MGMT_CB_ERROR_RC;
	}
	return MGMT_CB_OK;
}
static struct mgmt_callback reset_hook = {
	.callback = on_reset,
	.event_id = MGMT_EVT_OP_OS_MGMT_RESET,
};

/* ---- the record's state, from the magnets and from the application --------------------------- */

static void set_record(bool run)
{
	if (run == measuring) {
		return;
	}
	measuring = run;
	povodok_link_record(&link, run);
	light_flash(run ? COLOUR_GREEN : COLOUR_RED, 2000);
}

/* ---- the live view to the phone, a message a period (PHONE.md) ------------------------------ */

/* the link calls it after the PASSes of a period, the gathering whole, its lock held; one message
 * or two */
void povodok_period_done(void)
{
	static struct live_msg msgs[LIVE_MSG_MESSAGES];
	unsigned n;

	if (service) {
		return;                          /* the live view is the work's, not the service's */
	}
	n = live_msg_from_link(&link, session.s, msgs);

	for (unsigned i = 0; i < n; i++) {
		live_udp_send(msgs[i].bytes, msgs[i].len);
	}
}

/* ---- Strelka's group 64, Povodok's side (COMMANDS.md) --------------------------------------- */

static int op_info(struct strelka_info *out, void *ctx)
{
	ARG_UNUSED(ctx);
	out->chip = chip_id;
	out->n = store.number;
	out->who = WHO_POVODOK;
	out->label = store.label;
	out->fw[0] = STRELKA_FW_MAJOR;
	out->fw[1] = STRELKA_FW_MINOR;
	out->fw[2] = STRELKA_FW_PATCH;
	out->cell_pct = gauge_pct();
	out->cell_mv = gauge_mv();
	out->temp_centi = gauge_temp_centi();
	out->state = measuring ? BELKA_RECORDING : BELKA_WAITING;
	return 0;
}

static int op_session(const struct strelka_session *s, void *ctx)
{
	ARG_UNUSED(ctx);
	if (measuring) {
		return SMP_ERR_BAD_STATE;        /* not while the set records */
	}
	session = *s;
	povodok_link_live(&link, service ? S0_LIVE_OFF : s->live);   /* on at 64/20 */
	/* the three ways of gathering (PRINCIPLE.md): by the set's radio, or by the network, every
	 * Povodok sending the application what it heard itself */
	povodok_link_gather(&link, s->net);
	povodok_link_wake(&link);        /* a START first, every unit awake for it */
	/* with the period of the instant t, the one it came in, to every Belka over ESB */
	session.p = link.period;
	session.p_given = true;
	smp_link_povodok_session(&session);
	return 0;
}

static int op_blink(uint32_t seconds, void *ctx)
{
	ARG_UNUSED(ctx);
	if (seconds == 0) {
		k_work_cancel_delayable(&blink_work);
		light_set(standing_light());
		return 0;
	}
	light_set(LIGHT_ORANGE_FAST);
	k_work_reschedule(&blink_work, K_SECONDS(seconds));
	return 0;
}

static int op_off(void *ctx)
{
	ARG_UNUSED(ctx);
	/* recording, the set is stopped first — five SYNCs saying so — then off; the answer leaves
	 * before the board goes dark */
	boot_ending(BOOTLOG_END_COMMAND);    /* unless the magnet or the loop told its own */
	set_record(false);
	k_work_reschedule(&off_work, K_MSEC(500));
	return 0;
}

/* 64/19: the set given to this Povodok by the application, its key opened under the write's own
 * lock (common/strelka_mgmt.c): kept, and the unit started again on it */
static int op_give(const struct strelka_give *g, void *ctx)
{
	struct store_set set = {
		.address = (uint32_t)g->addr[0] | (uint32_t)g->addr[1] << 8 |
			   (uint32_t)g->addr[2] << 16 | (uint32_t)g->addr[3] << 24,
		.channel = g->ch,
	};
	int rc;

	ARG_UNUSED(ctx);
	if (!service) {
		return SMP_ERR_BAD_STATE;        /* a setting: the service mode's alone */
	}
	if (measuring) {
		return SMP_ERR_BAD_STATE;        /* not while the set records */
	}
	memcpy(set.key, g->key, sizeof(set.key));
	rc = store_join(&set, g->n);
	if (rc == 0) {
		rc = store_label(g->label);
	}
	memset(&set, 0, sizeof(set));
	if (rc) {
		return SMP_ERR_UNKNOWN;
	}
	k_work_reschedule(&reboot_work, K_MSEC(500));
	return 0;
}

static int op_forget(void *ctx)
{
	ARG_UNUSED(ctx);
	if (!service) {
		return SMP_ERR_BAD_STATE;        /* a setting: the service mode's alone */
	}
	store_forget();                  /* the factory's password again */
	phone_net_forget();              /* the network's name and password */
	factory_restart = true;
	k_work_reschedule(&reboot_work, K_MSEC(2000));   /* after the orange's 2 s */
	return 0;
}

/* every request of group 64 under the link's lock: its commands act on the logic, none long */
void strelka_mgmt_hold(bool on)
{
	if (on) {
		link_lock();
	} else {
		link_unlock();
	}
}

/* the set on ESB or about to be: a download running, or its SYNCs not back yet */
static bool on_esb(void)
{
	return smp_link_povodok_fetching() || link.awake || link.announcing || link.esb;
}

static int op_record(bool run, void *ctx)
{
	ARG_UNUSED(ctx);
	if (run && service) {
		return SMP_ERR_BAD_STATE;        /* the record is the work's: 64/20 first */
	}
	if (run && on_esb()) {
		return SMP_ERR_BAD_STATE;        /* the download out, the SYNCs back first */
	}
	set_record(run);
	return 0;
}

static int op_live(uint8_t code, void *ctx)
{
	ARG_UNUSED(ctx);
	if (code != S0_LIVE_OFF && service) {
		return SMP_ERR_BAD_STATE;        /* the live view is the work's: 64/20 first */
	}
	if (code != S0_LIVE_OFF && on_esb()) {
		return SMP_ERR_BAD_STATE;        /* the download out, the SYNCs back first */
	}
	session.live = code;
	povodok_link_live(&link, code);
	return 0;
}

static int op_search(bool run, void *ctx)
{
	ARG_UNUSED(ctx);
	if (!service) {
		return SMP_ERR_BAD_STATE;        /* a setting: the service mode's alone */
	}
	if (run && measuring) {
		return SMP_ERR_BAD_STATE;        /* searching, the first sends CALLs, no SYNCs */
	}
	povodok_link_search(&link, run);
	return 0;
}

static int op_found(struct strelka_found *list, unsigned max, unsigned *n, void *ctx)
{
	ARG_UNUSED(ctx);
	*n = 0;
	for (unsigned i = 0; i < link.found_n && *n < max; i++) {
		list[*n].chip = link.found[i].chip;
		list[*n].rssi = link.found[i].rssi;
		list[*n].ago_s = (link.period - link.found[i].period) / STRELKA_PERIODS_A_S;
		(*n)++;
	}
	return 0;
}

static int op_take(uint64_t chip, uint8_t n, void *ctx)
{
	ARG_UNUSED(ctx);
	if (!service) {
		return SMP_ERR_BAD_STATE;        /* a setting: the service mode's alone */
	}
	if (n < 1 || n > STRELKA_BELKAS_MAX ||
	    (link.belka[n].taken && link.belka[n].chip != chip)) {
		return SMP_ERR_INVAL;            /* a number is one unit's in the set, of any kind */
	}
	for (unsigned i = 0; i < link.found_n; i++) {
		if (link.found[i].chip == chip) {
			/* heard: the key agreed and the set given over the radio, 64/8 and 64/9, she
			 * in 64/14 once it ends well; not with the set on ESB, nor without a set */
			int rc = on_esb() ? -ENOENT : smp_link_povodok_take(chip, n);

			return rc == -EBUSY ? SMP_ERR_BUSY : rc ? SMP_ERR_BAD_STATE : 0;
		}
	}
	return SMP_ERR_NOENT;
}

static int op_set(struct strelka_set *out, void *ctx)
{
	ARG_UNUSED(ctx);
	out->n = 0;
	for (unsigned k = 1; k <= STRELKA_BELKAS_MAX; k++) {
		const struct povodok_belka *b = &link.belka[k];
		struct strelka_set_belka *o = &out->belka[out->n];

		if (!b->taken) {
			continue;
		}
		o->n = (uint8_t)k;
		o->chip = b->chip;
		o->ago = link.period > b->last_period ? link.period - b->last_period : 0;
		o->by = b->by;
		if (b->item_known[ITEM_STATE]) {
			o->state = ITEM_HIGH(b->item[ITEM_STATE]);
			o->fault = ITEM_LOW(b->item[ITEM_STATE]);
		}
		o->rc_known = smp_link_povodok_rc((uint8_t)k, &o->rc);   /* over ESB */
		o->esb = povodok_link_esb_povodok(&link, (uint8_t)k);
		o->esb_known = o->esb != 0xFF;
		out->n++;
	}
	out->povodoks = (uint8_t)(1u << store.number);
	for (unsigned k = 0; k < STRELKA_POVODOKS_MAX; k++) {
		if (link.povodok_known[k] && link.tick - link.povodok_heard_tick[k] < LINK_PERIODS_A_S) {
			out->povodoks |= (uint8_t)(1u << k);
		}
	}
	out->ch = link.cfg.channel;
	out->spare = link.spare;
	return 0;
}

/* 64/21: the session from the Belkas, Povodok going round them over ESB, those answering on its
 * channel its own (common/fetch.c), the answers out on port 1401 (shared/smp_link_povodok.c) */
static int op_fetch(const struct strelka_fetch *f, void *ctx)
{
	uint8_t every[STRELKA_BELKAS_MAX];
	unsigned n = 0;

	ARG_UNUSED(ctx);
	if (link.record || link.live_code != S0_LIVE_OFF) {
		return SMP_ERR_BAD_STATE;        /* ESB only while the set neither records nor shows */
	}
	if (f->n) {
		return smp_link_povodok_fetch(f->s, f->belka, f->from, f->part, f->n) ?
		       SMP_ERR_BUSY : 0;         /* 10 while a download runs */
	}
	for (unsigned k = 1; k <= STRELKA_BELKAS_MAX; k++) {
		if (link.belka[k].taken) {
			every[n++] = (uint8_t)k;
		}
	}
	return smp_link_povodok_fetch(f->s, every, NULL, NULL, n) ? SMP_ERR_BUSY : 0;
}

/* 64/24: the set moved to a channel at the application's word, at rest alone */
static int op_move(uint8_t channel, void *ctx)
{
	ARG_UNUSED(ctx);
	if (measuring) {
		return SMP_ERR_BAD_STATE;
	}
	return povodok_link_move(&link, channel) ? SMP_ERR_INVAL : 0;
}

/* 64/23: what this Povodok knows already, of the band and of each Belka, for the diagnostics */
static int op_diag(uint32_t from, struct strelka_diag_band *band, struct strelka_diag_belka *list,
		   unsigned max, unsigned *n, bool *more, void *ctx)
{
	ARG_UNUSED(ctx);
	unsigned index = 0;

	*n = 0;
	*more = false;
	for (unsigned k = 1; k <= STRELKA_BELKAS_MAX; k++) {
		const struct povodok_belka *b = &link.belka[k];
		struct strelka_diag_belka *o;

		if (!b->taken || index++ < from) {
			continue;
		}
		if (*n == max) {
			*more = true;
			break;
		}
		o = &list[(*n)++];
		o->n = (uint8_t)k;
		o->rssi = b->rssi;
		o->ago = link.period > b->last_period ? link.period - b->last_period : 0;
		memcpy(o->item, b->item, sizeof(o->item));
		memcpy(o->known, b->item_known, sizeof(o->known));
	}
	band->ch = link.cfg.channel;
	band->spare = link.spare;
	for (unsigned k = 0; k < STRELKA_POVODOKS_MAX; k++) {
		band->margin[k] = k == store.number ? link.margin : link.margin_povodok[k];
	}
	memcpy(band->noise, link.noise_povodok, sizeof(band->noise));
	memcpy(band->bnoise, link.noise_belka, sizeof(band->bnoise));
	return 0;
}

static int op_drop(uint8_t n, void *ctx)
{
	ARG_UNUSED(ctx);
	if (!service) {
		return SMP_ERR_BAD_STATE;        /* a setting: the service mode's alone */
	}
	if (!link.belka[n].taken) {
		return SMP_ERR_NOENT;
	}
	povodok_link_drop(&link, n);
	return 0;
}

static int op_password_hash(uint8_t hash[32], void *ctx)
{
	ARG_UNUSED(ctx);
	memcpy(hash, password_hash, 32);
	return 0;
}

static int op_identity(uint8_t priv[32], void *ctx)
{
	ARG_UNUSED(ctx);
	return store_identity(priv);
}

static int op_password_set(const uint8_t hash[32], void *ctx)
{
	ARG_UNUSED(ctx);
	if (!service) {
		return SMP_ERR_BAD_STATE;        /* a setting: the service mode's alone */
	}
	memcpy(password_hash, hash, 32);
	return store_pw(hash) ? SMP_ERR_UNKNOWN : 0;
}

static int op_table(const struct strelka_table_piece *p, void *ctx)
{
	ARG_UNUSED(ctx);
	if (p->len > TABLE_MAX) {
		return SMP_ERR_TOO_LARGE;
	}
	if (p->off == 0) {
		memset(table, 0, sizeof(table));
		table_len = p->len;
	}
	memcpy(table + p->off, p->csv, p->csv_len);
	if (p->off + p->csv_len == table_len) {
		smp_link_povodok_table(table, table_len);   /* whole: to every Belka over ESB */
	}
	return 0;
}

/* 64/20: out of the service mode — Bluetooth LE off by main's loop, the settings refused, the
 * Belkas' setting commands not bridged — until switched off and on */
static int op_work(void *ctx)
{
	ARG_UNUSED(ctx);
	if (service) {
		service = false;
		smp_tcp_service(false);
		ble_prov_stop_soon();
		povodok_link_live(&link, session.live);   /* the session's live view, if it asks one */
		LOG_INF("out of the service mode: at work");
	}
	return 0;
}

/* 64/25: Povodok's settings (unit_table.h), its radio's full power, for the link's radio */
static int op_settings(uint8_t table[UNIT_TABLE_BYTES], uint8_t *kind, void *ctx)
{
	ARG_UNUSED(ctx);
	memcpy(table, store.table, UNIT_TABLE_BYTES);
	*kind = UNIT_POVODOK;
	return 0;
}

static int op_settings_write(const uint8_t table[UNIT_TABLE_BYTES], void *ctx)
{
	ARG_UNUSED(ctx);
	return store_table(table) ? SMP_ERR_UNKNOWN : 0;
}

/* 64/26: the boot log */
static int op_boot(uint32_t from, uint8_t *recs, unsigned max, unsigned *n, bool *more, void *ctx)
{
	ARG_UNUSED(ctx);
	return boot_page(from, recs, max, n, more);
}

static const struct strelka_ops ops = {
	.info = op_info, .session = op_session, .blink = op_blink, .off = op_off,
	.forget = op_forget, .record = op_record, .live = op_live, .search = op_search,
	.found = op_found, .take = op_take, .set = op_set, .drop = op_drop, .diag = op_diag,
	.move = op_move,
	.password_hash = op_password_hash, .password_set = op_password_set, .table = op_table,
	.identity = op_identity,
	.give = op_give, .work = op_work, .fetch = op_fetch, .settings = op_settings,
	.settings_write = op_settings_write, .boot = op_boot,
};

/* ---- the magnets ---------------------------------------------------------------------------- */

/* the factory settings by the magnets, in the service mode alone, as 64/7: 5 s of orange, fast,
 * that the hand sees the hold taken, then forgotten and started again at once */
static void factory_now(struct k_work *w)
{
	ARG_UNUSED(w);
	store_forget();
	phone_net_forget();
	factory_restart = true;
	k_work_reschedule(&reboot_work, K_NO_WAIT);
}
static K_WORK_DELAYABLE_DEFINE(factory_work, factory_now);

static void on_magnet(enum magnet_event e)
{
	switch (e) {
	case MAGNET_A_SHORT:
		light_show_cell(gauge_pct());
		break;
	case MAGNET_A_OFF:
		boot_ending(BOOTLOG_END_SWITCH);
		link_lock();
		op_off(NULL);
		link_unlock();
		break;
	case MAGNET_FACTORY:
		if (!service) {
			light_flash(COLOUR_RED, 2000);  /* at work: switched off and on first */
			break;
		}
		light_set(LIGHT_ORANGE_FAST);
		k_work_reschedule(&factory_work, K_SECONDS(5));
		break;
	}
}

int main(void)
{
	const struct device *wdt = DEVICE_DT_GET(DT_ALIAS(watchdog0));
	struct wdt_timeout_cfg wdt_cfg = { .window.max = 5000, .flags = WDT_FLAG_RESET_SOC };
	struct povodok_link_cfg link_cfg;
	int wdt_ch, rc;

	/* the PMIC, the settings kept and the gauge first: then whether Povodok is switched on —
	 * magnet A, or the cable — or switched off on the cable, which idles in power_start, or a
	 * magnet brushed past, which goes back into ship mode (FIRMWARE.md, The PMIC); each step of
	 * the start in the boot log, begun before power_start clears the reset's cause (FIRMWARE.md,
	 * The boot log) */
	boot_begin();
	boot_step(BOOT_P_PMIC, pmic_init());
	boot_step(BOOT_P_SETTINGS, store_load());
	boot_step(BOOT_P_GAUGE, gauge_init(store.gauge_len ? store.gauge : NULL, store.gauge_len));
	light_init();
	power_start(true);
	boot_step(BOOT_P_POWER, 0);
	hwinfo_get_device_id((uint8_t *)&chip_id, sizeof(chip_id));
	LOG_INF("Povodok, firmware %u.%u.%u, chip %016llx", STRELKA_FW_MAJOR, STRELKA_FW_MINOR,
		STRELKA_FW_PATCH, (unsigned long long)chip_id);
	if (store.pw_loaded) {
		memcpy(password_hash, store.pw, sizeof(password_hash));
	} else {
		/* the factory settings' password, the build's own, until the application changes it */
		strelka_sha256((const uint8_t *)CONFIG_STRELKA_FACTORY_PASSWORD,
			       strlen(CONFIG_STRELKA_FACTORY_PASSWORD), password_hash);
	}
	/* the name as a person reads it: the set's own number if it has one, the Povodok 1–4 —
	 * 0–3 inside — and the set's address, unique where two sets share a network */
	if (store.label) {
		snprintf(sd_instance, sizeof(sd_instance), "Strelka %u P%u %08X", store.label,
			 store.number + 1u, (unsigned int)store.set.address);
	} else {
		snprintf(sd_instance, sizeof(sd_instance), "Strelka P%u %08X", store.number + 1u,
			 (unsigned int)store.set.address);
	}
	link_cfg = (struct povodok_link_cfg){ .number = store.number,
					      .address = store.set.address,
					      .channel = store.set.channel };
	povodok_link_init(&link, &link_cfg);
	boot_step(BOOT_P_LINK, 0);
	boot_step(BOOT_P_CLOCK, clock_init());   /* the first Povodok's timer is the set's grid */
	boot_step(BOOT_P_USB, usb_init());       /* up when the stack sees VBUS: on the cable, at once */
	boot_step(BOOT_P_NET, phone_net_init()); /* the lead's network with DHCP for the phone; the
						  * Wi-Fi kept */
	boot_step(BOOT_P_BLE, ble_prov_init());  /* the network's name and password, the service
						  * mode */
	strelka_mgmt_zephyr_init(&ops, NULL);
	mgmt_callback_register(&reset_hook);     /* MCUmgr's restart into the recovery, checked */
	rc = smp_tcp_init();             /* the phone's side: port 1337 */
	if (rc == 0) {
		rc = smp_link_povodok_init(&link);   /* their frames over ESB, and 1401 */
	}
	boot_step(BOOT_P_SMP, rc);
	rc = live_udp_init();            /* the live view to the phone, from povodok_period_done */
	if (magnet_init(on_magnet) && rc == 0) {
		rc = -ENODEV;
	}
	boot_step(BOOT_P_LIVE, rc);
	/* the link's thread, the radio's: after the clock, SMP over ESB and the live view, which it
	 * calls in */
	rc = link_povodok_start(&link, unit_table_get(store.table, UT_FULL) != 0);
	if (rc) {
		LOG_ERR("the link: %d", rc);
	}
	light_set(standing_light());
	/* the watchdog last, after the start */
	wdt_ch = wdt_install_timeout(wdt, &wdt_cfg);
	rc = wdt_ch < 0 ? wdt_ch : wdt_setup(wdt, WDT_OPT_PAUSE_HALTED_BY_DBG);
	power_watchdog_taken();          /* fed by the loop from here; until now by power.c */
	boot_step(BOOT_P_WATCHDOG, rc);  /* the start's record whole, written */
	/* no test to confirm: Povodok has one image slot, a new image comes over the cable into
	 * MCUboot's serial recovery (FIRMWARE.md, The firmware's own updates) */

	/* Povodok on its cable starts as by magnet A and runs on; off the cable it goes off 5 min
	 * after the cable left, unless the cable has come back — in its service mode with no phone
	 * joined alone, never at work nor with a phone on it, a set recording not stopped by a
	 * lead pulled out (FIRMWARE.md, The PMIC): the PMIC's VBUS says. The link's periods are its
	 * own thread's (shared/link.h); what the loop does with the logic, it does under its lock */
	bool cable_seen = false;

	for (unsigned off_cable_s = 0;;) {
		static unsigned s;

		wdt_feed(wdt, wdt_ch);
		k_sleep(K_SECONDS(1));
		if (smp_tcp_joined()) {
			ble_prov_stop_soon();    /* a phone joined: the network given, the radio the set's */
		}
		link_lock();
		povodok_link_downloads(&link, smp_tcp_joined());   /* the SYNC's bit 13 */
		link_unlock();
		ble_prov_poll();
		if (go_off) {
			power_off();     /* ship mode; on the cable, idle dark until it leaves */
		}
		gauge_service();
		if (++s % 3600 == 0) {
			power_keep();        /* the gauge's state once an hour */
		}
		/* the set's channel kept as the first moves it, so that a Povodok switched on later
		 * finds the set where it went (store.h) */
		store_channel(link.cfg.channel);
		/* the 5 min count only once a cable has been seen in this run: a Povodok switched on
		 * by magnet A off the cable runs on; no PMIC answering, the development kit's case,
		 * never off by itself */
		if (pmic_vbus() || !pmic_present()) {
			cable_seen = cable_seen || pmic_present();
			off_cable_s = 0;
		} else if (cable_seen && service && !smp_tcp_joined()) {
			off_cable_s++;
		} else {
			off_cable_s = 0;
		}
		if (off_cable_s == 5 * 60 || (gauge_empty() && !pmic_vbus())) {
			boot_ending(off_cable_s == 5 * 60 ? BOOTLOG_END_ALONE : BOOTLOG_END_CELL);
			link_lock();
			op_off(NULL);
			link_unlock();
		}
		light_set(standing_light());
		boot_live((measuring ? 1u : 0u) | (service ? 2u : 0u), 0xFF);
	}
	return 0;
}
