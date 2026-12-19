/* NIC-Strelka — SMP over ESB on Povodok (COMMANDS.md, A Belka through Povodok, The frame over ESB,
 * 64/21): a frame from a Belka's port queued for her (smp_tcp.h's bridge), Povodok's own requests
 * in turn (common/smp_round.c) — the set's table, the session, 64/0 of a number heard and not
 * taken, the download — and the answers back, to the port's connection or out on TCP port 1401,
 * the fragments' counts kept (store.h). Port 1401 takes a connection from the phone alone, the
 * address that passed the lock on 1337 (smp_tcp_phone_address). The link calls in on its thread,
 * each period and in ESB's turn (shared/link.h, steps 3 and 4); until it is written nothing does,
 * and a Belka's frame waits its 3 s and is answered 4. Built against nRF Connect SDK v3.4.0, not
 * run. */
#ifndef STRELKA_SMP_LINK_POVODOK_H
#define STRELKA_SMP_LINK_POVODOK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "fetch.h"
#include "povodok_link.h"
#include "strelka_mgmt.h"

#define SMP_LINK_DOWNLOAD_PORT 1401

/* after store_load and smp_tcp_init: the round, the bridge and port 1401's thread */
int smp_link_povodok_init(struct povodok_link *link);
/* the application's: 64/1 with `p`, 64/18 whole (`table` kept by the caller), 64/21 */
void smp_link_povodok_session(const struct strelka_session *s);
void smp_link_povodok_table(const uint8_t *table, uint32_t len);
int smp_link_povodok_fetch(uint16_t s, const uint8_t *belkas, const uint32_t *from,
			   const uint8_t *part, unsigned n);
bool smp_link_povodok_fetching(void);          /* a download running */
bool smp_link_povodok_rc(uint8_t belka, uint8_t *rc);   /* 64/14's `rc` */
/* 64/13, the chip heard by the search: the taking over the radio begun (common/taking.h), the
 * Belka taken with her chip once it ends well, within two exchanges' 3 s; -EBUSY another
 * running, -ENOENT no set to give */
int smp_link_povodok_take(uint64_t chip, uint8_t n);

/* the link's, on its thread: each period, before its SYNC is made — the round stepped, the
 * numbers heard and not taken asked, povodok_link_awake said, the counts saved when owed */
void smp_link_povodok_period(void);
/* in ESB's turn: the Belka spoken to now, 0 none; the fragment for her, its length, 0 none */
uint8_t smp_link_povodok_peer(void);
size_t smp_link_povodok_next(uint8_t out[ESB_PAYLOAD_MAX]);
void smp_link_povodok_acked(void);
/* ESB's repeats spent: the exchange let go while she has not been reached, else sent again */
void smp_link_povodok_failed(void);
/* a packet from the Belka numbered `belka` for this Povodok */
void smp_link_povodok_packet(uint8_t belka, const uint8_t *payload, size_t len);
/* in ESB's turn while povodok_period_out.taking: on the search's channel at this address, the
 * chip's low 4 B; the fragment, an empty packet when none, so that her answer comes back in the
 * acknowledgement; acknowledged; her packet */
uint32_t smp_link_povodok_taking_address(void);
size_t smp_link_povodok_taking_next(uint8_t out[ESB_PAYLOAD_MAX]);
void smp_link_povodok_taking_acked(void);
void smp_link_povodok_taking_packet(const uint8_t *payload, size_t len);

#endif
