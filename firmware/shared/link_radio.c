/* NIC-Strelka — the link's radio (shared/link_radio.h). Built against nRF Connect SDK v3.4.0, not
 * run: the kit decides it. */
#include <errno.h>
#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/irq.h>
#include <zephyr/sys/atomic.h>
#include <zephyr/logging/log.h>
#include <hal/nrf_radio.h>
#include <helpers/nrfx_gppi.h>
#include <esb.h>
#include "clock.h"
#include "link.h"
#include "link_radio.h"

LOG_MODULE_REGISTER(link_radio, LOG_LEVEL_INF);

#define PLAN_N        16u                 /* a power of two */
#define ARM_MIN_TICKS LINK_TICKS(3)       /* a compare set this far ahead at least */
#define STUCK_TICKS   LINK_TICKS(2000)    /* an action's end this far past: the radio reset */
#define RADIO_IRQ     RADIO_0_IRQn
#define RADIO_PRIO    CONFIG_ESB_RADIO_IRQ_PRIORITY
#define CRC_POLY      0x00065Bu           /* Bluetooth LE's, x^24 + x^10 + x^9 + x^6 + x^4 + x^3 +
					   * x + 1 */
#define CRC_INIT      0x555555u
#define WHITE_POLY    0x0089u             /* x^7 + x^4 + 1, the register's reset value */
#define RX_INTS       (NRF_RADIO_INT_READY_MASK | NRF_RADIO_INT_END_MASK | \
		       NRF_RADIO_INT_DISABLED_MASK)

K_MUTEX_DEFINE(link_mutex);

void link_lock(void)
{
	k_mutex_lock(&link_mutex, K_FOREVER);
}

void link_unlock(void)
{
	k_mutex_unlock(&link_mutex);
}

static uint32_t n_lock;

bool link_lock_try(void)
{
	if (k_mutex_lock(&link_mutex, K_USEC(LINK_LOCK_US))) {
		n_lock++;
		return false;
	}
	return true;
}

uint32_t link_lock_missed(void)
{
	return n_lock;
}

/* the plan: [head] the action armed or in the radio, [armed] the next one, its compare set */
static struct link_act plan[PLAN_N];
static volatile uint32_t head, tail;
static volatile bool running, started;
static volatile bool next_armed;
static volatile uint32_t next_at;           /* the next one's index */
static volatile uint64_t last_end;
static struct strelka_packet rx_buf;
static struct link_rx rx_tmp;
K_MSGQ_DEFINE(rxq, sizeof(struct link_rx), 12, 8);
/* the radio domain's channels of the three routes */
static nrfx_gppi_handle_t h_start, h_end, h_capture;
static uint8_t ch_start, ch_end, ch_capture;
static nrf_radio_txpower_t power;
static int8_t power_dbm;
static int32_t rssi_sum;
static uint8_t rssi_n;
static volatile int8_t noise;
static volatile uint8_t noise_ch;
static volatile bool noise_new;
static uint8_t reg_channel = 0xFF;          /* what the registers hold now */
static uint32_t reg_address;
static bool reg_known;
static uint32_t n_late, n_crc, n_full, n_stuck;
static bool on_esb;

static struct link_act *at_index(uint32_t i)
{
	return &plan[i % PLAN_N];
}

/* the next action's registers, the radio disabled: the channel and its whitening, the address,
 * the packet's pointer, the shorts, and a window's end */
static void preload(const struct link_act *a)
{
	if (!reg_known || a->channel != reg_channel) {
		nrf_radio_frequency_set(NRF_RADIO, (uint16_t)STRELKA_CHANNEL_MHZ(a->channel));
		nrf_radio_datawhiteiv_set(NRF_RADIO, (uint16_t)(0x40u | a->channel));
		reg_channel = a->channel;
	}
	if (!reg_known || a->address != reg_address) {
		nrf_radio_base0_set(NRF_RADIO, a->address << 8);
		nrf_radio_prefix0_set(NRF_RADIO, a->address >> 24);
		reg_address = a->address;
	}
	reg_known = true;
	if (a->kind == LINK_TX) {
		nrf_radio_packetptr_set(NRF_RADIO, a->tx);
		nrf_radio_shorts_set(NRF_RADIO, NRF_RADIO_SHORT_READY_START_MASK |
						NRF_RADIO_SHORT_PHYEND_DISABLE_MASK);
		nrf_radio_subscribe_clear(NRF_RADIO, NRF_RADIO_TASK_DISABLE);
	} else {
		nrf_radio_packetptr_set(NRF_RADIO, &rx_buf);
		nrf_radio_shorts_set(NRF_RADIO, NRF_RADIO_SHORT_READY_START_MASK |
						(a->kind == LINK_RX ?
						 NRF_RADIO_SHORT_ADDRESS_RSSISTART_MASK : 0));
		clock_radio_at(true, a->end);
		nrf_radio_subscribe_set(NRF_RADIO, NRF_RADIO_TASK_DISABLE, ch_end);
	}
}

/* COMPARE[2] at the action's instant on TXEN or RXEN; false when it is too near or past */
static bool arm_start(const struct link_act *a)
{
	if ((int64_t)(a->at - clock_now()) < (int64_t)ARM_MIN_TICKS) {
		return false;
	}
	if (a->kind == LINK_TX) {
		nrf_radio_subscribe_clear(NRF_RADIO, NRF_RADIO_TASK_RXEN);
		nrf_radio_subscribe_set(NRF_RADIO, NRF_RADIO_TASK_TXEN, ch_start);
	} else {
		nrf_radio_subscribe_clear(NRF_RADIO, NRF_RADIO_TASK_TXEN);
		nrf_radio_subscribe_set(NRF_RADIO, NRF_RADIO_TASK_RXEN, ch_start);
	}
	clock_radio_at(false, a->at);
	return true;
}

/* the radio idle: the head's action set up and armed, those too late let go */
static void start_head(void)
{
	running = false;
	while (head != tail) {
		struct link_act *a = at_index(head);

		preload(a);
		if (arm_start(a)) {
			running = true;
			started = false;
			next_armed = false;
			return;
		}
		n_late++;
		head++;
	}
}

/* the current action enabled: the next one's compare armed, the radio's own registers waiting */
static void arm_next(void)
{
	while (!next_armed && head + 1u != tail) {
		uint32_t i = (int32_t)(next_at - head) > 0 ? next_at : head + 1u;

		if (i == tail) {
			return;
		}
		if (arm_start(at_index(i))) {
			next_armed = true;
			next_at = i;
			return;
		}
		n_late++;
		next_at = i + 1u;
	}
}

/* the noise, the receiver ready: the nRF54L has no RSSIEND, its sample read at once after
 * RSSISTART once the receiver has settled, as Nordic's 802.15.4 driver does (nrf_802154_trx.c,
 * RSSI_SETTLE_TIME_US); LINK_MEASURE_SAMPLES of them LINK_MEASURE_GAP_US apart, in the interrupt,
 * their mean taken at the window's end */
static void measure(void)
{
	k_busy_wait(LINK_RSSI_SETTLE_US);
	rssi_sum = 0;
	for (rssi_n = 0; rssi_n < LINK_MEASURE_SAMPLES; rssi_n++) {
		nrf_radio_task_trigger(NRF_RADIO, NRF_RADIO_TASK_RSSISTART);
		k_busy_wait(LINK_MEASURE_GAP_US);
		rssi_sum += nrf_radio_rssi_sample_get(NRF_RADIO);
	}
}

static void on_ready(void)
{
	struct link_act *a = at_index(head);

	started = true;
	nrf_radio_subscribe_clear(NRF_RADIO, NRF_RADIO_TASK_TXEN);
	nrf_radio_subscribe_clear(NRF_RADIO, NRF_RADIO_TASK_RXEN);
	if (a->kind == LINK_MEASURE) {
		measure();
	}
	next_at = head + 1u;
	arm_next();
}

static void on_end(void)
{
	struct link_act *a = at_index(head);

	if (!running || a->kind != LINK_RX) {
		return;
	}
	if (nrf_radio_crc_status_check(NRF_RADIO)) {
		rx_tmp.end = clock_last_sync_end();
		rx_tmp.rssi = (int8_t)-(int)nrf_radio_rssi_sample_get(NRF_RADIO);
		rx_tmp.channel = a->channel;
		rx_tmp.len = (uint16_t)(3u + rx_buf.length);
		memcpy(&rx_tmp.p, &rx_buf, rx_tmp.len);
		if (k_msgq_put(&rxq, &rx_tmp, K_NO_WAIT)) {
			n_full++;
		}
	} else {
		n_crc++;
	}
	nrf_radio_task_trigger(NRF_RADIO, NRF_RADIO_TASK_START);   /* on listening */
}

static void on_disabled(void)
{
	struct link_act *a = at_index(head);

	nrf_radio_subscribe_clear(NRF_RADIO, NRF_RADIO_TASK_DISABLE);
	if (!running || !started) {
		return;                  /* a DISABLE of the reset's, or a window's end unarmed */
	}
	if (a->kind == LINK_MEASURE && rssi_n) {
		noise = (int8_t)-(rssi_sum / rssi_n);
		noise_ch = a->channel;
		noise_new = true;
	}
	if (next_armed) {
		head = next_at;
		preload(at_index(head));
		started = false;
		next_armed = false;
	} else {
		head = (int32_t)(next_at - head) > 0 ? next_at : head + 1u;
		start_head();
	}
}

static void radio_isr(const void *arg)
{
	ARG_UNUSED(arg);
	if (nrf_radio_event_check(NRF_RADIO, NRF_RADIO_EVENT_READY)) {
		nrf_radio_event_clear(NRF_RADIO, NRF_RADIO_EVENT_READY);
		on_ready();
	}
	if (nrf_radio_event_check(NRF_RADIO, NRF_RADIO_EVENT_END)) {
		nrf_radio_event_clear(NRF_RADIO, NRF_RADIO_EVENT_END);
		on_end();
	}
	if (nrf_radio_event_check(NRF_RADIO, NRF_RADIO_EVENT_DISABLED)) {
		nrf_radio_event_clear(NRF_RADIO, NRF_RADIO_EVENT_DISABLED);
		on_disabled();
	}
}

/* the frame's packet, its CRC and whitening, the power, the END's route to the capture, and the
 * radio's interrupt on the frame's handler: at the start and after every ESB turn */
static void frame_take_radio(void)
{
	nrf_radio_packet_conf_t c = {
		.lflen = 8, .s0len = 1, .s1len = 8, .s1incl = true,
		.plen = NRF_RADIO_PREAMBLE_LENGTH_16BIT, .crcinc = false,
		.maxlen = 255, .statlen = 0, .balen = 3, .big_endian = false, .whiteen = true,
	};

	nrf_radio_mode_set(NRF_RADIO, NRF_RADIO_MODE_BLE_2MBIT);
	nrf_radio_fast_ramp_up_enable_set(NRF_RADIO, true);
	nrf_radio_txpower_set(NRF_RADIO, power);
	nrf_radio_packet_configure(NRF_RADIO, &c);
	nrf_radio_crc_configure(NRF_RADIO, 3, NRF_RADIO_CRC_ADDR_SKIP, CRC_POLY);
	nrf_radio_crcinit_set(NRF_RADIO, CRC_INIT);
#if NRF_RADIO_HAS_DATAWHITE
	nrf_radio_datawhite_poly_set(NRF_RADIO, WHITE_POLY);
#endif
	nrf_radio_txaddress_set(NRF_RADIO, 0);
	nrf_radio_rxaddresses_set(NRF_RADIO, 1);
	nrf_radio_shorts_set(NRF_RADIO, 0);
	nrf_radio_subscribe_clear(NRF_RADIO, NRF_RADIO_TASK_TXEN);
	nrf_radio_subscribe_clear(NRF_RADIO, NRF_RADIO_TASK_RXEN);
	nrf_radio_subscribe_clear(NRF_RADIO, NRF_RADIO_TASK_DISABLE);
	nrf_radio_publish_set(NRF_RADIO, NRF_RADIO_EVENT_END, ch_capture);
	nrf_radio_event_clear(NRF_RADIO, NRF_RADIO_EVENT_READY);
	nrf_radio_event_clear(NRF_RADIO, NRF_RADIO_EVENT_END);
	nrf_radio_event_clear(NRF_RADIO, NRF_RADIO_EVENT_DISABLED);
	nrf_radio_int_disable(NRF_RADIO, 0xFFFFFFFFu);
	nrf_radio_int_enable(NRF_RADIO, RX_INTS);
	reg_known = false;
	irq_connect_dynamic(RADIO_IRQ, RADIO_PRIO, radio_isr, NULL, 0);
	irq_enable(RADIO_IRQ);
}

/* the radio left clean for ESB: the frame's interrupt, shorts, routes and subscriptions off */
static void frame_leave_radio(void)
{
	link_radio_reset();
	irq_disable(RADIO_IRQ);
	nrf_radio_int_disable(NRF_RADIO, 0xFFFFFFFFu);
	nrf_radio_shorts_set(NRF_RADIO, 0);
	nrf_radio_publish_clear(NRF_RADIO, NRF_RADIO_EVENT_END);
	nrf_radio_subscribe_clear(NRF_RADIO, NRF_RADIO_TASK_TXEN);
	nrf_radio_subscribe_clear(NRF_RADIO, NRF_RADIO_TASK_RXEN);
	nrf_radio_subscribe_clear(NRF_RADIO, NRF_RADIO_TASK_DISABLE);
}

static int route(uint32_t eep, uint32_t tep, nrfx_gppi_handle_t *h, uint8_t *ch)
{
	int rc = nrfx_gppi_conn_alloc(eep, tep, h);

	if (rc) {
		return rc;
	}
	rc = nrfx_gppi_domain_channel_get(*h, nrfx_gppi_domain_id_get((uint32_t)NRF_RADIO));
	if (rc < 0) {
		return rc;
	}
	*ch = (uint8_t)rc;
	nrfx_gppi_conn_enable(*h);
	return 0;
}

int link_radio_init(bool full)
{
	int rc;

	power_dbm = full ? 8 : 5;
	power = full ? RADIO_TXPOWER_TXPOWER_Pos8dBm : RADIO_TXPOWER_TXPOWER_Pos5dBm;
	/* COMPARE[2] to TXEN, RXEN subscribed to the same channel in its place; COMPARE[5] to
	 * DISABLE; END to CAPTURE[1]: each subscription set by the action that needs it */
	rc = route(clock_radio_event(false),
		   nrf_radio_task_address_get(NRF_RADIO, NRF_RADIO_TASK_TXEN), &h_start, &ch_start);
	if (rc == 0) {
		rc = route(clock_radio_event(true),
			   nrf_radio_task_address_get(NRF_RADIO, NRF_RADIO_TASK_DISABLE), &h_end,
			   &ch_end);
	}
	if (rc == 0) {
		rc = route(nrf_radio_event_address_get(NRF_RADIO, NRF_RADIO_EVENT_END),
			   clock_sync_capture_task(), &h_capture, &ch_capture);
	}
	if (rc) {
		LOG_ERR("the radio's routes not made: %d", rc);
		return rc;
	}
	frame_take_radio();
	return 0;
}

void link_radio_push(const struct link_act *a)
{
	unsigned int key = irq_lock();

	if (tail - head >= PLAN_N) {
		n_late++;                        /* the plan full: the action let go */
		irq_unlock(key);
		return;
	}
	*at_index(tail) = *a;
	tail++;
	last_end = a->end;
	if (!on_esb) {
		if (!running) {
			start_head();
		} else if (started) {
			arm_next();
		}
	}
	irq_unlock(key);
}

void link_radio_cut(uint64_t end)
{
	unsigned int key = irq_lock();
	struct link_act *a = at_index(head);

	if (running && a->kind != LINK_TX && (int64_t)(end - a->end) < 0 &&
	    (int64_t)(end - clock_now()) > (int64_t)ARM_MIN_TICKS) {
		a->end = end;
		clock_radio_at(true, end);
	}
	irq_unlock(key);
}

uint64_t link_radio_last_end(void)
{
	return head == tail ? 0 : last_end;
}

bool link_radio_get(struct link_rx *rx, uint64_t until)
{
	int64_t left = (int64_t)(until - clock_now());

	if (left <= 0) {
		return k_msgq_get(&rxq, rx, K_NO_WAIT) == 0;
	}
	return k_msgq_get(&rxq, rx, K_USEC(left / 16)) == 0;
}

bool link_radio_noise(int8_t *dbm, uint8_t *channel)
{
	unsigned int key = irq_lock();
	bool got = noise_new;

	*dbm = noise;
	*channel = noise_ch;
	noise_new = false;
	irq_unlock(key);
	return got;
}

void link_radio_reset(void)
{
	unsigned int key = irq_lock();

	nrf_radio_subscribe_clear(NRF_RADIO, NRF_RADIO_TASK_TXEN);
	nrf_radio_subscribe_clear(NRF_RADIO, NRF_RADIO_TASK_RXEN);
	nrf_radio_subscribe_clear(NRF_RADIO, NRF_RADIO_TASK_DISABLE);
	running = false;
	started = false;
	next_armed = false;
	head = tail;
	nrf_radio_shorts_set(NRF_RADIO, 0);
	nrf_radio_task_trigger(NRF_RADIO, NRF_RADIO_TASK_DISABLE);
	irq_unlock(key);
	while (nrf_radio_state_get(NRF_RADIO) != NRF_RADIO_STATE_DISABLED) {
		k_busy_wait(1);
	}
	k_msgq_purge(&rxq);
}

void link_radio_check(void)
{
	unsigned int key = irq_lock();
	struct link_act *a = at_index(head);
	bool stuck = running && (int64_t)(clock_now() - a->end) > (int64_t)STUCK_TICKS;

	irq_unlock(key);
	if (stuck) {
		n_stuck++;
		LOG_WRN("the radio reset: an action's end long past");
		link_radio_reset();
	}
}

void link_radio_late(void)
{
	n_late++;
}

void link_radio_stats(uint32_t *late, uint32_t *crc, uint32_t *rx_full, uint32_t *stuck)
{
	*late = n_late;
	*crc = n_crc;
	*rx_full = n_full;
	*stuck = n_stuck;
}

/* ---- ESB's turns ----------------------------------------------------------------------------- */

static atomic_t esb_events;
static K_SEM_DEFINE(esb_sem, 0, 1);

static void on_esb_event(const struct esb_evt *e)
{
	atomic_or(&esb_events, BIT(e->evt_id));
	k_sem_give(&esb_sem);
}

static int esb_address_set(uint32_t address)
{
	uint8_t base[4] = { (uint8_t)address, (uint8_t)(address >> 8), (uint8_t)(address >> 16), 0 };
	uint8_t prefix = (uint8_t)(address >> 24);
	int rc = esb_set_base_address_0(base);

	return rc ? rc : esb_set_prefixes(&prefix, 1);
}

int link_esb_begin(bool ptx, uint8_t channel, uint32_t address)
{
	struct esb_config cfg = ESB_DEFAULT_CONFIG;
	int rc;

	frame_leave_radio();             /* step 1 */
	on_esb = true;
	cfg.mode = ptx ? ESB_MODE_PTX : ESB_MODE_PRX;
	cfg.event_handler = on_esb_event;
	cfg.bitrate = ESB_BITRATE_2MBPS;
	cfg.tx_output_power = power_dbm;
	cfg.retransmit_delay = LINK_ESB_RETRANSMIT_DELAY_US;
	cfg.selective_auto_ack = false;
	atomic_clear(&esb_events);
	rc = esb_init(&cfg);             /* step 2: ESB's defaults into the radio, then ours */
	if (rc == 0) {
		rc = esb_set_address_length(4);
	}
	if (rc == 0) {
		rc = esb_address_set(address);
	}
	if (rc == 0) {
		rc = esb_set_rf_channel(LINK_ESB_CHANNEL(channel));
	}
	if (rc == 0) {
		rc = esb_set_tx_power(power_dbm);
	}
	if (rc) {
		LOG_ERR("ESB not begun: %d", rc);
		link_esb_end();
	}
	return rc;
}

int link_esb_address(uint32_t address)
{
	return esb_address_set(address);  /* ESB idle, else -EBUSY */
}

void link_esb_end(void)
{
	(void)esb_stop_rx();             /* the PRX's; the PTX's -EPERM */
	esb_disable();                   /* step 5 */
	on_esb = false;
	frame_take_radio();
	link_radio_reset();
}

uint32_t link_esb_wait(uint64_t until)
{
	int64_t left = (int64_t)(until - clock_now());

	if (left > 0) {
		(void)k_sem_take(&esb_sem, K_USEC(left / 16));
	}
	return (uint32_t)atomic_clear(&esb_events);
}
