/* NIC-Strelka — the board's code (board.h). Each of the two pins is tied by 1 kΩ to the rail or to
 * ground, the one resistor fitted that makes the board's code. The pin is read twice, with the
 * processor's pull-up and with its pull-down, 12–18 kΩ (the nRF54LM20A's datasheet v1.0, 11.7.1,
 * RPU and RPD): the 1 kΩ holds it at 0.92 or 0.08 of the rail against either, beyond VIH 0.7 and
 * VIL 0.3 of it, so a tied pin reads the same both times and a pin tied to nothing follows the
 * pull. The pin is let go after, so that no pull draws current through the resistor.
 * Built against nRF Connect SDK v3.4.0; not run on hardware. */
#include <errno.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include "board.h"

#define USER DT_PATH(zephyr_user)

static const struct gpio_dt_spec pins[] = {
	GPIO_DT_SPEC_GET_BY_IDX(USER, board_code_gpios, 0),    /* P1.04, the low bit */
	GPIO_DT_SPEC_GET_BY_IDX(USER, board_code_gpios, 1),    /* P1.05, the high bit */
};

/* 20 µs for the pull to charge the pin's few picofarads: hundreds of time constants */
#define SETTLE_US 20

static int read_with(const struct gpio_dt_spec *p, gpio_flags_t pull)
{
	int rc = gpio_pin_configure_dt(p, GPIO_INPUT | pull);

	if (rc != 0) {
		return rc;
	}
	k_busy_wait(SETTLE_US);
	return gpio_pin_get_raw(p->port, p->pin);
}

static int strap(const struct gpio_dt_spec *p)
{
	int up = read_with(p, GPIO_PULL_UP);
	int down = read_with(p, GPIO_PULL_DOWN);

	gpio_pin_configure_dt(p, GPIO_DISCONNECTED);
	if (up < 0 || down < 0) {
		return up < 0 ? up : down;
	}
	return up == down ? up : -ENOENT;
}

int board_code(void)
{
	int lo, hi;

	if (!gpio_is_ready_dt(&pins[0]) || !gpio_is_ready_dt(&pins[1])) {
		return -ENODEV;
	}
	lo = strap(&pins[0]);
	hi = strap(&pins[1]);
	if (lo < 0 || hi < 0) {
		return lo < 0 ? lo : hi;
	}
	return (hi << 1) | lo;
}
