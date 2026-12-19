/* NIC-Strelka — SMP over ESB on a Belka (COMMANDS.md, The frame over ESB): a transport of
 * MCUmgr's of its own over common/smp_esb.c — a request whole from a Povodok's fragments to
 * MCUmgr, MCUmgr's answer back in fragments to the Povodok that asked — and the fragments' counts
 * kept (store.h). The set's key, address and number are the store's, taken anew within a second
 * of a set given by the cable or the taking. A new Belka, number 0, takes the taking's fragments
 * instead (common/taking.h): 64/8 under the search's key, 64/9 under the key 64/8 agreed, on the
 * search's channel at her chip's low 4 B for the address. The link calls in on its thread, in
 * ESB's turn (shared/link.h, steps 3 and 4); until it is written nothing does. Built against
 * nRF Connect SDK v3.4.0, not run. */
#ifndef STRELKA_SMP_LINK_BELKA_H
#define STRELKA_SMP_LINK_BELKA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "crypto.h"
#include "protocol.h"

/* after store_load, the chip's ID read: the transport registered */
int smp_link_belka_init(uint64_t chip);
/* main's, once a second: the set as the store has it now, and the counts saved when owed; true
 * when a Belka taken over the radio is to move to the set now, 64/9's answer out or its 3 s
 * gone (belka_link_join) */
bool smp_link_belka_tick(void);
/* the link's: a packet on ESB from the Povodok numbered `povodok`; true when it was taken, a
 * fragment for this Belka (belka_link_spoken) */
bool smp_link_belka_packet(uint8_t povodok, const uint8_t *payload, size_t len);
/* the link's: the fragment for that Povodok, its length, 0 none — in the taking for the one
 * taking her, whoever is named; acknowledged */
size_t smp_link_belka_next(uint8_t povodok, uint8_t out[ESB_PAYLOAD_MAX]);
void smp_link_belka_acked(void);
/* 64/8's handler: the key it agreed, under which a taking over the radio goes on */
void smp_link_belka_agreed(const uint8_t key[KEY_BYTES]);
/* 64/9's handler, the set kept: true when the request came over the radio, the move then held
 * until its answer is out (smp_link_belka_tick); false, the handler moves at once */
bool smp_link_belka_join_held(void);

#endif
