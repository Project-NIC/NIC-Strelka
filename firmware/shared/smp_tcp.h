/* NIC-Strelka — SMP over TCP on Povodok (COMMANDS.md, A unit through Povodok): port 1337 the one,
 * Povodok's own frames and, in 64/27, a unit's frame with her number, which goes to that unit
 * over ESB through the link and whose answer comes back in 64/27's answer. One phone at a time,
 * a second connection refused while it stands; it begins with the lock, 64/16, and until it is
 * passed every other frame answers 11, access denied. The units' frames wait in a queue of
 * 16 kB and go one at a time; the phone silent for 3 s while it is owed no answer is let go
 * (PHONE.md, The link). Povodok's own frames go to MCUmgr as a transport of its own. Built
 * against nRF Connect SDK v3.4.0, not run. */
#ifndef STRELKA_SMP_TCP_H
#define STRELKA_SMP_TCP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "protocol.h"

/* the way to a unit: her frame handed to the link for the unit numbered n, with a token that
 * names the connection it came by and comes back with the answer; 0 taken, else 64/27 is
 * answered with group 64's own code 1, the bridged target out of reach. Set by the link when it is
 * written; none set, every Belka is out of reach. An answer not back within SMP_TCP_BRIDGE_MS
 * — a Belka asleep is woken in its state's period first (FIRMWARE.md, The power) — is answered
 * with 4, a timeout, and the queue goes on; the answer coming later is dropped. */
#define SMP_TCP_BRIDGE_MS 3000
typedef int (*smp_tcp_bridge_fn)(uint8_t belka, uint32_t token, const uint8_t *frame,
				 size_t len);

int smp_tcp_init(void);                            /* Povodok's port and the thread */
/* out of the service mode: a unit's commands that set the set or erase, in 64/27 — 64/5, 64/7,
 * 64/8, 64/9 — answered 6 here, never bridged (FIRMWARE.md, The service mode) */
void smp_tcp_service(bool on);
/* a connection has passed the lock since the start: a phone joined, on the network or the lead */
bool smp_tcp_joined(void);
void smp_tcp_set_bridge(smp_tcp_bridge_fn fn);
/* a Belka's answer, come back over the link: to the connection the token names, if it still
 * stands; from the link's thread, never waiting on the socket */
void smp_tcp_from_belka(uint8_t belka, uint32_t token, const uint8_t *frame, size_t len);
/* the phone: the address its connection came from, once it has passed the lock and while it
 * has been heard within 3 s; false otherwise (PHONE.md, The live view) */
struct net_sockaddr_in;
bool smp_tcp_phone_address(struct net_sockaddr_in *addr);

#endif
