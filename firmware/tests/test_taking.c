/* The taking over the radio on the host (common/taking.c), group 64's own handling doing 64/8 and
 * 64/9 on the new Belka (common/strelka_mgmt.c): a Povodok gives a new Belka the set, another new
 * Belka hearing every fragment and taking none; a 64/8 sent again is no new start, a frame but
 * 64/8 under the search's key and a 64/9 not under the agreed key are dropped; another Povodok
 * begins anew and finishes, the first left to fail in its time; one answering no one fails in
 * its time; a 64/9 refused fails the taking. ESB as the test has it: the Belka's answer comes
 * back in the acknowledgement of the Povodok's next packet, an empty one when it has none. The
 * links: the Povodok's CALLs say the taking twice, then ESB on the search's channel; the new
 * Belka goes on ESB there and back to the CALLs after 10 s with no packet. */
#include <stdio.h>
#include <string.h>
#include "belka_link.h"
#include "povodok_link.h"
#include "taking.h"
#include "test.h"

static const uint8_t SET_KEY[KEY_BYTES] = { 1, 3, 5, 7, 9, 11, 13, 15, 2, 4, 6, 8, 10, 12, 14, 16 };
static const uint8_t SEARCH_KEY[KEY_BYTES] = TAKING_SEARCH_KEY;
#define ADDRESS 0x5EA1C0DEu
#define CHANNEL 17u

struct nb {                              /* a new Belka */
	struct taking_belka t;
	struct strelka_x25519 pair;
	uint8_t agreed[KEY_BYTES];
	bool agreed_set;
	bool refuse;                     /* her 64/9 answered with an error */
	bool on;                         /* on the air at her chip's address */
	bool joined;
	uint8_t n, ch, key[KEY_BYTES];
	uint32_t address;
	unsigned taken;                  /* fragments not dropped */
};

static int op_key(const uint8_t pub[32], uint8_t pub_out[32], void *ctx)
{
	struct nb *b = ctx;
	uint8_t secret[32];

	if (strelka_x25519_begin(&b->pair, pub_out) || strelka_x25519_agree(&b->pair, pub, secret)) {
		return SMP_ERR_UNKNOWN;
	}
	strelka_x25519_end(&b->pair);
	memcpy(b->agreed, secret, KEY_BYTES);
	b->agreed_set = true;
	taking_belka_agreed(&b->t, b->agreed);
	return 0;
}

static int op_join(const struct strelka_join *j, void *ctx)
{
	struct nb *b = ctx;

	if (!b->agreed_set) {
		return SMP_ERR_BAD_STATE;
	}
	if (strelka_ccm_decrypt(b->agreed, j->nonce, NULL, 0, j->key, KEY_BYTES, b->key, j->mic)) {
		return SMP_ERR_ACCESS;
	}
	if (b->refuse) {
		return SMP_ERR_UNKNOWN;
	}
	b->agreed_set = false;
	b->joined = true;
	b->n = j->n;
	b->ch = j->ch;
	b->address = (uint32_t)j->addr[0] | (uint32_t)j->addr[1] << 8 |
		     (uint32_t)j->addr[2] << 16 | (uint32_t)j->addr[3] << 24;
	return 0;
}

static const struct strelka_ops ops = { .key = op_key, .join = op_join };

static void nb_init(struct nb *b, uint64_t chip)
{
	memset(b, 0, sizeof(*b));
	b->on = true;
	taking_belka_init(&b->t, chip);
}

/* a packet from the Povodok numbered `pov` to the Belka at that address: she answers a frame
 * whole through group 64 */
static int nb_take(struct nb *b, uint8_t pov, const uint8_t *pkt, size_t n)
{
	uint8_t out[TAKING_FRAME_MAX];
	size_t len;
	int r = taking_belka_take(&b->t, pov, pkt, n);

	if (r >= 0) {
		b->taken++;
	}
	if (r == 1) {
		len = strelka_mgmt_frame(b->t.side.rx.frame, b->t.side.rx.len, out, sizeof(out), &ops,
					 NULL, b);
		CHECK(len > 0 && taking_belka_answer(&b->t, out, len) == 0);
	}
	return r;
}

/* one packet of the Povodok's: its fragment or an empty one, the acknowledgement carrying the
 * Belka's fragment ready before it came; `also` hears it too, at that address by chance */
static void packet(struct taking_povodok *p, uint8_t pov, struct nb *b, struct nb *also,
		   uint32_t period)
{
	uint8_t pkt[ESB_PAYLOAD_MAX], ack[ESB_PAYLOAD_MAX];
	size_t n = taking_povodok_next(p, pkt), a = 0;

	if (also && n) {
		CHECK(nb_take(also, pov, pkt, n) == -1);
	}
	if (b == NULL || !b->on) {
		return;                          /* unacknowledged: sent again */
	}
	a = taking_belka_next(&b->t, ack);
	if (n) {
		nb_take(b, pov, pkt, n);
	}
	if (a) {
		taking_belka_acked(&b->t);
	}
	if (n) {
		taking_povodok_acked(p);
	}
	if (a) {
		taking_povodok_take(p, ack, a, period);
	}
}

/* the Povodok's packets, 16 a period, until the taking ends or `periods` pass */
static uint8_t run(struct taking_povodok *p, uint8_t pov, struct nb *b, struct nb *also,
		   uint32_t *period, uint32_t periods)
{
	for (uint32_t end = *period + periods; *period < end; (*period)++) {
		for (unsigned i = 0; i < 16; i++) {
			uint8_t st = taking_povodok_state(p, *period);

			if (st != TAKING_KEY && st != TAKING_JOIN) {
				return st;
			}
			packet(p, pov, b, also, *period);
		}
	}
	return taking_povodok_state(p, *period);
}

/* a frame under the search's key from count 0, as anyone with the firmware could send it */
static size_t forged(uint64_t chip, uint8_t pov, const uint8_t key[KEY_BYTES],
		     const uint8_t *frame, size_t len, uint8_t out[ESB_PAYLOAD_MAX])
{
	struct frag_tx tx;
	struct frag_keys k = { .address = (uint32_t)chip, .sender = WHO(WHO_POVODOK, pov),
			       .receiver = WHO(WHO_BELKA, 0) };
	uint32_t count = 0;

	memcpy(k.key, key, KEY_BYTES);
	CHECK(frag_tx_begin(&tx, frame, len));
	return frag_tx_next(&tx, &k, &count, out);
}

static void links(void)
{
	static struct povodok_link pv;
	static struct belka_link bl;
	const struct povodok_link_cfg pc = { .number = 0, .address = ADDRESS, .channel = CHANNEL };
	const struct belka_link_cfg bc = { .number = 0, .chip = 0x5A5A00FF12345678ull };
	const struct belka_facts facts = { .cell_pct = 80 };
	struct povodok_sync_out so;
	struct povodok_period_out po;
	struct belka_period_out bo;
	unsigned calls = 0, taking = 0, esb = 0;

	povodok_link_init(&pv, &pc);
	belka_link_init(&bl, &bc);
	povodok_link_taking(&pv, true);
	for (unsigned i = 0; i < 100; i++) {
		povodok_link_period_begin(&pv, &so);
		if (so.send && so.call) {
			struct frame f = { .kind = FRAME_CALL, .sender = WHO_POVODOK, .s0 = so.s0,
					   .period = so.period, .state = so.state };

			CHECK((so.state & SET_ESB) && SET_CHANNEL(so.state) == STRELKA_SEARCH_CHANNEL);
			calls++;
			belka_link_heard(&bl, &f, -60);
		}
		povodok_link_period_end(&pv, -90, &po);
		belka_link_period_end(&bl, &facts, &bo);
		CHECK(!po.taking || po.listen_channel == STRELKA_SEARCH_CHANNEL);
		CHECK(!bo.esb || bo.listen_channel == STRELKA_SEARCH_CHANNEL);
		taking += po.taking;
		esb += bo.esb;
	}
	CHECK(calls == LINK_ESB_ANNOUNCE && taking >= 90 && esb >= 95);
	povodok_link_taking(&pv, false);
	for (unsigned i = 0; i < LINK_SPOKEN_PERIODS; i++) {
		belka_link_period_end(&bl, &facts, &bo);
	}
	CHECK(!bo.esb && bo.listen_channel == STRELKA_SEARCH_CHANNEL);
	OK("taking: the CALLs say it, the new Belka on ESB on the search's channel, back after 10 s");
}

int main(void)
{
	static struct taking_povodok p0, p1;
	static struct nb a, b, c, d, e;
	const uint64_t CA = 0x1122334455667788ull, CB = 0x99AABBCCDDEEFF01ull;
	const uint64_t CC = 0x0F1E2D3C4B5A6978ull, CD = 0x8877665544332211ull;
	const uint64_t CE = 0x0123456789ABCDEFull;
	uint8_t frame[TAKING_FRAME_MAX], pkt[ESB_PAYLOAD_MAX];
	uint32_t period = 1000;
	size_t len, n;

	/* the set given to a new Belka, another hearing every fragment and taking none */
	nb_init(&a, CA);
	nb_init(&b, CB);
	CHECK(taking_povodok_begin(&p0, CA, 7, 0, ADDRESS, SET_KEY, CHANNEL, period) == 0);
	CHECK(run(&p0, 0, &a, &b, &period, 10) == TAKING_DONE);
	CHECK(a.joined && a.n == 7 && a.address == ADDRESS && a.ch == CHANNEL);
	CHECK(memcmp(a.key, SET_KEY, KEY_BYTES) == 0);
	CHECK(b.taken == 0 && !b.agreed_set && !taking_belka_busy(&b.t));
	CHECK(memcmp(p0.set_key, (uint8_t[KEY_BYTES]){ 0 }, KEY_BYTES) == 0);
	OK("taking: the set given, another new Belka taking nothing");

	/* a 64/8 sent again is no new start; a frame but 64/8 under the search's key, and a 64/9
	 * under the search's key, are dropped and change nothing */
	nb_init(&c, CC);
	CHECK(taking_povodok_begin(&p0, CC, 9, 0, ADDRESS, SET_KEY, CHANNEL, period) == 0);
	n = taking_povodok_next(&p0, pkt);
	CHECK(n > 0 && nb_take(&c, 0, pkt, n) == 1 && c.agreed_set);
	CHECK(nb_take(&c, 0, pkt, n) == -1 && c.t.agreed);
	len = strelka_info_request(1, frame, sizeof(frame));
	n = forged(CC, 0, SEARCH_KEY, frame, len, pkt);
	CHECK(nb_take(&c, 0, pkt, n) == -1 && c.t.agreed);
	{
		struct strelka_join j = { .n = 3, .ch = 2 };

		len = strelka_join_request(&j, 2, frame, sizeof(frame));
		n = forged(CC, 0, SEARCH_KEY, frame, len, pkt);
		CHECK(nb_take(&c, 0, pkt, n) == -1 && c.t.agreed && !c.joined);
		n = forged(CC, 0, (const uint8_t *)"not the agreed!", frame, len, pkt);
		CHECK(nb_take(&c, 0, pkt, n) == -1 && !c.joined);
	}
	taking_povodok_acked(&p0);       /* the 64/8 taken, as above: on with the answer */
	CHECK(run(&p0, 0, &c, NULL, &period, 10) == TAKING_DONE && c.joined && c.n == 9);
	OK("taking: 64/8 again no new start, other frames dropped");

	/* another Povodok begins anew mid-taking and finishes; the first fails in its time */
	nb_init(&d, CD);
	CHECK(taking_povodok_begin(&p0, CD, 11, 0, ADDRESS, SET_KEY, CHANNEL, period) == 0);
	packet(&p0, 0, &d, NULL, period);
	packet(&p0, 0, &d, NULL, period);    /* her answer back: 64/9 made under the agreed key */
	CHECK(taking_povodok_state(&p0, period) == TAKING_JOIN && d.t.agreed);
	CHECK(taking_povodok_begin(&p1, CD, 12, 1, ADDRESS ^ 1u, SET_KEY, CHANNEL, period) == 0);
	CHECK(run(&p1, 1, &d, NULL, &period, 10) == TAKING_DONE);
	CHECK(d.joined && d.n == 12 && d.address == (ADDRESS ^ 1u) && d.t.from == 1);
	CHECK(run(&p0, 0, &d, NULL, &period, TAKING_HOLD_PERIODS + 1) == TAKING_FAILED);
	OK("taking: begun anew by another Povodok, the first failed in its time");

	/* no one answering: still asking until its time, then failed */
	{
		uint32_t from = period;

		CHECK(taking_povodok_begin(&p0, CE, 13, 0, ADDRESS, SET_KEY, CHANNEL, period) == 0);
		CHECK(run(&p0, 0, NULL, NULL, &period, TAKING_HOLD_PERIODS - 1) == TAKING_KEY);
		CHECK(run(&p0, 0, NULL, NULL, &period, 2) == TAKING_FAILED);
		CHECK(period - from <= TAKING_HOLD_PERIODS + 1);
	}
	/* her 64/9 refused: failed at once */
	nb_init(&e, CE);
	e.refuse = true;
	CHECK(taking_povodok_begin(&p0, CE, 13, 0, ADDRESS, SET_KEY, CHANNEL, period) == 0);
	CHECK(run(&p0, 0, &e, NULL, &period, 2) == TAKING_FAILED && !e.joined);
	OK("taking: unanswered and refused, both failed");
	links();
	printf("TAKING OK\n");
	return 0;
}
