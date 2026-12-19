/* NIC-Strelka — SMP over ESB on Povodok (smp_link_povodok.h). One mutex over the ESB queue, the
 * round and the download, since the link's thread, MCUmgr's work queue and the TCP thread all
 * reach them; no socket is waited on under it. The download's answers go into a ring and a thread
 * of their own sends them on port 1401, so that a socket slow for a moment holds the link up in
 * nothing: while the ring has no room for a whole frame, the round asks nothing more. Built
 * against nRF Connect SDK v3.4.0, not run. */
#include <errno.h>
#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/net/socket.h>
#include <zephyr/sys/ring_buffer.h>
#include <zephyr/logging/log.h>
#include "smp_link_povodok.h"
#include "smp_round.h"
#include "smp_tcp.h"
#include "store.h"
#include "taking.h"

LOG_MODULE_REGISTER(smp_link, LOG_LEVEL_INF);

#define RECORD_HEAD 3u                   /* her number u8, the frame's length u16 LE */
#define RING_BYTES  (4u * (SMP_FRAME_MAX + RECORD_HEAD))
#define SEND_MS     1000                 /* a phone that takes nothing for a second is let go */

static K_MUTEX_DEFINE(lock);
static struct povodok_link *link;
static struct smp_esb_povodok esb;
static struct fetch fetch;
static struct smp_round round;
static bool joined;                      /* in a set: its key for the fragments */
static uint8_t table_copy[4096];         /* the set's table as the round sends it */
static bool taken[SMP_ROUND_B], mine[SMP_ROUND_B];
static uint8_t fails;                    /* ESB's give-ups in a row this exchange */
static struct taking_povodok taking;     /* a new Belka given the set over the radio */

static void taking_period(void);

RING_BUF_DECLARE(ring, RING_BYTES);
static K_SEM_DEFINE(ring_sem, 0, 1);
static K_THREAD_STACK_DEFINE(stack, 2048);
static struct k_thread thread;

/* ---- the round's outlets ------------------------------------------------------------------ */

/* an answer for a port's connection, handed to smp_tcp once the mutex is let go: the TCP thread
 * holds its own while it calls the bridge, which takes this one */
static struct {
	bool due;
	uint8_t belka;
	uint32_t token;
	const uint8_t *frame;            /* in the ESB queue's rx until the next exchange */
	size_t len;
} answer;

static void on_bridged(void *ctx, uint8_t belka, uint32_t token, const uint8_t *frame, size_t len)
{
	ARG_UNUSED(ctx);
	answer.due = true;
	answer.belka = belka;
	answer.token = token;
	answer.frame = frame;
	answer.len = len;
}

/* a record for port 1401 into the ring, under the mutex; the round asked it only with room */
static void on_download(void *ctx, uint8_t belka, const uint8_t *frame, size_t len)
{
	uint8_t head[RECORD_HEAD] = { belka, (uint8_t)len, (uint8_t)(len >> 8) };

	ARG_UNUSED(ctx);
	if (ring_buf_space_get(&ring) < RECORD_HEAD + len) {
		LOG_WRN("port 1401: the ring full, a frame of Belka %u dropped", belka);
		return;
	}
	ring_buf_put(&ring, head, RECORD_HEAD);
	if (len) {
		ring_buf_put(&ring, frame, (uint32_t)len);
	}
	k_sem_give(&ring_sem);
}

static void on_admit(void *ctx, uint8_t belka, uint64_t chip)
{
	ARG_UNUSED(ctx);
	povodok_link_take(link, belka, chip);    /* the link's thread: the link's own */
	LOG_INF("Belka %u admitted: her 64/0 under the set's key", belka);
}

/* ---- the bridge from 64/27 (smp_tcp.h) ------------------------------------------------------ */

static int bridge(uint8_t belka, uint32_t token, const uint8_t *frame, size_t len)
{
	int rc = -1;

	k_mutex_lock(&lock, K_FOREVER);
	if (joined && belka <= STRELKA_BELKAS_MAX && link->belka[belka].taken) {
		rc = smp_esb_povodok_queue(&esb, belka, token, frame, len, link->period);
	}
	k_mutex_unlock(&lock);
	return rc;
}

/* ---- the application's --------------------------------------------------------------------- */

static void taken_now(void)
{
	for (unsigned k = 1; k < SMP_ROUND_B; k++) {
		taken[k] = link->belka[k].taken;
		mine[k] = povodok_link_esb_povodok(link, (uint8_t)k) == store.number;
	}
}

void smp_link_povodok_session(const struct strelka_session *s)
{
	k_mutex_lock(&lock, K_FOREVER);
	taken_now();
	smp_round_session(&round, s, taken);
	k_mutex_unlock(&lock);
}

void smp_link_povodok_table(const uint8_t *table, uint32_t len)
{
	k_mutex_lock(&lock, K_FOREVER);
	if (len <= sizeof(table_copy)) {
		memcpy(table_copy, table, len);
		taken_now();
		smp_round_table(&round, table_copy, len, taken);
	}
	k_mutex_unlock(&lock);
}

int smp_link_povodok_fetch(uint16_t s, const uint8_t *belkas, const uint32_t *from,
			   const uint8_t *part, unsigned n)
{
	int rc = 0;

	k_mutex_lock(&lock, K_FOREVER);
	if (fetch.on && !fetch_done(&fetch)) {
		rc = -EBUSY;
	} else {
		ring_buf_reset(&ring);           /* nothing of the last one left to send */
		fetch_begin(&fetch, s, belkas, from, part, n);
		smp_round_download(&round);
	}
	k_mutex_unlock(&lock);
	return rc;
}

bool smp_link_povodok_fetching(void)
{
	bool on;

	k_mutex_lock(&lock, K_FOREVER);
	on = fetch.on && !fetch_done(&fetch);
	k_mutex_unlock(&lock);
	return on;
}

bool smp_link_povodok_rc(uint8_t belka, uint8_t *rc)
{
	bool known;

	k_mutex_lock(&lock, K_FOREVER);
	known = smp_round_rc(&round, belka, rc);
	k_mutex_unlock(&lock);
	return known;
}

/* ---- the link's ---------------------------------------------------------------------------- */

/* the next request of Povodok's own queued, while the ring has room for a whole frame */
static void step(void)
{
	if (joined && ring_buf_space_get(&ring) >= SMP_FRAME_MAX + RECORD_HEAD) {
		smp_round_step(&round, mine, link->period);
	}
}

void smp_link_povodok_period(void)
{
	uint8_t heard[STRELKA_BELKAS_MAX];
	unsigned n;
	struct smp_esb_counts c;
	bool save;

	k_mutex_lock(&lock, K_FOREVER);
	taking_period();
	taken_now();
	n = povodok_link_unknown(link, heard);
	smp_round_heard(&round, heard, n);
	step();
	povodok_link_awake(link, joined && smp_round_waiting(&round, mine));
	save = joined && smp_esb_povodok_to_save(&esb, &c);
	k_mutex_unlock(&lock);
	/* the counts kept before a fragment past them goes (COMMANDS.md, The frame over ESB) */
	if (save && store_esb(&c) == 0) {
		k_mutex_lock(&lock, K_FOREVER);
		smp_esb_povodok_saved(&esb, &c);
		k_mutex_unlock(&lock);
	}
}

uint8_t smp_link_povodok_peer(void)
{
	uint8_t k;

	k_mutex_lock(&lock, K_FOREVER);
	if (joined && esb.qn == 0) {
		step();                          /* the next at once */
	}
	k = joined ? smp_esb_povodok_peer(&esb, link->period) : 0;
	k_mutex_unlock(&lock);
	return k;
}

size_t smp_link_povodok_next(uint8_t out[ESB_PAYLOAD_MAX])
{
	size_t len;

	k_mutex_lock(&lock, K_FOREVER);
	len = joined ? smp_esb_povodok_next(&esb, out) : 0;
	k_mutex_unlock(&lock);
	return len;
}

void smp_link_povodok_acked(void)
{
	k_mutex_lock(&lock, K_FOREVER);
	fails = 0;
	smp_esb_povodok_acked(&esb);
	povodok_link_traffic(link);
	k_mutex_unlock(&lock);
}

void smp_link_povodok_failed(void)
{
	k_mutex_lock(&lock, K_FOREVER);
	/* she not on this channel: let go while none of the exchange has reached her and she has
	 * never answered this Povodok; else the packet goes again (smp_esb.h) */
	if (esb.qn && !smp_esb_povodok_reached(&esb) && !fetch_here(&fetch, esb.q[0].to)) {
		smp_esb_povodok_failed(&esb);
	}
	k_mutex_unlock(&lock);
}

void smp_link_povodok_packet(uint8_t belka, const uint8_t *payload, size_t len)
{
	const uint8_t *frame;
	size_t frame_len;
	uint32_t token;

	int r = -1;

	k_mutex_lock(&lock, K_FOREVER);
	answer.due = false;
	if (joined) {
		r = smp_esb_povodok_take(&esb, belka, payload, len, &frame, &frame_len, &token);
	}
	if (r >= 0) {
		povodok_link_traffic(link);
	}
	if (r == 1) {
		smp_round_answer(&round, belka, token, frame, frame_len);
	}
	k_mutex_unlock(&lock);
	/* the link's thread alone begins the next exchange: the frame stands until then */
	if (answer.due) {
		smp_tcp_from_belka(answer.belka, answer.token, answer.frame, answer.len);
	}
}

/* ---- the taking over the radio (taking.h) ------------------------------------------------- */

static bool taking_runs(void)
{
	return taking.state == TAKING_KEY || taking.state == TAKING_JOIN;
}

int smp_link_povodok_take(uint64_t chip, uint8_t n)
{
	int rc = 0;

	k_mutex_lock(&lock, K_FOREVER);
	if (!joined) {
		rc = -ENOENT;                    /* no set to give */
	} else if (taking_runs()) {
		rc = -EBUSY;
	} else if (taking_povodok_begin(&taking, chip, n, store.number, store.set.address,
					store.set.key, link->cfg.channel, link->period)) {
		rc = -EIO;
	} else {
		povodok_link_taking(link, true);
	}
	k_mutex_unlock(&lock);
	return rc;
}

/* each period, under the mutex: a taking ended, the Belka taken with her chip, or let go */
static void taking_period(void)
{
	uint8_t st;

	if (!link->taking) {
		return;
	}
	st = taking_povodok_state(&taking, link->period);
	if (st == TAKING_KEY || st == TAKING_JOIN) {
		return;
	}
	povodok_link_taking(link, false);
	if (st == TAKING_DONE) {
		povodok_link_take(link, taking.n, taking.chip);
		smp_round_taken(&round, taking.n);
		LOG_INF("Belka %u taken over the radio, chip %016llx", taking.n,
			(unsigned long long)taking.chip);
	} else {
		LOG_WRN("the taking of chip %016llx failed", (unsigned long long)taking.chip);
	}
}

uint32_t smp_link_povodok_taking_address(void)
{
	uint32_t a;

	k_mutex_lock(&lock, K_FOREVER);
	a = (uint32_t)taking.chip;
	k_mutex_unlock(&lock);
	return a;
}

size_t smp_link_povodok_taking_next(uint8_t out[ESB_PAYLOAD_MAX])
{
	size_t len;

	k_mutex_lock(&lock, K_FOREVER);
	len = taking_povodok_next(&taking, out);
	k_mutex_unlock(&lock);
	return len;
}

void smp_link_povodok_taking_acked(void)
{
	k_mutex_lock(&lock, K_FOREVER);
	taking_povodok_acked(&taking);
	k_mutex_unlock(&lock);
}

void smp_link_povodok_taking_packet(const uint8_t *payload, size_t len)
{
	k_mutex_lock(&lock, K_FOREVER);
	(void)taking_povodok_take(&taking, payload, len, link->period);
	k_mutex_unlock(&lock);
}

/* ---- port 1401 ----------------------------------------------------------------------------- */

static bool send_all(int sock, const uint8_t *data, size_t len)
{
	int64_t until = k_uptime_get() + SEND_MS;

	while (len) {
		ssize_t n = zsock_send(sock, data, len, ZSOCK_MSG_DONTWAIT);

		if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
			if (k_uptime_get() >= until) {
				return false;
			}
			k_sleep(K_MSEC(10));
			continue;
		}
		if (n <= 0) {
			return false;
		}
		data += n;
		len -= (size_t)n;
	}
	return true;
}

/* one connection, the phone's: a newer from it replaces the older; any other address refused */
static void thread_fn(void *a, void *b, void *c)
{
	static uint8_t buf[SMP_FRAME_MAX + RECORD_HEAD];
	struct net_sockaddr_in addr = { .sin_family = NET_AF_INET,
					.sin_port = net_htons(SMP_LINK_DOWNLOAD_PORT) };
	int listener = zsock_socket(NET_AF_INET, NET_SOCK_STREAM, NET_IPPROTO_TCP);
	int conn = -1;

	ARG_UNUSED(a);
	ARG_UNUSED(b);
	ARG_UNUSED(c);
	if (listener < 0 || zsock_bind(listener, (struct net_sockaddr *)&addr, sizeof(addr)) < 0 ||
	    zsock_listen(listener, 1) < 0) {
		LOG_ERR("port 1401 not opened (%d)", errno);
		return;
	}
	for (;;) {
		struct zsock_pollfd fd = { .fd = listener, .events = ZSOCK_POLLIN };
		uint32_t n;

		if (zsock_poll(&fd, 1, 0) > 0) {
			struct net_sockaddr_in peer, phone;
			net_socklen_t peer_len = sizeof(peer);
			int s = zsock_accept(listener, (struct net_sockaddr *)&peer, &peer_len);

			if (s >= 0 && smp_tcp_phone_address(&phone) &&
			    peer.sin_addr.s_addr == phone.sin_addr.s_addr) {
				if (conn >= 0) {
					zsock_close(conn);
				}
				conn = s;
			} else if (s >= 0) {
				zsock_close(s);          /* not the phone that passed the lock */
			}
		}
		(void)k_sem_take(&ring_sem, K_MSEC(100));
		k_mutex_lock(&lock, K_FOREVER);
		n = ring_buf_get(&ring, buf, sizeof(buf));
		k_mutex_unlock(&lock);
		if (n && conn >= 0 && !send_all(conn, buf, n)) {
			zsock_close(conn);           /* the phone takes nothing: let go */
			conn = -1;
		}
	}
}

int smp_link_povodok_init(struct povodok_link *l)
{
	const struct smp_round_cb cb = { .bridged = on_bridged, .download = on_download,
					 .admit = on_admit };

	link = l;
	joined = store.set.address != 0;
	if (joined) {
		smp_esb_povodok_init(&esb, store.set.key, store.set.address, store.number,
				     store.esb_loaded ? &store.esb : NULL);
	}
	smp_round_init(&round, &esb, &fetch, store.number == 0, &cb);
	smp_tcp_set_bridge(bridge);
	k_thread_create(&thread, stack, K_THREAD_STACK_SIZEOF(stack), thread_fn, NULL, NULL, NULL,
			K_PRIO_PREEMPT(9), 0, K_NO_WAIT);
	k_thread_name_set(&thread, "port_1401");
	return 0;
}
