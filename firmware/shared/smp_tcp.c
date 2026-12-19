/* NIC-Strelka — SMP over TCP on Povodok: a transport of MCUmgr's for Povodok's own frames, a
 * unit's in 64/27 bridged to the link, the lock on the connection (smp_tcp.h). One phone at a
 * time: a second connection while it stands is refused. One thread polls the listening socket and
 * the phone's connection; a whole frame of Povodok's own goes to MCUmgr in a net_buf whose user
 * data names the connection and its generation, and MCUmgr's answer comes back through `output`
 * — one such request in flight, the stream read no further until its answer has gone, so that a
 * frame pipelined behind the lock's own is judged after it. A unit's frame is judged as it is
 * read and queued, 16 kB, the units asked one at a time and the stream read on meanwhile. The
 * phone silent for 3 s while Povodok owes it no answer is let go: it reads 64/14 once a second
 * when it has nothing else to ask. The table is under one mutex, since the TCP thread, MCUmgr's
 * work queue and the link's thread all reach it; no send waits under it — a socket that will not
 * take the bytes within its time is closed. Built against nRF Connect SDK v3.4.0, not run on
 * hardware. */
#include <errno.h>
#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/net/socket.h>
#include <zephyr/net_buf.h>
#include <zephyr/mgmt/mcumgr/mgmt/mgmt.h>
#include <zephyr/mgmt/mcumgr/smp/smp.h>
#include <zephyr/mgmt/mcumgr/transport/smp.h>
#include <mgmt/mcumgr/transport/smp_internal.h>   /* smp_rx_req, as the UDP transport takes it */
#include <zephyr/logging/log.h>
#include "smp.h"
#include "smp_tcp.h"
#include "strelka_mgmt.h"
#include "strelka_mgmt_zephyr.h"

LOG_MODULE_REGISTER(smp_tcp, LOG_LEVEL_INF);

#define CONNS      1                      /* the phone, one at a time */
#define BACKLOG    2
#define SEND_MS    1000                   /* an answer's time to go: a peer slower is dropped */
#define QUIET_MS   3000                   /* the phone this long without a frame, owed no answer,
					   * is let go: its live view stops, its connection closed;
					   * it reads 64/14 once a second (COMMANDS.md) */
#define LOCK_MS    5000                   /* a connection that has not passed the lock by then is
					   * let go, so that no stranger holds the one place */
#define QUEUE_BYTES 16384                 /* the units' frames waiting, 64/27's whole */
#define ROOM_TO_READ (2u * SMP_UNIT_FRAME_MAX + 512u)  /* what one read can complete */
#define HELD_BYTES 48                     /* a wrong MAC's answer, held for its delay */

struct conn {
	int sock;                         /* -1 free */
	uint16_t gen;                     /* one up each time the slot is taken: a late answer to
					   * a connection gone finds another generation */
	uint8_t unit;                     /* the unit whose answer is awaited, 0 none */
	bool in_flight;                   /* Povodok's own request handed on, or a wrong MAC's
					   * answer held: nothing read meanwhile */
	struct net_sockaddr_in peer;      /* where it came from */
	uint32_t opened;                  /* the count when it passed the lock; 0 not yet */
	int64_t accepted;                 /* when it came */
	int64_t last_frame;               /* when its last whole frame came */
	int64_t answered;                 /* when Povodok last answered it: its silence counted from
					   * this or its last frame, the later */
	int64_t flight_until;             /* a bridged request's deadline */
	struct smp_head flight_head;      /* 64/27's header, for its answer and its timeout */
	struct smp_head flight_inner;     /* the unit's frame's: her answer is known by it */
	uint8_t held[HELD_BYTES];         /* a wrong MAC's answer, sent at held_until: this */
	uint8_t held_len;                 /* connection waits alone, nothing read on it meanwhile */
	int64_t held_until;
	struct smp_stream stream;
	struct smp_lock lock;
	size_t queued;                    /* the units' frames waiting, whole, one after another */
	uint8_t queue[QUEUE_BYTES];
};

struct tag {                              /* a net_buf's user data: 2 of the 4 B */
	uint8_t idx;
	uint16_t gen;
};
BUILD_ASSERT(sizeof(struct tag) <= CONFIG_MCUMGR_TRANSPORT_NETBUF_USER_DATA_SIZE,
	     "the connection's tag fits the net_buf's user data");

static struct conn conns[CONNS];
static int listener = -1;                 /* port 1337's; -1 not yet open */
static struct k_mutex lock;               /* conns[] */
static uint8_t wrapped[SMP_UNIT_FRAME_MAX]; /* a unit's answer in 64/27's, under the mutex */
static uint32_t opened_count;             /* connections that passed the lock, so far */
static uint8_t wrong_run;                 /* wrong MACs in a row, every connection together:
					   * the next is answered after 1 s, 2, 4 … 32 */
static struct k_spinlock phone_lock;      /* the phone's address, read by the link's thread */
static struct net_sockaddr_in phone;
static bool phone_known;
static int phone_idx = -1;                /* its connection, and when it last sent a frame */
static int64_t phone_seen;
static struct smp_transport smpt;
static smp_tcp_bridge_fn bridge;
static atomic_t service_mode = ATOMIC_INIT(1);  /* the service mode: the Belkas' settings pass */

void smp_tcp_service(bool on)
{
	atomic_set(&service_mode, on);
}

bool smp_tcp_joined(void)
{
	return opened_count > 0;                /* one word, read alone */
}

/* a Belka's command that sets the set or erases: the service mode's alone. The calibration, 64/3
 * and 64/22, passes at work too, a Belka recording refusing it herself, so that a set is
 * calibrated anew between two measurements without its Povodok switched off and on */
static bool a_setting(const struct smp_head *h)
{
	return h->group == SMP_GROUP_STRELKA &&
	       (h->id == CMD_CARD || h->id == CMD_FORGET || h->id == CMD_KEY || h->id == CMD_JOIN);
}
static K_THREAD_STACK_DEFINE(stack, 4096);
static struct k_thread thread;

/* the whole of it sent without waiting, tried again every 10 ms within `ms`; false when the
 * socket would not take it in that time or failed: the connection is then to be closed. Never
 * under the mutex. */
static bool send_all(int sock, const uint8_t *data, size_t len, int ms)
{
	int64_t until = k_uptime_get() + ms;

	while (len) {
		ssize_t n = zsock_send(sock, data, len, ZSOCK_MSG_DONTWAIT);

		if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
			if (ms == 0 || k_uptime_get() >= until) {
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

/* under the mutex: the phone's address for the live view, the latest connection that passed
 * the lock */
static void phone_update(void)
{
	struct conn *latest = NULL;
	k_spinlock_key_t key;

	for (unsigned k = 0; k < CONNS; k++) {
		if (conns[k].sock >= 0 && conns[k].opened &&
		    (latest == NULL || conns[k].opened > latest->opened)) {
			latest = &conns[k];
		}
	}
	key = k_spin_lock(&phone_lock);
	phone_known = latest != NULL;
	phone_idx = latest != NULL ? (int)(latest - conns) : -1;
	if (latest != NULL) {
		phone = latest->peer;
		phone_seen = latest->last_frame;
	}
	k_spin_unlock(&phone_lock, key);
}

/* under the mutex: a frame came on the connection; the phone's, it keeps the live view going */
static void frame_seen(struct conn *c)
{
	k_spinlock_key_t key;

	c->last_frame = k_uptime_get();
	key = k_spin_lock(&phone_lock);
	if (phone_idx == (int)(c - conns)) {
		phone_seen = c->last_frame;
	}
	k_spin_unlock(&phone_lock, key);
}

/* under the mutex: Povodok's own answer gone, the stream read again */
static void read_again(struct conn *c)
{
	c->in_flight = false;
	c->answered = k_uptime_get();
}

/* under the mutex: the lock passed on a connection, noted when its answer goes out */
static void note_opened(struct conn *c)
{
	if (c->lock.open && c->opened == 0) {
		c->opened = ++opened_count;
		phone_update();
	}
}

/* under the mutex */
static void close_conn(struct conn *c)
{
	if (c->sock >= 0) {
		zsock_close(c->sock);
		c->sock = -1;
		c->in_flight = false;
		c->unit = 0;
		c->queued = 0;
		c->held_len = 0;
		strelka_x25519_end(&c->lock.pair);   /* a lock begun and never answered */
		phone_update();
	}
}

/* MCUmgr's answer: to the connection the request came by, if it is still that connection; the
 * send outside the mutex, the connection closed when it would not go */
static int output(struct net_buf *nb)
{
	struct tag t;
	int sock = -1;
	bool ok;

	memcpy(&t, net_buf_user_data(nb), sizeof(t));
	k_mutex_lock(&lock, K_FOREVER);
	if (t.idx < CONNS && conns[t.idx].sock >= 0 && conns[t.idx].gen == t.gen) {
		struct conn *c = &conns[t.idx];
		struct smp_head h = { 0 };

		if (nb->len >= SMP_HDR_BYTES) {
			smp_head_read(nb->data, &h);
		}
		if (nb->len >= SMP_HDR_BYTES && h.op == SMP_OP_WRITE_RSP &&
		    h.group == SMP_GROUP_STRELKA && h.id == CMD_AUTH) {
			if (c->lock.failures > 0 && nb->len <= sizeof(c->held)) {
				/* a wrong MAC: held on this connection alone, the delay from the
				 * run of wrong ones over every connection; in_flight stays */
				if (wrong_run < UINT8_MAX) {
					wrong_run++;
				}
				memcpy(c->held, nb->data, nb->len);
				c->held_len = (uint8_t)nb->len;
				c->held_until = k_uptime_get() +
						(int64_t)MSEC_PER_SEC * (1 << MIN(wrong_run - 1, 5));
				k_mutex_unlock(&lock);
				smp_packet_free(nb);
				return 0;
			}
			if (c->lock.open) {
				wrong_run = 0;           /* a right one */
			}
		}
		sock = c->sock;
	}
	k_mutex_unlock(&lock);
	if (sock >= 0) {
		ok = send_all(sock, nb->data, nb->len, SEND_MS);
		k_mutex_lock(&lock, K_FOREVER);
		if (conns[t.idx].sock == sock && conns[t.idx].gen == t.gen) {
			read_again(&conns[t.idx]);
			if (ok) {
				note_opened(&conns[t.idx]);
			} else {
				close_conn(&conns[t.idx]);
			}
		}
		k_mutex_unlock(&lock);
	}
	smp_packet_free(nb);
	return 0;
}

static uint16_t get_mtu(const struct net_buf *nb)
{
	ARG_UNUSED(nb);
	return CONFIG_MCUMGR_TRANSPORT_NETBUF_SIZE;
}

static int ud_copy(struct net_buf *dst, const struct net_buf *src)
{
	memcpy(net_buf_user_data(dst), net_buf_user_data(src), sizeof(struct tag));
	return 0;
}

/* the lock of the connection a request came by, for group 64's handlers on the work queue */
struct smp_lock *strelka_mgmt_lock(struct net_buf *nb)
{
	struct tag t;

	memcpy(&t, net_buf_user_data(nb), sizeof(t));
	return t.idx < CONNS && conns[t.idx].gen == t.gen ? &conns[t.idx].lock : NULL;
}

/* an error frame to the connection from the TCP thread, under the mutex: a few dozen bytes sent
 * at once with no wait, as the file's head has it, and the connection closed when it would not
 * take them; true when it went */
static bool answer_error(struct conn *c, const uint8_t *out, size_t n)
{
	if (!send_all(c->sock, out, n, 0)) {
		close_conn(c);
		return false;
	}
	c->answered = k_uptime_get();
	return true;
}

/* 64/27, a unit's frame, under the mutex: the lock open; the unit's frame judged by the lock
 * as it would be alone — 64/5 and 64/7 only right after the lock was written again — and by
 * the service mode as it is read, then queued for the link (`dispatch`). False as on_frame's */
static bool on_unit(struct conn *c, const uint8_t *frame, size_t len, const struct smp_head *h)
{
	const uint8_t *f;
	size_t flen, n;
	uint8_t unit, out[32];
	struct smp_head inner;
	bool bad;

	if (!c->lock.open) {
		c->lock.fresh = false;
		n = smp_error_frame(out, sizeof(out), h, SMP_ERR_ACCESS);
		return answer_error(c, out, n);
	}
	if (h->op != SMP_OP_WRITE) {
		n = smp_error_frame(out, sizeof(out), h, SMP_ERR_NOTSUP);
		return answer_error(c, out, n);
	}
	bad = !smp_unit_read(frame + SMP_HDR_BYTES, h->len, &unit, &f, &flen);
	if (!bad) {
		smp_head_read(f, &inner);
		bad = (inner.op != SMP_OP_READ && inner.op != SMP_OP_WRITE) ||
		      (inner.group == SMP_GROUP_STRELKA && inner.id == CMD_AUTH);  /* the lock's */
	}
	if (bad) {
		c->lock.fresh = false;
		n = smp_error_frame(out, sizeof(out), h, SMP_ERR_INVAL);
		return answer_error(c, out, n);
	}
	if (!smp_lock_passes(&c->lock, &inner)) {
		n = smp_error_frame(out, sizeof(out), h, SMP_ERR_ACCESS);
		return answer_error(c, out, n);
	}
	if (!atomic_get(&service_mode) && a_setting(&inner)) {
		n = smp_error_frame(out, sizeof(out), h, SMP_ERR_BAD_STATE);
		return answer_error(c, out, n);
	}
	if (len > sizeof(c->queue) - c->queued) {
		n = smp_error_frame(out, sizeof(out), h, SMP_ERR_NOMEM);   /* more than reads bring */
		return answer_error(c, out, n);
	}
	memcpy(c->queue + c->queued, frame, len);
	c->queued += len;
	return true;
}

/* under the mutex, the TCP thread's: the queue's first frame to its unit while none is awaited;
 * one the link will not take answered at once with group 64's 1, and the next tried. The link
 * copies the frame */
static void dispatch(struct conn *c)
{
	struct tag t = { .idx = (uint8_t)(c - conns), .gen = c->gen };
	uint32_t token = ((uint32_t)t.idx << 16) | t.gen;

	while (c->sock >= 0 && c->unit == 0 && c->queued >= SMP_HDR_BYTES) {
		struct smp_head h, inner;
		const uint8_t *f;
		size_t flen, whole, n;
		uint8_t unit, out[32];
		bool sent = true;

		smp_head_read(c->queue, &h);
		whole = SMP_HDR_BYTES + h.len;
		(void)smp_unit_read(c->queue + SMP_HDR_BYTES, h.len, &unit, &f, &flen); /* read once */
		smp_head_read(f, &inner);
		if (bridge != NULL && bridge(unit, token, f, flen) == 0) {
			c->unit = unit;                  /* the answer comes by smp_tcp_from_belka */
			c->flight_until = k_uptime_get() + SMP_TCP_BRIDGE_MS;
			c->flight_head = h;
			c->flight_inner = inner;
		} else {
			n = smp_group_error_frame(out, sizeof(out), &h, SMP_GROUP_STRELKA,
						  STRELKA_ERR_UNREACHABLE);
			sent = answer_error(c, out, n);
		}
		if (!sent) {
			return;                          /* closed, the queue with it */
		}
		memmove(c->queue, c->queue + whole, c->queued - whole);
		c->queued -= whole;
	}
}

/* a whole frame from a connection, the TCP thread's, under the mutex: the version, the lock
 * first; Povodok's own to MCUmgr, a unit's in 64/27 to the queue. False: Povodok's own in flight
 * now, the stream read no further until it is answered, or the connection closed */
static bool on_frame(const uint8_t *frame, size_t len, void *ctx)
{
	struct conn *c = ctx;
	struct smp_head h;
	struct net_buf *nb;
	struct tag t = { .idx = (uint8_t)(c - conns), .gen = c->gen };
	uint8_t out[32];
	size_t n;

	frame_seen(c);
	smp_head_read(frame, &h);
	if (h.op != SMP_OP_READ && h.op != SMP_OP_WRITE) {
		return true;
	}
	if (h.version > SMP_VERSION) {
		n = smp_error_frame(out, sizeof(out), &h, SMP_ERR_TOO_NEW);   /* 0 and 1 taken */
		return answer_error(c, out, n);
	}
	if (h.group == SMP_GROUP_STRELKA && h.id == CMD_UNIT) {
		return on_unit(c, frame, len, &h);
	}
	if (!smp_lock_passes(&c->lock, &h)) {
		n = smp_error_frame(out, sizeof(out), &h, SMP_ERR_ACCESS);
		return answer_error(c, out, n);
	}
	nb = smp_packet_alloc();
	if (nb == NULL) {
		n = smp_error_frame(out, sizeof(out), &h, SMP_ERR_NOMEM);
		return answer_error(c, out, n);
	}
	net_buf_add_mem(nb, frame, len);
	memcpy(net_buf_user_data(nb), &t, sizeof(t));
	c->in_flight = true;
	smp_rx_req(&smpt, nb);
	return false;
}

static int open_listener(uint16_t port)
{
	struct net_sockaddr_in addr;
	int sock = zsock_socket(NET_AF_INET, NET_SOCK_STREAM, NET_IPPROTO_TCP);

	if (sock < 0) {
		return -1;
	}
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = NET_AF_INET;
	addr.sin_port = net_htons(port);
	if (zsock_bind(sock, (struct net_sockaddr *)&addr, sizeof(addr)) < 0 ||
	    zsock_listen(sock, BACKLOG) < 0) {
		zsock_close(sock);
		return -1;
	}
	return sock;
}

static void accept_one(void)
{
	struct net_sockaddr_in peer;
	net_socklen_t peer_len = sizeof(peer);
	int sock = zsock_accept(listener, (struct net_sockaddr *)&peer, &peer_len);

	if (sock < 0) {
		return;
	}
	/* a phone gone without a FIN — its Wi-Fi dropped — falls silent, and its place comes free
	 * after QUIET_MS */
	k_mutex_lock(&lock, K_FOREVER);
	for (unsigned k = 0; k < CONNS; k++) {
		if (conns[k].sock < 0) {
			conns[k].sock = sock;
			conns[k].gen++;
			conns[k].unit = 0;
			conns[k].in_flight = false;
			conns[k].peer = peer;
			conns[k].opened = 0;
			conns[k].accepted = k_uptime_get();
			conns[k].last_frame = conns[k].accepted;
			conns[k].answered = conns[k].accepted;
			conns[k].queued = 0;
			conns[k].held_len = 0;
			smp_stream_init(&conns[k].stream);
			smp_lock_init(&conns[k].lock);
			k_mutex_unlock(&lock);
			return;
		}
	}
	k_mutex_unlock(&lock);
	zsock_close(sock);                       /* the phone's place taken: refused */
}

static void thread_fn(void *a, void *b, void *c)
{
	static uint8_t buf[SMP_STREAM_REST];
	struct zsock_pollfd fds[1 + CONNS];
	int who[1 + CONNS];                      /* 0 the listener, or -1 - a connection's */

	ARG_UNUSED(a); ARG_UNUSED(b); ARG_UNUSED(c);
	for (;;) {
		unsigned n = 0;
		int wait_ms = 100;

		if (listener < 0) {                      /* the network up: opened once */
			listener = open_listener(SMP_PORT);
			if (listener >= 0) {
				LOG_INF("port %u open", SMP_PORT);
			}
		}
		k_mutex_lock(&lock, K_FOREVER);
		if (listener >= 0) {
			fds[n].fd = listener;
			fds[n].events = ZSOCK_POLLIN;
			who[n++] = 0;
		}
		for (unsigned k = 0; k < CONNS; k++) {
			struct conn *cn = &conns[k];
			int64_t now = k_uptime_get();

			if (cn->sock < 0) {
				continue;
			}
			/* a wrong MAC's answer held: out when its delay is over, the connection
			 * reading on, or closed if it was the third */
			if (cn->held_len && now >= cn->held_until) {
				bool sent = answer_error(cn, cn->held, cn->held_len);

				cn->held_len = 0;
				if (!sent) {
					continue;
				}
				read_again(cn);
			}
			/* a bridged request the unit never answered: a timeout to the peer, and
			 * the queue goes on */
			if (cn->unit && now >= cn->flight_until) {
				uint8_t out[32];
				size_t n = smp_error_frame(out, sizeof(out), &cn->flight_head,
							   SMP_ERR_TIMEOUT);

				cn->unit = 0;
				if (!answer_error(cn, out, n)) {
					continue;
				}
			}
			/* silent too long, owed nothing; the lock not passed in time; three wrong MACs */
			if ((!cn->in_flight && !cn->unit && !cn->queued &&
			     now - MAX(cn->last_frame, cn->answered) > QUIET_MS) ||
			    (!cn->in_flight && !cn->lock.open && now - cn->accepted > LOCK_MS) ||
			    (cn->lock.failures >= 3 && !cn->held_len)) {
				close_conn(cn);
				continue;
			}
			/* an answer gone, bytes kept behind the last frame: they go first */
			if (!cn->in_flight && smp_stream_has_rest(&cn->stream) &&
			    sizeof(cn->queue) - cn->queued >= ROOM_TO_READ &&
			    !smp_stream_resume(&cn->stream, on_frame, cn)) {
				close_conn(cn);
				continue;
			}
			dispatch(cn);
			if (cn->sock < 0) {
				continue;
			}
			if (cn->unit || cn->queued) {
				wait_ms = 10;            /* a unit's answer comes on the link's thread */
			}
			if (!cn->in_flight && sizeof(cn->queue) - cn->queued >= ROOM_TO_READ) {
				fds[n].fd = cn->sock;
				fds[n].events = ZSOCK_POLLIN;
				who[n++] = -1 - (int)k;
			}
		}
		k_mutex_unlock(&lock);
		if (zsock_poll(fds, (int)n, wait_ms) <= 0) {
			continue;
		}
		for (unsigned i = 0; i < n; i++) {
			if (!(fds[i].revents & (ZSOCK_POLLIN | ZSOCK_POLLHUP | ZSOCK_POLLERR))) {
				continue;
			}
			if (who[i] >= 0) {
				accept_one();
				continue;
			}
			struct conn *cn = &conns[-1 - who[i]];
			ssize_t got = zsock_recv(cn->sock, buf, sizeof(buf), ZSOCK_MSG_DONTWAIT);

			k_mutex_lock(&lock, K_FOREVER);
			if (got <= 0 || !smp_stream_feed(&cn->stream, buf, (size_t)got, on_frame, cn)) {
				close_conn(cn);
			}
			k_mutex_unlock(&lock);
		}
	}
}

int smp_tcp_init(void)
{
	int rc;

	k_mutex_init(&lock);
	for (unsigned k = 0; k < CONNS; k++) {
		conns[k].sock = -1;
	}
	smpt.functions.output = output;
	smpt.functions.get_mtu = get_mtu;
	smpt.functions.ud_copy = ud_copy;
	rc = smp_transport_init(&smpt);
	if (rc) {
		return rc;
	}
	k_thread_create(&thread, stack, K_THREAD_STACK_SIZEOF(stack), thread_fn, NULL, NULL, NULL,
			K_PRIO_PREEMPT(8), 0, K_NO_WAIT);
	k_thread_name_set(&thread, "smp_tcp");
	return 0;
}

void smp_tcp_set_bridge(smp_tcp_bridge_fn fn)
{
	bridge = fn;
}

void smp_tcp_from_belka(uint8_t belka, uint32_t token, const uint8_t *frame, size_t len)
{
	unsigned idx = token >> 16;
	uint16_t gen = (uint16_t)token;
	struct smp_head h;
	struct conn *c;

	if (len < SMP_HDR_BYTES) {
		return;
	}
	smp_head_read(frame, &h);
	k_mutex_lock(&lock, K_FOREVER);
	c = idx < CONNS ? &conns[idx] : NULL;
	/* the answer to the request awaited, by its group, command and sequence: one come after
	 * its request was answered with 4 is dropped, not taken for the next request's */
	if (c != NULL && c->sock >= 0 && c->gen == gen && c->unit != 0 && c->unit == belka &&
	    h.group == c->flight_inner.group && h.id == c->flight_inner.id &&
	    h.seq == c->flight_inner.seq) {
		size_t n = smp_unit_answer(wrapped, sizeof(wrapped), &c->flight_head, frame, len);

		c->unit = 0;                     /* the next from the queue on the TCP thread */
		/* the link's thread: no waiting on the socket; a peer that cannot take an answer
		 * at once has stopped reading, and is let go */
		if (n == 0 || !send_all(c->sock, wrapped, n, 0)) {
			close_conn(c);
		} else {
			c->answered = k_uptime_get();
		}
	}
	k_mutex_unlock(&lock);
}

bool smp_tcp_phone_address(struct net_sockaddr_in *addr)
{
	k_spinlock_key_t key = k_spin_lock(&phone_lock);
	bool known = phone_known && k_uptime_get() - phone_seen <= QUIET_MS;

	if (known) {
		*addr = phone;
	}
	k_spin_unlock(&phone_lock, key);
	return known;
}
