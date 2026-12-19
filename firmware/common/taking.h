/* NIC-Strelka — the taking over the radio (COMMANDS.md, The taking, 64/8 and 64/9), between a
 * Povodok and a new Belka on ESB on the search's channel, at an address of hers alone, her
 * chip's low 4 B — the other new Belkas, sent there by the same CALLs, hear nothing and
 * acknowledge nothing: the frames in fragments as over ESB (frag.h), the new Belka's number 0,
 * the nonce's address her chip's low 4 B too, so that a fragment meant for one new Belka is
 * nothing to another. 64/8 and its answer carry the two public keys alone and go under
 * TAKING_SEARCH_KEY, the same in every firmware, the first 16 B of the SHA-256 of
 * "NIC-Strelka search"; 64/9 and its answer under the agreed key, the first 16 B of the SHA-256
 * of X25519's secret, so that their MIC proves both sides hold it. The counts from 0 at each
 * taking, one a direction; an exchange unanswered within TAKING_HOLD_PERIODS fails. The radio's
 * turns are the link's, as for SMP over ESB (smp_esb.h): while a taking runs, the Povodok on ESB
 * there (povodok_link_taking), an empty packet when it has no fragment, so that her answer comes
 * back in the acknowledgement. Plain C, held by tests/test_taking.c. */
#ifndef STRELKA_TAKING_H
#define STRELKA_TAKING_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "crypto.h"
#include "frag.h"
#include "smp_esb.h"
#include "strelka_mgmt.h"

#define TAKING_SEARCH_KEY { 0xec, 0x8b, 0x7e, 0xe5, 0x62, 0xf0, 0xcc, 0x0b, \
			    0x7f, 0x8a, 0x1f, 0xc8, 0x6d, 0x52, 0x3d, 0xfd }
#define TAKING_HOLD_PERIODS SMP_ESB_HOLD_PERIODS
#define TAKING_FRAME_MAX 128u          /* 64/8 and 64/9, either way, in one fragment */

/* one side's fragments: a frame out, sent until acknowledged, and one coming in */
struct taking_side {
	struct frag_keys tx_keys, rx_keys;
	struct frag_keys out_keys;      /* the keys the frame out began under */
	uint32_t tx_count;
	uint8_t frame[TAKING_FRAME_MAX];
	struct frag_tx tx;
	uint8_t pkt[ESB_PAYLOAD_MAX];
	size_t pkt_len;                 /* the fragment on the air; 0 none */
	bool busy;                      /* a frame not yet out whole */
	struct frag_rx rx;
};

enum taking_state {
	TAKING_IDLE,
	TAKING_KEY,                     /* 64/8 out, or its answer awaited */
	TAKING_JOIN,                    /* 64/9 out, or its answer awaited */
	TAKING_DONE,                    /* she has the set */
	TAKING_FAILED,                  /* unanswered in time, refused, or a wrong answer */
};

struct taking_povodok {
	uint8_t state;
	uint64_t chip;
	uint8_t n;                      /* the number she is given */
	struct strelka_join join;       /* 64/9's, made once 64/8 is answered */
	uint8_t set_key[KEY_BYTES];
	struct strelka_x25519 pair;
	uint8_t seq;
	uint32_t since;                 /* the period the exchange began in */
	bool answering;                 /* the request out whole: its answer awaited */
	struct taking_side side;
};

/* the taking of the Belka `chip` as number `n` into the set (its address, key and channel) by the
 * Povodok numbered `number`: 0 begun, 64/8 made; -1 its pair or frame not made */
int taking_povodok_begin(struct taking_povodok *t, uint64_t chip, uint8_t n, uint8_t number,
			 uint32_t address, const uint8_t key[KEY_BYTES], uint8_t channel,
			 uint32_t period);
/* where it stands, an exchange unanswered since `period` - TAKING_HOLD_PERIODS failed now;
 * TAKING_KEY and TAKING_JOIN the radio on ESB for it */
uint8_t taking_povodok_state(struct taking_povodok *t, uint32_t period);
/* the fragment to send, its length; 0 none now */
size_t taking_povodok_next(struct taking_povodok *t, uint8_t out[ESB_PAYLOAD_MAX]);
void taking_povodok_acked(struct taking_povodok *t);
/* a fragment from her: 1 a frame whole and acted on — 64/9 made, or the taking done or failed —
 * 0 taken, -1 dropped, an answer to another request among them */
int taking_povodok_take(struct taking_povodok *t, const uint8_t *payload, size_t len,
			uint32_t period);

struct taking_belka {
	uint64_t chip;
	bool agreed;                    /* 64/9's key given: the rx under it now, the next answer
					 * too */
	uint8_t agreed_key[KEY_BYTES];
	uint8_t from;                   /* the Povodok it takes from */
	bool begun;                     /* a 64/8 taken: its MIC, so that it again is no new start */
	uint8_t begun_mic[FRAG_MIC_BYTES];
	struct taking_side side;
	struct frag_rx fresh;           /* a 64/8 tried for a new start */
};

/* a new Belka, its chip's ID: listening for 64/8 under the search's key */
void taking_belka_init(struct taking_belka *b, uint64_t chip);
/* a fragment from the Povodok numbered `povodok`: 1 a frame whole in b->side.rx, 0 taken, -1
 * dropped; a 64/8 from count 0 under the search's key, from any Povodok, begins anew, the one
 * that began this taking sent again excepted. Only 64/8's write is taken under the search's key
 * and only 64/9's under the agreed one: anything else whole is dropped, the key in every
 * firmware opening nothing more */
int taking_belka_take(struct taking_belka *b, uint8_t povodok, const uint8_t *payload,
		      size_t len);
/* her 64/8 done: the agreed key, for 64/9 and its answer */
void taking_belka_agreed(struct taking_belka *b, const uint8_t key[KEY_BYTES]);
int taking_belka_answer(struct taking_belka *b, const uint8_t *frame, size_t len);
size_t taking_belka_next(struct taking_belka *b, uint8_t out[ESB_PAYLOAD_MAX]);
void taking_belka_acked(struct taking_belka *b);
bool taking_belka_busy(const struct taking_belka *b);   /* an answer not yet out whole */

#endif
