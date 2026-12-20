/* NIC-Strelka — the board's code: which board the one firmware runs on (BOARD.md, The board's
 * code). Built against nRF Connect SDK v3.4.0; not run on hardware. */
#ifndef STRELKA_BOARD_H
#define STRELKA_BOARD_H

/* P1.05 the high bit, P1.04 the low one; a pin tied to the rail reads 1 */
#define BOARD_KRYSKA      0
#define BOARD_BELKA       1
#define BOARD_ZVJOZDOCKA  2
#define BOARD_UGOLJOK     3

/* the code, 0–3, read once at the start; -ENOENT when a pin is tied to neither, -ENODEV when the
 * port is not ready */
int board_code(void);

#endif
