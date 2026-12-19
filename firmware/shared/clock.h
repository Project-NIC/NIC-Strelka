/* NIC-Strelka — the sensor's clock steered to the set's grid, the hardware's side (FIRMWARE.md,
 * The sensor and its clock). CLKIN, 32 kHz, is TIMER21 toggling the sensor's pin 9 through
 * GPIOTE20: 250 ticks of the 16 MHz clock a half period. TIMER22 runs free at 16 MHz and
 * captures the data-ready and the SYNC's END in hardware. The loop's arithmetic is
 * common/loop.c's, run on the host against a simulated crystal; this file is the timers, the
 * pins and the stamps, built against nRF Connect SDK v3.4.0, not run on hardware: the kit
 * decides it. */
#ifndef STRELKA_CLOCK_H
#define STRELKA_CLOCK_H

#include <stdbool.h>
#include <stdint.h>

#define CLOCK_HZ            16000000u
#define CLOCK_TICK_NS       62.5
#define CLOCK_PERIOD_TICKS  (20000u * 16u)
/* a receiver's END after the packet's last bit on the air: the kit measures it, its mean taken out
 * of every stamp of an END (FIRMWARE.md, The sensor and its clock) */
#define CLOCK_RX_END_DELAY_TICKS 0

int clock_init(void);
void clock_release(void);   /* asleep: TIMER22 stopped, the crystal and the constant latency let
			     * go, the set's time forgotten (FIRMWARE.md, The power) */
int clock_hold(void);       /* the crystal started and held, TIMER22 running again */
/* from the GPIOTE interrupt at every INT1 edge, with the edge's stamp captured in hardware */
void clock_on_data_ready(void (*cb)(uint64_t stamp));
void clock_data_ready_irq(bool on);          /* that interrupt on or off; the capture stays */
void clock_pin9_reference(bool on);          /* pin 9 the LSM6DSV16X's reference, 40 ms, not
					      * CLKIN; before clock_clkin_start */
void clock_clkin_start(bool steered);        /* steered, or the fallback: 500 ticks, no steps */
void clock_clkin_stop(void);
/* a sensor off the set's clock, the LSM6DSV320X: no CLKIN, no reference; its stamps against the
 * set's period 0, the origin taken again at every SYNC, and a point of the grid on the local timer
 * (common/resample.c) */
void clock_off_grid(void);
int64_t clock_since_origin(uint64_t stamp);
uint64_t clock_grid_stamp(int64_t index);

/* the stamps, in ticks of the free timer, extended to 64 bits */
uint64_t clock_now(void);
uint64_t clock_last_data_ready(void);        /* the last INT1 edge, captured in hardware */
uint64_t clock_last_sync_end(void);          /* the last SYNC's END, captured in hardware */
uint32_t clock_sync_capture_task(void);      /* TIMER22's CAPTURE[1], for the link's route from
					      * RADIO.END by nrfx_gppi_conn_alloc() */
uint64_t clock_extend(uint32_t low);         /* a capture's 32 bits placed against now */
/* the radio's: TIMER22's COMPARE[2], whose event fires its TXEN or RXEN, and COMPARE[5], its
 * DISABLE at a receiving window's end (`end`); the event's address for the link's route, and the
 * instant on the local timer */
uint32_t clock_radio_event(bool end);
void clock_radio_at(bool end, uint64_t at);

/* once a period: the SYNC heard, its END on the local timer, its period's number and the
 * Povodok that sent it, so that the period's start is known; or heard = false */
void clock_sync(bool heard, uint64_t end_local, uint32_t period, uint8_t povodok);
void clock_set_sample_period(uint32_t ticks);     /* the sensor's rate: 16e6 / rate_hz */
bool clock_locked(void);                          /* within a microsecond for a second */
bool clock_origin_known(void);                    /* a SYNC heard since the start */
/* the first Povodok's own grid: the period numbered `period` starts at `start` on the local timer,
 * no SYNC heard to give it */
void clock_origin_set(uint64_t start, uint32_t period);
uint64_t clock_period_start(uint32_t period);     /* on the local timer */
int32_t clock_grid_offset_ticks(uint64_t stamp);  /* where a data-ready fell off the grid */
int64_t clock_sample_index(uint64_t stamp);       /* the sample's number on the grid, from the
						   * set's period 0; -1 before the first SYNC */
uint32_t clock_samples_a_period(void);

#endif
