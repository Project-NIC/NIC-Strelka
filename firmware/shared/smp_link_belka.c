/* NIC-Strelka — SMP over ESB on a Belka (smp_link_belka.h): one mutex over the fragments' state,
 * since the link's thread, MCUmgr's work queue and main's reach it; MCUmgr's answer goes out
 * whole as the next frame for the Povodok that asked, one request at a time being Povodok's
 * way. A new Belka takes the taking's fragments alone, and once 64/9 has given her the set she
 * stays on the taking's keys until its answer is out, or 3 s at most. Built against nRF Connect
 * SDK v3.4.0, not run. */
#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/net_buf.h>
#include <zephyr/mgmt/mcumgr/smp/smp.h>
#include <zephyr/mgmt/mcumgr/transport/smp.h>
#include <mgmt/mcumgr/transport/smp_internal.h>   /* smp_rx_req, as the UDP transport takes it */
#include <zephyr/logging/log.h>
#include "smp_esb.h"
#include "smp_link_belka.h"
#include "store.h"
#include "taking.h"

LOG_MODULE_REGISTER(smp_link, LOG_LEVEL_INF);

BUILD_ASSERT(CONFIG_MCUMGR_TRANSPORT_NETBUF_SIZE >= SMP_FRAME_MAX, "a whole frame in a buffer");

#define MOVE_MS 3000                     /* 64/9's answer out, or the bridge's 3 s gone */

static K_MUTEX_DEFINE(lock);
static struct smp_esb_belka esb;
static bool started;
static bool joined;                      /* in a set, its key for the fragments */
static uint32_t joined_address;
static uint8_t joined_number;
static struct smp_transport smpt;
/* the taking, a new Belka's */
static struct taking_belka taking;
static bool taking_on;
static uint64_t chip;
static bool taking_asked;                /* a request of the taking's with MCUmgr, unanswered */
static bool move_due, moved;             /* 64/9 kept: the move once its answer is out */
static int64_t move_at;

/* MCUmgr's answer: the next frame out, to the Povodok whose fragments brought the request */
static int output(struct net_buf *nb)
{
	int rc = 0;

	k_mutex_lock(&lock, K_FOREVER);
	if (joined) {
		rc = smp_esb_belka_answer(&esb, nb->data, nb->len);
	} else if (taking_on) {
		rc = taking_belka_answer(&taking, nb->data, nb->len);
		taking_asked = false;
	}
	k_mutex_unlock(&lock);
	if (rc != 0) {
		LOG_WRN("an answer of %u B not sent: over a frame", nb->len);
	}
	smp_packet_free(nb);
	return 0;
}

static uint16_t get_mtu(const struct net_buf *nb)
{
	ARG_UNUSED(nb);
	return SMP_FRAME_MAX;
}

bool smp_link_belka_tick(void)
{
	struct smp_esb_counts c;
	bool save, move = false;

	k_mutex_lock(&lock, K_FOREVER);
	/* the set as kept now: at the start, after a set file or the taking — a Belka taken over
	 * the radio once 64/9's answer is out under the taking's keys */
	if ((!started || store.set.address != joined_address || store.number != joined_number) &&
	    !(move_due && !moved && k_uptime_get() - move_at < MOVE_MS)) {
		started = true;
		move = move_due;
		move_due = moved = false;
		joined_address = store.set.address;
		joined_number = store.number;
		joined = joined_address != 0 && joined_number != 0;
		if (joined) {
			smp_esb_belka_init(&esb, store.set.key, joined_address, joined_number,
					   store.esb_loaded ? &store.esb : NULL);
		}
		taking_on = !joined;
		taking_asked = false;
		if (taking_on) {
			taking_belka_init(&taking, chip);
		}
	}
	save = joined && smp_esb_belka_to_save(&esb, &c);
	k_mutex_unlock(&lock);
	/* the counts kept before a fragment past them goes (COMMANDS.md, The frame over ESB) */
	if (save && store_esb(&c) == 0) {
		k_mutex_lock(&lock, K_FOREVER);
		smp_esb_belka_saved(&esb, &c);
		k_mutex_unlock(&lock);
	}
	return move && joined;
}

bool smp_link_belka_packet(uint8_t povodok, const uint8_t *payload, size_t len)
{
	struct net_buf *nb = NULL;
	const struct frag_rx *rx = NULL;
	int r = -1;

	k_mutex_lock(&lock, K_FOREVER);
	if (joined) {
		r = smp_esb_belka_take(&esb, povodok, payload, len);
		rx = &esb.rx;
	} else if (taking_on) {
		r = taking_belka_take(&taking, povodok, payload, len);
		rx = &taking.side.rx;
	}
	if (r == 1) {
		nb = smp_packet_alloc();
		if (nb != NULL) {
			net_buf_add_mem(nb, rx->frame, rx->len);
			taking_asked = taking_on;
		}
	}
	k_mutex_unlock(&lock);
	if (nb != NULL) {
		smp_rx_req(&smpt, nb);           /* MCUmgr's work queue answers it */
	} else if (r == 1) {
		LOG_WRN("a request from Povodok %u dropped: no buffer", povodok);
	}
	return r >= 0;
}

size_t smp_link_belka_next(uint8_t povodok, uint8_t out[ESB_PAYLOAD_MAX])
{
	size_t len = 0;

	k_mutex_lock(&lock, K_FOREVER);
	if (joined) {
		len = smp_esb_belka_next(&esb, povodok, out);
	} else if (taking_on) {
		len = taking_belka_next(&taking, out);
	}
	k_mutex_unlock(&lock);
	return len;
}

void smp_link_belka_acked(void)
{
	k_mutex_lock(&lock, K_FOREVER);
	if (joined) {
		smp_esb_belka_acked(&esb);
	} else if (taking_on) {
		bool was = taking_belka_busy(&taking);

		taking_belka_acked(&taking);
		if (was && !taking_belka_busy(&taking) && move_due) {
			moved = true;            /* 64/9's answer out whole */
		}
	}
	k_mutex_unlock(&lock);
}

void smp_link_belka_agreed(const uint8_t key[KEY_BYTES])
{
	k_mutex_lock(&lock, K_FOREVER);
	if (taking_on) {
		taking_belka_agreed(&taking, key);
	}
	k_mutex_unlock(&lock);
}

bool smp_link_belka_join_held(void)
{
	bool held;

	k_mutex_lock(&lock, K_FOREVER);
	held = taking_on && taking_asked;
	if (held) {
		move_due = true;
		moved = false;
		move_at = k_uptime_get();
	}
	k_mutex_unlock(&lock);
	return held;
}

int smp_link_belka_init(uint64_t id)
{
	chip = id;
	smpt.functions.output = output;
	smpt.functions.get_mtu = get_mtu;
	smp_link_belka_tick();
	return smp_transport_init(&smpt);
}
