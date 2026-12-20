<div align="center">

# The board

**Materinka, the base board of each unit: the schematic as nets, the values and the parts.**

↑ [NIC-Strelka](README.md)

</div>

---

**Materinka** is the base board every unit is built on, each unit its own: **the Belka** with
Fanstel's BM20F, the motion sensor U7, the microSD card J3 and a LiFePO4 cell; **Zvjozdočka**, the
Belka for industry, on the Belka's board with TDK's ICM-42686-P on U7's land; **Kryska** with the
BM20M, the same sensor's land and an SD NAND soldered in the card's place, U3
([`kryska/`](kryska/README.md)); **Povodok** with the WM02C20C — the nRF54LM20A and the nRF7002 in
one module — and a LiFePO4 cell, neither sensor nor memory. **The core is the same on
every board**: the contact and its guards, Nordic's PMIC U2 — the charger, the power path, the off
and the measurements of the fuel gauge in one chip —, the magnets' switches, the light, the cell's
connector and the SWD pads. The firmware is built twice from one source: one image for the Belka,
Zvjozdočka, Ugoljok and Kryska, which it tells apart by two pins (*The board's code*), and
Povodok's. Ugoljok, the Belka for large shocks, on the hoof, differs by its sensor (*U7*), its
board's code and its sturdier box.

The schematic is written as nets, part by part, with its values and its bill of materials;
`board/nets.py` draws the parts and nets of each board pin by pin —
[the Belka's](board/nets-belka.svg), [Zvjozdočka's](board/nets-zvjozdocka.svg),
[Kryska's](board/nets-kryska.svg), [Povodok's](board/nets-povodok.svg) — and `board/schematic.py`
writes each as a netlist in KiCad's form, every part with its reference, value and LCSC code and
every pin on its net, which EasyEDA Pro imports as it is, no KiCad needed (File → Import → KiCad):
[`belka.kicad_sch`](board/belka.kicad_sch), [`zvjozdocka.kicad_sch`](board/zvjozdocka.kicad_sch),
[`kryska.kicad_sch`](board/kryska.kicad_sch), [`povodok.kicad_sch`](board/povodok.kicad_sch).
The schematics themselves are to be drawn, in EasyEDA for JLCPCB's assembly, the parts by their
LCSC codes, and come into this page as they are drawn; the boards are not drawn.

The boards in two pictures, by `board/blocks.py`: the supply, from the contact to the rails, and
the signals, what the processor talks to.

![The supply](board/blocks-supply.svg)

![The signals](board/blocks-signals.svg)

## The core — the same on every board

**J1, the contact**, Promax's five-pin magnetic pair, 1 A: the NF2347-05B potted into the lid from
the inside, IPX5 so by Promax's answer, 27.2 × 8.0 mm, its face 1.2–1.3 mm over its flange of 2.2,
its body 4.0 under it and its pins 0.5 below,
some 7.4 mm in all, its pins of 0.6 mm through the board, pads of 1.6 mm on holes of 0.8 (the
NF2347-05B's drawing); the NC2347-05B on the cable, 26.7 × 7.5 × 7.2 mm
([Promax](https://promaxpogopin.com/magnetic-connectors/waterproof/)), its five pins at 2.2 mm, pin
1 at the mark on its face (the NC2347-05B's drawing). Its magnets' poles opposite, S at one end
and N at the other, so the pair mates one way round alone; wired symmetric besides: pin 1 VBUS, 2
D+, 3 GND, 4 D−, 5 VBUS, so that a plug forced on turned round meets VBUS with VBUS and GND with
GND and swaps D+ with D− alone: the charge either way, USB the right way round, nothing harmed,
and no reverse guard at the inlet. The lid's half works from −20 °C, the cable's from −25 (the
drawings). Kryska carries it for now, a smaller pair of four contacts to be found
([`STATUS.md`](STATUS.md)).

**D1, the TVS at the inlet**, from VBUS to GND: SMF12A, one-way, its cathode on VBUS and its
anode on GND, standing off 12 V, breaking down at 13.3–14.7 V, clamping 19.9 V at 10.1 A
(Hongjiacheng's SMF sheet, Rev 2.2) — under the 22 V U2's VBUS bears (the nPM1300's product
specification v1.1, table 5). Below ground it conducts as a diode, 3.5 V at most at 25 A (the
same sheet, VF), and so holds a negative surge near the 0.3 V below ground that U2's VBUS bears
(table 5).

**D2, the ESD guard on the USB pair**, at the contact's pads 2 and 4: Hongjiacheng's H5VUT2U in
SOT-23 — pins 1 and 2 to D+ and D−, 3 to GND, the clamp from pin 1 or 2 to pin 3 — standing off
5.0 V, breaking down at 6.0–9.0 V, 0.6 pF from a line to GND and 0.3 pF between the lines,
±20 kV by contact, 9 V clamped at 1 A (its sheet, ESD-NOV.2023-A1), a JLCPCB preferred part;
the pair's 3.6 V at most lies under its stand-off. TI's
TPD2E2U06DCKR, in SC-70 with the same pins, 1.5 pF a line, made for USB 2.0's 480 Mbit/s (TI
SLLSEG9C), is the extended part it replaced.

### U2 — the PMIC

**Nordic's nPM1300-QEAA**, QFN32 of 5 × 5 mm, the pad AVSS, on every board, Kryska's too
([`kryska/`](kryska/README.md)). The
pins and the figures are the nPM1300's product specification's, v1.1 (4490_483), its pin table
(table 35) and its reference configurations (9.3): every board wired as its full one (figure 54,
table 40) with the bucks and load switch 1 left out — ship mode's exit, the thermistor, the
LEDs, VBUSOUT and load switch 2 all in use, which the minimal configuration has not.

| pin | name | every board |
|---|---|---|
| 21 | VBUS | VBUS: C1 1 µF and C2 100 nF |
| 22 | VBUSOUT | VBUS_MOD, to U1's VBUS: C3 1 µF |
| 20 | VSYS | VSYS: C5 10 µF and C6 100 nF |
| 4 | PVDD | VSYS |
| 1 | VOUT1 | VSYS |
| 32 | VOUT2 | VSYS |
| 3, 5 | SW1, SW2 | open |
| 2, 6 | PVSS1, PVSS2 | GND |
| 17, 16 | VSET1, VSET2 | GND |
| 19 | VBAT | BAT, the cell's plus: C7 2.2 µF |
| 18 | NTC | NTC, the cell's thermistor |
| 15 | SHPHLD | SHPHLD, Q1's drain, magnet A's switch U8 behind it |
| 7 | GPIO0 | PMIC_INT, to P0.00 |
| 8–11 | GPIO1–GPIO4 | open |
| 12 | VDDIO | the rail, +3V0, on Povodok +3V3: C8 100 nF |
| 13, 14 | SDA, SCL | SDA, SCL: P0.03 and P0.04, R9 and R8 10 kΩ to the rail |
| 25 | LED0 | LED_R, through R17 1.5 kΩ to D3's red cathode |
| 26 | LED1 | LED_G, through R18 1.5 kΩ to D3's green cathode |
| 27 | LED2 | open |
| 23, 24 | CC1, CC2 | open |
| 28, 29 | LSIN1, LSOUT1 | GND |
| 30 | LSIN2 | the rail, +3V0; on Povodok GND |
| 31 | LSOUT2 | +3V0_SEN, the sensor's supply; on Povodok GND |
| pad | AVSS | GND |

- **The power path** (6.2.10): on the cable VBUS feeds VSYS and the cell charges from what is
  left, the board's load first; the cell, once full, is parted from VSYS; off the cable the cell
  feeds VSYS through 160 mΩ (RONCHARGER). VSYS carries VBUS unregulated while the cable is in
  (6.1.1), 300 mΩ from it (RON), cut above 5.5 V (VBUSOVP): what hangs on VSYS bears it — the
  LDOs' 6.0 V (SBVS338H, the recommended conditions), the light; Povodok's buck-boost 5.5 V, the
  cut's own, typical with no limits given (6.1.6), and 5.9 V at the most (*Povodok*).
- **The USB input** is limited to 100 mA from the PMIC's every reset — its power-on, ship mode left
  — until the firmware raises it, to 1.5 A at most (6.1.3); a cable plugged in again takes the
  startup limit the firmware has written, VBUSINILIMSTARTUP (6.1.8.1); CC1 and CC2 are left open,
  the contact having none, "If USB Type-C configuration is not used, CC1 and CC2 can be left
  floating".
- **VBUSOUT** feeds the module's VBUS, guarded against over- and undervoltage, through 7.5 Ω
  (6.1.5); the nRF54LM20A takes from it its 3.3 V regulator for the USB's lines alone (its
  datasheet v1.0, 5.9.1). Nordic confirms it a common and supported use for an nRF5x's VBUS, the
  sheet's "only for host sensing" (8.3) meaning no generic supply drawn from it (DevZone); the
  regulator's current from VBUS is published nowhere and is measured on the kit
  ([`STATUS.md`](STATUS.md), *Awaiting measurement*). At the module's VBUS, **C4, 10 µF**, some
  6.9 µF kept at 5.5 V: Nordic's reference puts 4.7 µF at the chip's VBUS behind 2.2 Ω (the
  nRF54LM20A datasheet v1.0, figure 189 and table 88, C11 and R1), and Fanstel's evaluation board
  the same (the BM20C specification v1.00, EV-BM20BC, page 2); VBUSOUT's own 7.5 Ω stands for the
  resistor. The PMIC's application example puts 1 µF there (figure 54), C3 here, at U2.
- **The off is ship mode**, 370 nA (IQSHIP, table 4): the cell parted from the board. It is left
  by SHPHLD held low for 96 ms, as reset, 16–3 008 ms as the firmware sets it, or by VBUS rising
  over 3.9 V (VBUSPOR) — magnet A or the cable (7.4); the firmware enters it, once the cable is
  out. The cable thus wakes every unit; what each does then is the firmware's
  ([`FIRMWARE.md`](FIRMWARE.md)).
- **SHPHLD, magnet A**: U8's open drain through Q1, pulled up inside by 50 kΩ to the higher of
  VBAT and VBUS (RSHPHLD), to the cable's 5 V while it is in, which Q1 keeps from U8
  (*U8 and U9*). While the board runs, a hold and its release are events the PMIC reports on
  PMIC_INT (EVENTSSHPHLDSET, 7.7.1.18), so the processor reads magnet A through the PMIC and no
  pin of it touches the line: a dead processor cannot hold the board on. A low held over 10 s
  power-cycles the board (tRESETBUT, 7.5), left on as it is reset: the rescue of a unit whose
  firmware hangs in its glued box ([`FIRMWARE.md`](FIRMWARE.md), *The magnets and the light*).
- **The charger** is off from power-on until the firmware enables it (BCHGENABLESET, reset 0):
  LiFePO4 to 3.50–3.65 V, Li-ion to 4.00–4.45 V, in steps of 50 mV, 32–800 mA in steps of 2 mA
  (6.2.12); its end voltage as reset is 3.60 V, a LiFePO4 one (BCHGVTERM and BCHGVTERMR, reset
  0x02). A cell under 2.9 V is charged at a tenth of the current, for 10 min at the most; then
  the charger stops with its error, cleared by the cable taken out and put in again or by the
  host (6.2.4, 6.2.7, 6.2.12); BCHGVTRICKLESEL moves the threshold to 2.5 V. The cell's NTC,
  10 kΩ and B 3 380 K between 25 and 50 °C (table 12), stops the charger out of its window; the
  cell feeds up to 1 A, the higher of the two limits, as reset (table 16; BCHGISETDISCHARGEMSB,
  reset 0xCF). Each board's settings are in its section.
- **The light**: LED0 and LED1 sink 5 mA at most (table 25), each through its resistor, R17 or R18,
  D3's anodes on VSYS as Nordic asks (6.5); from reset LED0 shows the charger's error and LED1
  lights while it charges (LEDDRV0MODESEL, LEDDRV1MODESEL), with no firmware; the firmware takes
  either for its own patterns.
- **The TWI** on P0.04 and P0.03, R8 and R9 10 kΩ to the rail, VDDIO on the rail; **GPIO0**,
  PMIC_INT, the PMIC's interrupt to P0.00, a P0 pin, which wakes the processor from System OFF;
  GPIO1–4 open, inputs pulled down inside after reset (6.6).
- **The gauge**: the PMIC measures the cell's voltage, current and temperature, and Nordic's fuel
  gauge in the SDK makes the cell's state of them, "comparable to Coulomb counters at a
  significantly lower power consumption" (its introduction); the cell's minus goes straight to
  the ground plane, no resistor in it.
- **Its capacitors** are Nordic's (tables 40–42): C1 1 µF at VBUS, C3 1 µF at VBUSOUT, C5 10 µF at
  VSYS and PVDD — the bucks unused wired as its minimal configuration, VOUT1, VOUT2 and PVDD on
  VSYS, SW1 and SW2 open, VSET1 and VSET2 grounded (figure 58) — C7 2.2 µF at VBAT, C8 100 nF at
  VDDIO.
- **Load switch 2 feeds the sensor**, LSIN2 on the rail and LSOUT2 the net +3V0_SEN: 200 mΩ,
  100 mA, its input from 1.0 V to VSYS (6.4.1, table 23), off from a reset and switched by a
  register over the TWI, no pin of the processor's (6.4). On, the net rises under the switch's
  soft start, 10 mA from a reset: on Zvjozdočka some 2.4 µF, on the net and behind FB1, reach
  3.0 V in some 0.7 ms, within the 0.01–3 ms the ICM-42686-P asks of its supply's rise
  (DS-000639, 3.3.2). Off, it is pulled down through 2 kΩ, RLSPD, once the firmware has set that
  (LDSWCONFIG, 6.4.3.8). At the 0.9 mA a sensor draws at the most it loses 0.2 mV.
  Its own current while on is in no table and is measured on the kit ([`STATUS.md`](STATUS.md),
  *Awaiting measurement*). Load switch 1 is not used, its pins grounded; Povodok, with no
  sensor, has both grounded.
- **From the cell**: running, the PMIC's own 0.8 µA with no buck loaded (IQBAT, table 4); off,
  370 nA, and U8's 1.6 µA, **some 2 µA** in all, Q1's gate leaking 0.1 µA at most (AOS's sheet,
  IGSS).

**U8 and U9, the magnets' switches**, TI DRV5032ZE, Hall switches of open drain, SOT-23: pin 1
VCC, 2 OUT, 3 GND (SLVSDC7H, table 5-1), 100 nF at each VCC (TI: "at least 0.1 µF"). **U8,
magnet A**, VCC on BAT with C9, so that it works with the board off; its OUT on HALL_A, held up
to BAT by R25, 10 kΩ, and on to U2's SHPHLD through Q1. **U9, magnet B**, VCC on the rail with
C10, its OUT, MAG_B, to P0.02, held up by the processor pin's own pull-up, 12–16 kΩ (the
nRF54LM20A datasheet, 11.7.1), some 0.2 mA only while the magnet is held. Both poles, operating
from ±33 to ±63 mT and released from ±30 to ±58 mT (6.6): a strong magnet held at the mark, not a
stray one. The field sampled at 20 Hz (13.3–37), a magnet seen within 75 ms; 1.6 µA each at 3 V,
3.5 µA at most. They sit low in the box at its two opposite sides, each under a mark, some 20 mm
or more from the contact in the lid, whose magnets could otherwise close them.

**Q1, between magnet A's switch and SHPHLD**, AOS's AO3400A, an N-channel MOSFET in SOT-23: pin 1
the gate on BAT, pin 2 the source on HALL_A, pin 3 the drain on SHPHLD (AOS's sheet, Rev 3.1).
U8's output bears its own supply and 0.3 V over it, no more (SLVSDC7H, 6.1), and its supply is the
cell, 2.3–4.45 V; SHPHLD stands at the cable's 5 V while the cable is in. Q1 stands between them.
**With no magnet** U8's output is open and R25 holds HALL_A at BAT: Q1's gate and source are
level, Q1 is off, and SHPHLD stays up at its own pull-up, the cable's voltage on Q1's drain alone,
which bears 30 V. What Q1 leaks, 5 µA at most at 55 °C (IDSS), lifts HALL_A through R25's 10 kΩ
by 0.05 V at most. **With magnet A there** U8 pulls HALL_A low, to 0.3 V at most at 1 mA
(SLVSDC7H, 6.5): Q1's gate then stands 2.0 V and more over its source, down to the cell's cut at
2.3 V, past its threshold of 1.45 V at most at 250 µA, and Q1 is on, under 48 mΩ with 2.5 V on
its gate; SHPHLD follows HALL_A low. U8 then sinks SHPHLD's 0.11 mA, 5.5 V through 50 kΩ, and
R25's 0.45 mA at the cell's highest, under 0.6 mA in all and only while the magnet is held.

**D3, the light**, Lite-On's LTST-C195KGJRKT, red and green in 1.6 × 1.5 mm: pads 1 and 2, the
anodes, on VSYS; pad 3, the green cathode, to U2's LED1; pad 4, the red cathode, to U2's LED0
(Lite-On's sheet, the polarity drawing), each cathode through its resistor, **R17 and R18, 1.5 kΩ**.
U2's drivers hold 5 mA only while their pin keeps 0.5 V (table 25); the resistor takes that from
them, and a driver left so is a switch, as in the open-drain use Nordic gives with a pull-up
resistor (6.5). The current is then VSYS less the forward voltage, over the resistor: some 1 mA
from the LiFePO4 cell at 3.2 V, the forward voltage at 1 mA taken as some 1.8 V, below the
sheet's 2.0 V at 20 mA; some 2 mA on the cable, whose VBUS is VSYS's supply (6.1.1). A fifth of
the light's current on the cell, and so of what its blinks take, and some fifth of its
brightness, 25–35 mcd at 20 mA (Lite-On's sheet): seen indoors, faint in the sun, and less to
startle an animal. The value is settled by eye on the kit.

**J2, the cell**, JST S3B-PH-SM4-TB, three pins: BAT, GND and NTC, in the order of the cell's
lead.

**The SWD pads**, Tag-Connect's TC2030-NL footprint for its TC2030-CTX-NL cable: six pads at
1.27 mm and three alignment holes, no part: 1 the rail, 2 SWDIO (U1 J3), 3 NRESET (U1 G2), 4
SWDCLK (U1 K3), 5 GND, 6 unconnected, SWO (Tag-Connect's TC2030-CTX sheet). No paste on its pads,
no track or via in its keep-out (the TC2030-IDC-NL footprint's notes). The cable's other end,
ARM's 10-pin Cortex connector, goes on the development kit's Debug out, P13, which programs an
outside board when the 10-pin's pin 3 is grounded (the kit's guide, 3.3, table 12) — the board fed
by its own cell or cable, its rail within the 1.8–3.6 V the kit asks, the cable 10 cm at the most
(the same, 3.3). SWD serves
the first programming and the bench; after it the firmware comes over USB through the contact.

**TP1–TP3, the test pads**, bare copper for a probe: TP1 VSYS and TP3 VBUS on every board; TP2
+3V0_SD on the Belka and Kryska.

## U1 — the module

The pads and the nRF54LM20A's pins they carry are from Fanstel's BM20C series specification,
version 1.00, the pin table, each checked in its BM20 and WM20 columns, so that the wiring holds
for the BM20F, the BM20M and the WM02C20C alike, every module of the series on the same land;
the WM02C20C's own specification, draft 0.82, gives its footprint as compatible with the BM20C
series. The crystals, the antenna, the DC/DC inductors and the chip's decoupling are inside the
module.

| pad | pin | the Belka | Kryska | Povodok |
|---|---|---|---|---|
| B8, C7, C8 | VDD | +3V0 | +3V0 | +3V3 |
| H7 | VBUS | VBUS_MOD, U2's VBUSOUT; C4 10 µF at the pad | the same | the same |
| G7, G6 | D+, D− | USB_DP, USB_DM: J1 pins 2 and 4, straight; D2 at the contact; a 90 Ω pair, short and straight, nothing in series: "The data line does not need serial resistors", the chip setting its own 45 Ω by the TXRTUNE resistor inside the module (the nRF54LM20A datasheet v1.0, 8.27.1) — Fanstel's evaluation board's 33 Ω left out | the same | the same |
| J3, K3 | SWDIO, SWDCLK | the SWD pads 2 and 4 | the same | the same |
| G2 | /Reset | NRESET, the SWD pad 3; its pull-up inside the chip | the same | the same |
| C3 | P3.04 | IMU_SCK, U7 pin 13; a clock pin (table 83) | the same | open |
| H2 | P3.05 | IMU_SDI, U7 pin 14 | the same | open |
| C9 | P3.07 | IMU_SDO, U7 pin 1 | the same | open |
| D7 | P3.02 | IMU_CS, U7 pin 12; R11 100 kΩ to +3V0_SEN | the same | open |
| E6 | P3.01 | IMU_INT1, U7 pin 4 | the same | open |
| K5 | P3.00 | IMU_CLKIN, U7 pin 9 through R23 1 kΩ | the same | open |
| A7 | P3.03 | SD_CLK, J3 pin 5; a clock pin (table 83) | SD_CLK, U3 pad 3 | open |
| D4 | P3.08 | SD_DI, J3 pin 3 | SD_DI, U3 pad 5 | open |
| K7 | P3.09 | SD_DO, J3 pin 7 | SD_DO, U3 pad 6 | open |
| K2 | P3.10 | SD_CS, J3 pin 2 | SD_CS, U3 pad 2 | open |
| D8 | P3.06 | SD_EN, U6 EN (3), held low inside U6 by 500 kΩ | the same | open |
| C2 | P0.04 | SCL, U2 pin 14; R8 10 kΩ to the rail | the same | the same |
| E7 | P0.03 | SDA, U2 pin 13; R9 10 kΩ to the rail | the same | the same |
| A5 | P0.00 | PMIC_INT, U2's GPIO0; wakes the chip from System OFF | the same | the same |
| A6 | P0.02 | MAG_B, U9 pin 2; wakes the chip from System OFF | the same | the same |
| F4 | P1.04 | CODE0: R26 1.0 kΩ to +3V0 or R27 1.0 kΩ to GND (*The board's code*) | CODE0: R27 to GND | open |
| F6 | P1.05 | CODE1: R28 1.0 kΩ to +3V0 or R29 1.0 kΩ to GND | CODE1: R29 to GND | open |
| A1, A9, B1, B7, B9, C1, D1, E1, F1, G1, H1, H8, J1, K1 | GND | each to the plane | the same | the same |

Joined: 40 pads of 90 on the Belka, Zvjozdočka and Kryska, 27 on Povodok. **Left open:**
P1.04–P1.14 on Povodok, unconnected on the WM02C20C, whose nRF7002 they control inside the module,
and P1.06–P1.14 on the BM20F and the BM20M; A2, which feeds the power amplifier of the BM20NE and
BM20XE alone; NFC (C4, A8) and every other GPIO, each left as from the reset, an input with its
buffer disconnected (PIN_CNF, reset 0x00000002, 8.9.8.10), as the datasheet asks of a pin not
used as an input (8.9.1).

**Why the pins are where they are**: a peripheral takes its pins on one port (8.9.3); SCK and SCL
sit on clock pins (tables 79 and 83) — P3 has two, P3.04 for the sensor's clock and P3.03 for the
card's; PMIC_INT and magnet B are on P0, since P2's pins cannot wake the chip from
System OFF (table 41); the sensor and the memory are on SPIM21 and SPIM20 in the peripheral
domain, whose clock runs from 127 kHz, under the 400 kHz a card asks at its identification, up to
8 Mbit/s (11.19.1); none of the pins clashes with what Nordic's development kit uses for itself
(its guide v0.7.0, tables 1–4 and 10).

**The antenna**: the module sits at the board's edge, its antenna over a place with no copper on
either layer, no ground plane under it and no metal within 30 mm of it, no signal line run under
the module where it can be helped; the BM20M's antenna area 3.7 mm long, past its shield of
10.3 mm (Fanstel's BM20C specification v1.00, *Mounting BM20C on the Host PCB* and *Notes on
Antenna and PCB Layout*). Each board's end is sized to its module: the BM20F's 15.2 mm width at its
antenna, the BM20M's 10.0 × 14.0 mm, the WM02C20C's 24.0 mm of length.

### The board's code

One firmware runs on the Belka, Zvjozdočka, Ugoljok and Kryska, and tells them apart by two pins,
P1.04 on F4, CODE0, and P1.05 on F6, CODE1, each tied by 1.0 kΩ to +3V0 or to ground. The Belka's
board has the four pads, R26–R29, two of them fitted on each unit; Kryska's has its two to ground.

| code | CODE1, P1.05 | CODE0, P1.04 | the unit | fitted | the charge |
|---|---|---|---|---|---|
| 0 | ground | ground | Kryska | R27, R29 | 32 mA |
| 1 | ground | +3V0 | the Belka | R26, R29 | 300 mA |
| 2 | +3V0 | ground | Zvjozdočka | R27, R28 | 300 mA |
| 3 | +3V0 | +3V0 | Ugoljok | R26, R28 | 300 mA |

The firmware reads each pin twice at its start, with the chip's pull-up and with its pull-down,
12–18 kΩ (the nRF54LM20A datasheet v1.0, 11.7.1, RPU and RPD). Against either, 1.0 kΩ holds the
pin at 0.92 or 0.08 of the rail, beyond VIH, 0.7 of it, and VIL, 0.3: a tied pin reads the same
both times, a pin tied to nothing follows the pull, and the code is not taken. The pins are then
left as from the reset, disconnected, and no current flows through the resistors. By the code the
firmware sets the charge current and the kind the unit gives in 64/0
([`FIRMWARE.md`](FIRMWARE.md), *The PMIC*); with no code it charges at 32 mA, the nPM1300's least,
and tells Zvjozdočka by her sensor.

## The Belka

The BM20F, a LiFePO4 cell, the sensor and the card; U2 the nPM1300, its bucks unused.

| net | from | to | capacitors |
|---|---|---|---|
| VBUS | J1 pins 1 and 5, the contact | D1, the TVS; U2 VBUS (21); TP3 | C1 1 µF and C2 100 nF at U2 |
| VBUS_MOD | U2 VBUSOUT (22) | U1 VBUS (H7), the processor's USB supply | C3 1 µF at U2; C4 10 µF at H7 |
| VSYS | U2 VSYS (20), with PVDD (4), VOUT1 (1) and VOUT2 (32) | U5 IN (4) and EN (3); U6 IN (4); D3's anodes; TP1 | C5 10 µF and C6 100 nF at U2; C13 1 µF at U5's input; C16 1 µF at U6's input |
| BAT | the cell's plus through J2 | U2 VBAT (19); U8 VCC (1); Q1's gate (1); R25 | C7 2.2 µF at U2; C9 100 nF at U8 |
| NTC | the cell's thermistor through J2 | U2 NTC (18) | — |
| +3V0 | U5 OUT (1) | U1 VDD (B8, C7, C8); U2 LSIN2 (30); U9 VCC (1); U2 VDDIO (12); R8, R9; R26 and R28, where fitted; the SWD pad 1 | C14 1 µF and C15 100 nF at U5; C11 100 µF and C12 100 nF at U1; C10 100 nF at U9; C8 100 nF at U2's VDDIO |
| +3V0_SD | U6 OUT (1), its EN (3) from P3.06 | J3 VDD (4); R12–R16; TP2 | C17 1 µF and C18 100 nF at J3 |
| +3V0_SEN | U2 LSOUT2 (31), the PMIC's load switch 2, from +3V0 | FB1; U7 VDDIO (5); R11 | C25 100 nF at U7's VDDIO; the pad of C19, TDK's, left empty — Zvjozdočka's |
| +3V0_IMU | FB1, the ferrite bead, from +3V0_SEN | U7 VDD (8) | C20 1 µF and C22 100 nF at U7; the pads of C21, C23 and C24, TDK's set, left empty — Zvjozdočka's |
| CODE0, CODE1 | U1 F4 (P1.04), F6 (P1.05) | R26 to +3V0 or R27 to GND; R28 to +3V0 or R29 to GND: the Belka R26 and R29 (*The board's code*) | — |
| GND | one plane | every ground below; the cell's minus through J2 | — |

**U5 and U6, the LDOs**, TI TPS7A2030PDQNR, 3.0 V, X2SON of 1 × 1 mm: 1 OUT, 2 GND, 3 EN, 4 IN,
5 the thermal pad, joined to GND on the top layer beside pin 2, no via (SBVS338H, the pin
functions). U5 has IN and EN on VSYS and runs always: the module, the sensor through the PMIC's
load switch 2, magnet B's switch,
the PMIC's VDDIO and the pull-ups; U6 has IN on VSYS and EN from P3.06, held low by 500 kΩ inside
it until the processor drives it, and feeds the card alone. Each has 1 µF at its input, C13 and
C16, against TI's 0.47 µF effective at the least (SBVS338H, 5.3, note 2), U6 standing by the card,
away from U2's C5. Each gives 300 mA, limited at
360–730 mA; 6.5 µA of its own, 8.5 µA at most at 25 °C, 0.07 µA disabled; in dropout 140 mV at
most at 300 mA. Disabled, each discharges its output through 150 Ω; each starts in
750–1 150 µs (tSTR). On the cable VSYS stands near VBUS, 5 V: U6 at the card's 100 mA loses
(5.0 − 3.0) V × 0.1 A = 0.2 W, some 33 °C over its board at 166.1 °C/W (SBVS338H, 5.4).

**The charge**, set by the firmware: **3.50 V**, for the LiFePO4 cell's life, 93.2 % of its
capacity against 98.3 % at 3.61 V (TI's SLUAAR1, table 2-1); **300 mA**, under the LFP103042's
standard 360 mA ([`PARTS.md`](PARTS.md)), set once the firmware has read the board's code, 32 mA
before it; the USB input raised to 500 mA, the charge and the
board's load within it. The cell is used down to 3.1 V, where the firmware switches the unit off;
the cell's own board cuts it at 2.3 V.

**From the cell**, the board's supply: running, U2's 0.8 µA, U5's 6.5 µA, U6's 0.07 µA and the
Hall switches' 3.2 µA, **some 10.6 µA**; off, **some 2 µA** (*U2*).

### U7 — the motion sensor

**One land for three sensors**, LGA-14 of 2.5 × 3 mm at a pitch of 0.5 mm, pads of 0.25 × 0.475 mm
on all three (DS13510 Rev 4, figure 33; DS14623 Rev 3, figure 31; DS-000639 v1.0, 10.2): **ST's
LSM6DSV16X** for the classic build, **ST's LSM6DSV320X** for the hoof, **TDK's ICM-42686-P** for the
industrial one, Zvjozdočka, the ICM-42688-P on the ICM's fitting as an option; the firmware tells
them by WHO_AM_I. **Fitted**: the Belka with the LSM6DSV16X, Ugoljok with the LSM6DSV320X, Kryska
with the LSM6DSV320X alone; the ICM is Zvjozdočka's alone, a Belka with an ICM being a Zvjozdočka.
The pins (DS13510, tables 2 and 23; DS-000639, table 10); the LSM6DSV320X's are the LSM6DSV16X's, by
name and use (DS14623 Rev 3, table 2):

| pin | LSM6DSV16X | ICM-42686-P | net |
|---|---|---|---|
| 1 | SDO | AP_SDO | IMU_SDO, P3.07 |
| 2, 3 | SDx, SCx: "Connect to Vdd_IO or GND" | RESV: "No Connect or Connect to GND" | GND |
| 4 | INT1 | INT1 | IMU_INT1, P3.01 |
| 5 | Vdd_IO | VDDIO | +3V0_SEN, C25 100 nF |
| 6 | GND | GND | GND |
| 7 | GND | RESV: "Connect to GND" | GND |
| 8 | Vdd | VDD | +3V0_IMU |
| 9 | INT2, the reference | INT2 / FSYNC / CLKIN | IMU_PIN9, through R23 1 kΩ to IMU_CLKIN, P3.00 |
| 10 | OCS_Aux: "Connect to Vdd_IO or leave unconnected" | RESV: "No Connect or Connect to GND" | open |
| 11 | SDO_Aux: "Connect to Vdd_IO or leave unconnected", a pull-up inside | RESV: "Connect to GND" | IMU_PIN11, R24 0 Ω to GND with an ICM alone |
| 12 | CS | AP_CS | IMU_CS, P3.02; R11 100 kΩ to +3V0_SEN |
| 13 | SCL / SPC | AP_SCLK | IMU_SCK, P3.04 |
| 14 | SDA / SDI | AP_SDI | IMU_SDI, P3.05 |

**R24**, 0 Ω, is fitted on Zvjozdočka alone, its pads empty on the Belka; Kryska has no R24, pin
11 open. **R23**, 1 kΩ in pin 9's line, guards the processor's pin: every sensor holds pin 9 low as
an output after its reset — the LSMs' INT2 "output forced to ground" (DS13510, table 23; DS14623,
table 25), the ICM-42686-P's an open-drain output — so a sensor reset while the line is driven
meets 3 mA at most; with the pin's input capacitance, under 10 pF (DS-000639, table 4), it slows
an edge by 10 ns at most, against the 5–500 ns CLKIN allows (table 8).

**FB1**, Murata's BLM18PG121SN1D, 120 Ω ±25 % at 100 MHz, 2 A, 50 mΩ at most (Murata's catalog
C31E12) — some 45 µV at the most a sensor draws, the LSM6DSV320X's 0.9 mA — from +3V0_SEN to
+3V0_IMU,
with C19 100 nF at its input and C20, C21 1 µF, C22, C23 100 nF and C24 1 nF at the sensor's VDD,
against TDK's 2.2 µF and 0.1 µF (table 11) and ST's 100 nF at each supply pin (DS13510 and DS14623,
table 2). **TDK's set — C19, C21, C23 and C24 — is fitted on Zvjozdočka alone**, its pads empty on
the Belka, which keeps ST's, C22 at VDD and C25 at VDDIO, as Kryska does, and on both **C20, 1 µF,
at VDD besides**, a margin over ST's 100 nF. Zvjozdočka's two 1 µF, X7R in
0805, keep some 2.0 µF at 3.0 V, where the basic 2.2 µF, X5R in 0603, keeps some 1.3 µF at 3.5 V
(*The capacitors*). **R11** keeps the sensor off the bus while the processor is held in reset or
programmed; at 100 kΩ it draws some 15 µA on average while the sensor is read at 32 kHz, its CS low
some half of the time.

**The sensor's supply is switched** by the PMIC's load switch 2 (*U2*): +3V0_SEN carries the
sensor's VDDIO, the bead to its VDD and R11, so that with the switch off the sensor draws nothing
and nothing feeds it. It is on while the unit is awake and off while it sleeps. Before it goes
off the firmware drives the processor's lines to the sensor low — SCK, SDI, CS and pin 9's
reference — and leaves SDO and INT1 without a pull-up, so that no line stands above the supply
of the part it goes to; on again, it waits the sensor's start, the LSM6DSV16X's gyroscope 30 ms
(DS13510 Rev 4, table 4, Ton), and writes the sensor's registers anew, as at a start.

For the firmware: on the ICM-42686-P, INT1 is an open-drain output after reset (INT_CONFIG, reset
0x00), set to push-pull before the data-ready is awaited; pin 9 is INT2 after reset (INTF_CONFIG5,
PIN9_FUNCTION 00), and the clock is driven onto it only once it is set to CLKIN. On the LSM6DSV16X,
pin 9 is driven only once the ODR-triggered mode is set (DS13510, 6.6), and the pull-ups of pins 10
and 11 are left on, pin 11 open. On the LSM6DSV320X pin 9 is never driven: the sensor runs on its
own clock and keeps its INT2. Pin 9 is wired through R23 on every board, so that each can take a
steered sensor again, and is driven by none now: every sensor runs on its own clock at its fastest
and its samples are filtered onto the grid ([`FIRMWARE.md`](FIRMWARE.md), *The sensor and its
clock*).

**The axes are the same on all three.** Seen from above, the package 3 mm wide and 2.5 mm high, its
pin 1 at the top left and pins 1–4 down its left side (DS13510 Rev 4, figure 33; DS14623 Rev 3,
figure 31; DS-000639 v1.0, 10.2): **+X to the right, along the 3 mm side; +Y up; +Z out of the
package's top** — ST's figure 5 in both its sheets and TDK's figure 16, the ICM-42688-P's alike
(DS-000347 v1.9, figure 16), draw the same axes, the pin 1 mark at the corner of the least X and
the most Y. Lying flat, top up, either reads +1 g on Z
(DS-000639, 4.7; AN5763 Rev 4, figure 14 and table 38, case (e)); a turn is positive by the
right-hand rule on all, as their figures draw it. So a record's x, y, z are the same on every
build, and the firmware takes them as the sensor gives them, nothing remapped. When the board is
drawn, U7 sits square to its edges and its X and Y are drawn on the silkscreen beside it, so that
the box's label can show them.

### J3 — the card

**Megastar's ZX-TF-281.6J**, a microSD slot with a lid sliding to lock in a steel shell, eight
contacts and four shell pads, no card-detect switch (its drawing), with U6, R12–R16, C16, C17 and
C18. The card works in SPI mode; the contacts by ATP's microSD sheet, table 2-0:

| pin | the card's | net |
|---|---|---|
| 1 | DAT2, unused | R12 100 kΩ to +3V0_SD |
| 2 | CD/DAT3 — CS | SD_CS, P3.10; R13 100 kΩ to +3V0_SD |
| 3 | CMD — DI | SD_DI, P3.08; R14 100 kΩ to +3V0_SD |
| 4 | VDD | +3V0_SD; C17 1 µF and C18 100 nF |
| 5 | CLK | SD_CLK, P3.03, a clock pin |
| 6 | VSS | GND |
| 7 | DAT0 — DO | SD_DO, P3.09; R15 100 kΩ to +3V0_SD |
| 8 | DAT1, unused | R16 100 kΩ to +3V0_SD |
| shell | — | GND |

**The pull-ups**, 10–100 kΩ on CMD and DAT "to prevent bus floating" (the bus's line load, as
ATP's sheet gives it, table 4-4; the SD Association's simplified specification leaves that table
out), on +3V0_SD, not +3V0: "during power down, DAT, CMD, and CLK should be disconnected or driven
to logical 0" (the Physical Layer Simplified Specification 9.10, 6.4.1.5), so that a card switched
off is not fed through its lines; they draw nothing then. **U6 sits beside the slot**, its C17 and
C18 at pin 4. The card in SPI mode draws up to 100 mA, averaged over a second (ATP, 4.1–4.2).
U6 starts in 750–1 150 µs (tSTR), within the ramp of 0.1–35 ms the card asks (6.4.1.4); switched
off, it takes 1.1 µF below 0.5 V through its 150 Ω in some 0.30 ms, 165 µs × ln 6, against the
1 ms asked (6.4.1.3).

For the firmware: P3.03, P3.08 and P3.10 low or disconnected before EN falls; the card kept off
for 10 ms, its own capacitance unknown; after EN rises, 1 ms, then 74 clocks with CS high, then
CMD0 with CS low for SPI mode (6.4.1.1); the card known by its answer, the slot having no switch.
No ESD parts on the card's lines: the slot sits inside the closed box. In SPI mode a card of up
to 2 TB is read, SDSC, SDHC and SDXC — "SPI Mode is not supported by SDUC cards" (7).

## Zvjozdočka

The Belka's board, its parts and nets the same: TDK's ICM-42686-P on U7's land, the ICM-42688-P an
option, with R24 and TDK's set fitted, C19, C21, C23 and C24, whose pads the Belka leaves empty
(*U7*, above); her board's code R27 and R28, where the Belka has R26 and R29 (*The board's code*).

## Kryska

The BM20M, the sensor's land and the SD NAND, U3, on the Belka's card's pins and switched
supply, U6; U2 the nPM1300, its bucks unused, and U5, the board's LDO, both as the Belka's
([`kryska/`](kryska/README.md), *The way taken*).

| net | from | to | capacitors |
|---|---|---|---|
| VBUS | J1 pins 1 and 5, the contact | D1, the TVS; U2 VBUS (21); TP3 | C1 1 µF and C2 100 nF at U2 |
| VBUS_MOD | U2 VBUSOUT (22) | U1 VBUS (H7) | C3 1 µF at U2; C4 10 µF at H7 |
| VSYS | U2 VSYS (20), with PVDD (4), VOUT1 (1) and VOUT2 (32) | U5 IN (4) and EN (3); U6 IN (4); D3's anodes; TP1 | C5 10 µF and C6 100 nF at U2; C13 1 µF at U5's input; C16 1 µF at U6's input |
| BAT | the cell's plus through J2 | U2 VBAT (19); U8 VCC (1); Q1's gate (1); R25 | C7 2.2 µF at U2; C9 100 nF at U8 |
| NTC | the cell's thermistor through J2 | U2 NTC (18) | — |
| +3V0 | U5 OUT (1) | U1 VDD (B8, C7, C8); U2 LSIN2 (30); U9 VCC (1); U2 VDDIO (12); R8, R9; the SWD pad 1 | C14 1 µF and C15 100 nF at U5; C11 100 µF and C12 100 nF at U1; C10 100 nF at U9; C8 100 nF at U2's VDDIO |
| +3V0_SEN | U2 LSOUT2 (31), the PMIC's load switch 2, from +3V0 | FB1; U7 VDDIO (5); R11 | C25 100 nF at U7's VDDIO |
| +3V0_IMU | FB1, from +3V0_SEN | U7 VDD (8) | C20 1 µF and C22 100 nF at U7's VDD: ST's 100 nF (DS14623 Rev 3, table 2) and 1 µF besides |
| +3V0_SD | U6 OUT (1), its EN (3) from P3.06 | U3 VCC (8); R12–R16; TP2 | C29 2.2 µF and C18 100 nF at U3 |
| CODE0, CODE1 | U1 F4 (P1.04), F6 (P1.05) | R27 and R29 to GND, the code 0 (*The board's code*) | — |
| GND | one plane | every ground below; the cell's minus through J2 | — |

**U5, the LDO**, the Belka's TPS7A2030 on VSYS, always on (*The Belka*): the module, the sensor
through the PMIC's load switch 2, magnet B's switch, the PMIC's VDDIO and the pull-ups; U6 feeds
the SD NAND alone. In dropout U5 loses 140 mV at most at 300 mA (SBVS338H), Kryska's load far
under that: +3V0 holds 3.0 V down to a cell little over it and follows the cell below.

**The charge**, the Belka's **3.50 V**, at 32 mA, the nPM1300's least, between 0 and 45 °C by the
cell's NTC; the cell, LiFePO4, used down to 3.1 V as the Belka's ([`kryska/`](kryska/README.md)).

**From the cell**, the board's supply, as the Belka's: running, **some 10.6 µA**; off, **some
2 µA** (*U2*).

### U7 — the motion sensor

The Belka's land, *U7* above, fitted with ST's LSM6DSV320X alone, and its supply as ST asks it,
100 nF at each supply pin (DS14623 Rev 3, table 2), with 1 µF at VDD besides, as the Belka's:
the PMIC's load switch 2 and +3V0_SEN, FB1, C20 and C22 at VDD, C25 at VDDIO, R11 and R23,
pin 9 wired as on every board; pin 11 open, no R24
— C19, C21, C23 and C24, which
TDK's ICM asks, left out. **J2** is a
JST SH of 1.0 mm, three pins, SM03B-SRSS-TB or a like one, 5.0 × 4.25 × 2.9 mm, its pins at 1.0 mm
(JST's SR/SZ catalog), on the bottom beside the cell, out of the strip the cell leaves free towards
the antenna; the cell comes with its SH plug and its NTC.

### U3 — the SD NAND

**CS's CSNP1GCR01-BOW**, an SD NAND of 1 Gbit — NAND flash and an SD controller in one package,
its bad blocks and its ECC its own — LGA-8 of 8 × 6 × 0.75 mm (C2691593), in the Belka's card's
place: the same pins on SPIM20 in SPI mode, the same supply switched by U6 and the same pull-ups,
so that the Belka's firmware serves it as its card (its sheet, V1.1, 1.1–1.2). Beside the module's
body, never under its antenna. The pads by the same sheet, 2.1, in SPI mode:

| pad | name | net |
|---|---|---|
| 1 | SDD2, reserved | R12 100 kΩ to +3V0_SD |
| 2 | CD/SDD3 — CS | SD_CS, P3.10; R13 100 kΩ to +3V0_SD |
| 3 | SCLK | SD_CLK, P3.03, a clock pin |
| 4 | VSS | GND |
| 5 | CMD — DI | SD_DI, P3.08; R14 100 kΩ to +3V0_SD |
| 6 | SDD0 — DO | SD_DO, P3.09; R15 100 kΩ to +3V0_SD |
| 7 | SDD1, reserved | R16 100 kΩ to +3V0_SD |
| 8 | VCC | +3V0_SD; C29 2.2 µF and C18 100 nF |

Its reference design asks pull-ups of 10–100 kΩ on CMD and every data line, 2.2 µF on VCC and
0–120 Ω in the clock, here none (6). It works from −30 to +85 °C and draws 150–200 µA standing,
15–25 mA at work (3; 4): **U6 switches it off** between the records as the Belka's card, so that
the standing current is paid only while one runs, and the pull-ups sit on +3V0_SD for the card's
reason (*J3*, above). U6, C16 and the resistors are the Belka's; C29 is the SD NAND's own 2.2 µF,
where the card has its 1 µF.

## Povodok

The WM02C20C, a LiFePO4 cell as the Belka's; U2 the nPM1300, its bucks unused; neither sensor nor
memory, U6, U7, J3 and their parts not on the board.

| net | from | to | capacitors |
|---|---|---|---|
| VBUS | J1 pins 1 and 5, the contact | D1, the TVS; U2 VBUS (21); TP3 | C1 1 µF and C2 100 nF at U2 |
| VBUS_MOD | U2 VBUSOUT (22) | U1 VBUS (H7) | C3 1 µF at U2; C4 10 µF at H7 |
| VSYS | U2 VSYS (20), with PVDD (4), VOUT1 (1) and VOUT2 (32) | U5 VIN (10) and EN (1); D3's anodes; TP1 | C5 10 µF and C6 100 nF at U2; C13 10 µF at U5's VIN |
| BAT | the cell's plus through J2 | U2 VBAT (19); U8 VCC (1); Q1's gate (1); R25 | C7 2.2 µF at U2; C9 100 nF at U8 |
| NTC | the cell's thermistor through J2 | U2 NTC (18) | — |
| U5_LX1, U5_LX2 | U5 LX1 (9) and LX2 (7) | L1, one end each | — |
| U5_CFG3 | U5 CFG3 (5) | R19 to GND | — |
| +3V3_U5 | U5 VOUT (6) | FB2 | C14 and C26 10 µF and C15 100 nF at U5's VOUT |
| +3V3 | FB2 | U1 VDD (B8, C7, C8); U9 VCC (1); U2 VDDIO (12); R8, R9; the SWD pad 1 | C11 100 µF and C12 100 nF at U1; C10 100 nF at U9; C8 100 nF at U2's VDDIO |
| GND | one plane | every ground below; U5 SEL (2), CFG1 (3), CFG2 (4), GND (8) and its thermal pad; the cell's minus through J2 | — |

**U5, the buck-boost**, TI's TPS63900DSKR, in WSON-10 of 2.5 × 2.5 mm at 0.5 mm with a thermal
pad: 1 EN, 2 SEL, 3 CFG1, 4 CFG2, 5 CFG3, 6 VOUT, 7 LX2, 8 GND, 9 LX1, 10 VIN, the pad on GND;
EN, SEL and the CFG pins never left open (SLVSET3D, table 5-1). It reads its CFG pins once as it
starts (7.3.6): **3.3 V by R19, 16.2 kΩ** on CFG3 with SEL low (table 7-3, ±1 % and ±200 ppm/°C
or better), and CFG1 and CFG2 on GND, table 7-2's 0 Ω: the input current unlimited, the second
voltage, 1.8 V, never selected. EN on VSYS, high from 1.2 V (6.5): it runs while VSYS is above
its UVLO, 1.75 V (7.3.2), and starts in some 3.9 ms (table 7-1). It gives 0.4 A from an input of
2.0 V and more, of 1.8–5.5 V (6.3), regulating below, at and above its output in one mode (7.1),
so the LiFePO4 cell's 3.1–3.5 V round 3.3 V is never a dropout. **Its load, every part at its
most at once**, is some 283 mA: the nRF7002's 270 mA, the peak Fanstel measured at 3.3 V (the
WM02C's specification v1.00; 260 mA sending at its full power at 5 GHz, MCS7, in its product
specification v1.1, key features), the module's radio 10.9 mA sending at +8 dBm and its
processor 2.4 mA at 128 MHz (the nRF54LM20A's datasheet v1.0, 11.2.1); the module bears
1.7–3.5 V and its nRF7002 asks 2.9 V at the least ([`PARTS.md`](PARTS.md), *Povodok*). A step of
0 to 300 mA in 1 µs from 3.3 V holds the output between some 3.18 and 3.42 V (figure 8-26).
**From the cell** at its 3.1 V the load asks some 335 mA, at some 90 % (figure 8-7), under the
1 A the PMIC lets the cell give (`dischg-limit-microamp`, [`FIRMWARE.md`](FIRMWARE.md), *The
PMIC*). **On the cable** it brings VBUS's 5 V down at some 88 % (figure 8-7): some 0.13 W at the
load held, some 8 °C over the air at 64.6 °C/W (6.4). **VSYS's highest** is VBUS's up to the
PMIC's cut, 5.5 V typical with no limits given (*U2*); a USB charger holds VBUS at 4.75–5.5 V
at its connector (USB 2.0 and 3.1, as TI's SLVSE24C gives them, 8.2.4.2): the TPS63900's highest
recommended input, 0.4 V under its 5.9 V at the most (6.1); only a charger outside the standard
brings more, up to the cut. Fanstel feeds the module on its own boards from a 3.3 V regulator of
300 mA (the WM02C's specification).

**L1, 2.2 µH**, TI's value, saturating at 2 A at the least with the input current unlimited
(6.3): Murata's DFE252012F-2R2M, 3.3 A and 82 mΩ, in TI's own curves (table 8-5); here its
sibling **DFE252012P-2R2M=P2**, in the same 2.5 × 2.0 × 1.2 mm: 3.0 A at the least by saturation,
2.2 A by heat and 84 mΩ at the most (Murata's DFE252012P sheet, its standard part numbers), some
1.9 times U5's 1.6 A peak. **C13, 10 µF**, at VIN, and **C14 and C26, 10 µF each**, at VOUT,
with C15 nearest it (*The capacitors*). The capacitors at U5's pins first, the coil after them,
both loops short and wide on the top layer (10.1); CFG3's track short, the pin bearing 10 pF at
the most (6.3).

**FB2 and C11, the module's filter.** Fanstel asks a supply "free of AC ripple", and for a
noisy one "a ferrite in series connection and a bypass capacitor to ground of at least 47uF
directly at the module" (the BM20C specification v1.00, *Design Notes* (2)): FB2, Murata's
BLM18PG121SN1D as FB1, 2 A and 50 mΩ at most (*U7*), some 14 mV at 283 mA, and C11,
100 µF keeping some 47 µF at 3.3 V (*The capacitors*), at U1's VDD.

**The charge**, LiFePO4 as the Belka's: 3.50 V, at 200 mA until the cell is chosen with the box,
and the unit switched off under 3.10 V ([`FIRMWARE.md`](FIRMWARE.md), *The PMIC*); the USB input
raised to 900 mA at the start, 990 mA at the limit's worst (the nPM1300's specification,
IBUSLIMACC), under the contact's 1 A a pin, the Wi-Fi's peaks and the charge within it. **The
cable switches it on**: VBUS takes U2 out of ship mode, and Povodok starts.

**From the cell**, the board's supply: running, U2's 0.8 µA, U5's 0.075 µA (1 µA at most, 6.5)
and the Hall switches' 3.2 µA, **some 4 µA**; off, **some 2 µA** (*U2*).

## The capacitors

Each is chosen by the capacitance it keeps at the highest voltage it sees: a ceramic capacitor
loses part of it under a DC voltage, the more the smaller its case and the lower its rating. The
losses are read from Samsung's DC-bias curves at 25 °C, on each part's page at
[weblib.samsungsem.com](https://weblib.samsungsem.com/mlcc/mlcc-ec-data-sheet.do?partNumber=CL31A107MQHNNNE);
every part is a basic one at JLCPCB.

| part | refs | the highest voltage | kept |
|---|---|---|---|
| 100 µF 6.3 V X5R 1206, Samsung CL31A107MQHNNNE | C11, the module's VDD | 3.3 V; 3.0 V | 49.2 µF at 3.0 V, some 47 µF at 3.3 V (its data sheet's DC-bias graph); 1.6 mΩ at 100 kHz |
| 10 µF 50 V X5R 1206, Samsung CL31A106KBHNNNE | C5 VSYS; C4 the module's VBUS; Povodok's C13, C14 and C26, at its U5 | 5.5 V, VBUS's cut | some 6.9 µF at 5.5 V (its data sheet's DC-bias graph), a larger case and a higher rating than Nordic's 0603 of 25 V (table 40) |
| 2.2 µF 16 V X5R 0603, Samsung CL10A225KO8NNNC | C7, VBAT; C29, Kryska's SD NAND | 3.50 V on LiFePO4, 4.45 V at most; 3.0 V on C29 | some 1.3 µF at 3.50 V and 1.1 µF at 4.45 V (its data sheet's DC-bias graph): Nordic's own case and rating, 0603 of 16 V (table 42), so its loss too |
| 1 µF 50 V X7R 0805, Samsung CL21B105KBFNNNE | C1, C3, C16, C17, C20, C21; C13 and C14 on the Belka and Kryska | 5.5 V | 98 % at 5 V |
| 100 nF 50 V X7R 0402, Samsung CL05B104KB54PNC | C2, C6, C8–C10, C12, C15, C18, C19, C22, C23, C25 | 5.5 V | some 88 % at 5.5 V, 90 % at 5 V (its data sheet's DC-bias graph) |
| 1 nF 50 V X7R 0402 | C24, nearest the sensor's VDD | 3.0 V | 1 nF |

The 100 µF in 1206 keeps half its value, and has no leakage, which a polymer capacitor of the same
value has on an always-on rail. The TPS7A2030 asks 1 µF at the input and an effective
0.47–200 µF at the output, of 100 mΩ at most (SBVS338H, the recommended operating conditions):
its rail carries some 101 µF, some 50 µF kept. Povodok's TPS63900 asks an effective 5 µF at the
least at its input and 10 µF at its output, 22 µF its nominal, no upper limit at either
(SLVSET3D, 6.3, 8.2.2.3 and 8.2.2.4): C13 at the input, 10 µF, keeps some 6.9 µF at 5.5 V; C14
and C26 at the output, 10 µF each, more at 3.3 V, 13.8 µF and more together; FB2 parts the
module's 100 µF from it. **A 100 nF in 0402 beside every
larger capacitor, nearest the pin**: the smaller case has the smaller series inductance and keeps
the impedance down where the larger one has turned inductive. Each has its own via to the ground
plane.

## The bill of materials

B is the Belka, Z Zvjozdočka, K Kryska, P Povodok: ✓ fitted, — not on that board, or its pads left
empty. At JLCPCB,
*basic*, *preferred* or *extended*.

| ref | part | value | package | at JLCPCB | B | Z | K | P |
|---|---|---|---|---|---|---|---|---|
| U1 | Fanstel BM20F; BM20M; WM02C20C | the nRF54LM20A module; with the nRF7002 | LGA-90, 10 × 20.8 mm, 15.2 at the antenna; 10.0 × 14.0 mm; 10.0 × 24.0 mm | Fanstel | BM20F | BM20F | BM20M | WM02C20C |
| U2 | Nordic nPM1300-QEAA | the PMIC | QFN32, 5 × 5 mm | extended, C7501206 | ✓ | ✓ | ✓ | ✓ |
| U3 | CS CSNP1GCR01-BOW | SD NAND, 1 Gbit | LGA-8, 8 × 6 mm | extended, C2691593 | — | — | ✓ | — |
| U5 | TI TPS7A2030PDQNR; TI TPS63900DSKR | LDO 3.0 V, +3V0; buck-boost 3.3 V, +3V3 | X2SON-4, 1 × 1 mm; WSON-10, 2.5 × 2.5 mm | extended, C5220164; C1518762 | 3.0 V | 3.0 V | 3.0 V | 3.3 V |
| L1 | Murata DFE252012P-2R2M=P2 | 2.2 µH, 3.0 A by saturation, 84 mΩ at the most | 2.5 × 2.0 × 1.2 mm | extended, C391305 | — | — | — | ✓ |
| U6 | TI TPS7A2030PDQNR | LDO 3.0 V, +3V0_SD | X2SON-4, 1 × 1 mm | extended, C5220164 | ✓ | ✓ | ✓ | — |
| U7 | ST LSM6DSV16X; ST LSM6DSV320X; TDK ICM-42686-P | the motion sensor: the classic build; the hoof; the industrial, Zvjozdočka | LGA-14, 2.5 × 3 mm | extended, C5267406; C26633007; C19191783 | LSM6DSV16X | ICM-42686-P | LSM6DSV320X | — |
| U8, U9 | TI DRV5032ZEDBZR | Hall switch, ±63 mT at most | SOT-23 | extended, C266118 | ✓ | ✓ | ✓ | ✓ |
| Q1 | AOS AO3400A | N-channel MOSFET, 30 V | SOT-23 | basic, C20917 | ✓ | ✓ | ✓ | ✓ |
| D1 | Hongjiacheng SMF12A | one-way TVS, 12 V | SOD-123FL | preferred, C19077506 | ✓ | ✓ | ✓ | ✓ |
| D2 | Hongjiacheng H5VUT2U | ESD on the USB pair | SOT-23 | preferred, C20615824 | ✓ | ✓ | ✓ | ✓ |
| D3 | Lite-On LTST-C195KGJRKT | red and green | 1.6 × 1.5 mm | extended, C125104 | ✓ | ✓ | ✓ | ✓ |
| FB1 | Murata BLM18PG121SN1D | 120 Ω at 100 MHz | 0603 | basic, C14709 | ✓ | ✓ | ✓ | — |
| FB2 | Murata BLM18PG121SN1D | 120 Ω at 100 MHz | 0603 | basic, C14709 | — | — | — | ✓ |
| R8, R9, R25 | resistor | 10 kΩ 1 % | 0402 | basic, C25744 | ✓ | ✓ | ✓ | ✓ |
| R11 | resistor | 100 kΩ 1 % | 0402 | basic, C25741 | ✓ | ✓ | ✓ | — |
| R12–R16 | resistor | 100 kΩ 1 % | 0402 | basic, C25741 | ✓ | ✓ | ✓ | — |
| R23 | resistor | 1.0 kΩ 1 % | 0402 | basic, C11702 | ✓ | ✓ | ✓ | — |
| R26 | resistor | 1.0 kΩ 1 %, CODE0 to +3V0; Ugoljok's too | 0402 | basic, C11702 | ✓ | — | — | — |
| R27 | resistor | 1.0 kΩ 1 %, CODE0 to GND | 0402 | basic, C11702 | — | ✓ | ✓ | — |
| R28 | resistor | 1.0 kΩ 1 %, CODE1 to +3V0; Ugoljok's too | 0402 | basic, C11702 | — | ✓ | — | — |
| R29 | resistor | 1.0 kΩ 1 %, CODE1 to GND | 0402 | basic, C11702 | ✓ | — | ✓ | — |
| R17, R18 | resistor | 1.5 kΩ 1 % | 0402 | basic, C25867 | ✓ | ✓ | ✓ | ✓ |
| R24 | resistor | 0 Ω | 0402 | basic, C17168 | — | ✓ | — | — |
| R19 | resistor | 16.2 kΩ 1 %, ±100 ppm/°C | 0402 | extended, C27176 | — | — | — | ✓ |
| C11 | capacitor | 100 µF 6.3 V X5R | 1206 | basic, C15008 | ✓ | ✓ | ✓ | ✓ |
| C4, C5 | capacitor | 10 µF 50 V X5R | 1206 | basic, C13585 | ✓ | ✓ | ✓ | ✓ |
| C13, C14, C26 | capacitor | 10 µF 50 V X5R | 1206 | basic, C13585 | — | — | — | ✓ |
| C7 | capacitor | 2.2 µF 16 V X5R | 0603 | basic, C23630 | ✓ | ✓ | ✓ | ✓ |
| C29 | capacitor | 2.2 µF 16 V X5R | 0603 | basic, C23630 | — | — | ✓ | — |
| C1, C3 | capacitor | 1 µF 50 V X7R | 0805 | basic, C28323 | ✓ | ✓ | ✓ | ✓ |
| C13, C14 | capacitor | 1 µF 50 V X7R | 0805 | basic, C28323 | ✓ | ✓ | ✓ | — |
| C20 | capacitor | 1 µF 50 V X7R | 0805 | basic, C28323 | ✓ | ✓ | ✓ | — |
| C21 | capacitor | 1 µF 50 V X7R | 0805 | basic, C28323 | — | ✓ | — | — |
| C17 | capacitor | 1 µF 50 V X7R | 0805 | basic, C28323 | ✓ | ✓ | — | — |
| C2, C6, C8, C9, C10, C12 | capacitor | 100 nF 50 V X7R | 0402 | basic, C307331 | ✓ | ✓ | ✓ | ✓ |
| C15 | capacitor | 100 nF 50 V X7R | 0402 | basic, C307331 | ✓ | ✓ | ✓ | ✓ |
| C22, C25 | capacitor | 100 nF 50 V X7R | 0402 | basic, C307331 | ✓ | ✓ | ✓ | — |
| C19, C23 | capacitor | 100 nF 50 V X7R | 0402 | basic, C307331 | — | ✓ | — | — |
| C16 | capacitor | 1 µF 50 V X7R | 0805 | basic, C28323 | ✓ | ✓ | ✓ | — |
| C18 | capacitor | 100 nF 50 V X7R | 0402 | basic, C307331 | ✓ | ✓ | ✓ | — |
| C24 | capacitor | 1 nF 50 V X7R | 0402 | basic, C1523 | — | ✓ | — | — |
| J1 | Promax NF2347-05B; NC2347-05B on the cable | the five-pin magnetic contact, in the lid | — | bought elsewhere | ✓ | ✓ | ✓ | ✓ |
| J2 | JST S3B-PH-SM4-TB; SM03B-SRSS-TB or a like SH | the cell, 3 pins, 2 mm; on Kryska 1.0 mm | SMD, right angle | extended, C265101; the SH's code chosen when drawn | PH | PH | SH | PH |
| J3 | Megastar ZX-TF-281.6J | microSD slot | SMD | extended, C7419839 | ✓ | ✓ | — | — |
| — | the cell, with its protection board and a 10 kΩ NTC | LiFePO4, LTOPOW's LFP103042, 720 mAh; LiFePO4, by Kryska's and Povodok's boxes | — | bought elsewhere | LFP103042 | LFP103042 | by its box | by its box |
| TC1; TP1, TP3 | Tag-Connect TC2030-NL; test pads | pads | — | copper only | ✓ | ✓ | ✓ | ✓ |
| TP2 | test pad | +3V0_SD on the Belka and Kryska | — | copper only | ✓ | ✓ | ✓ | — |

<!-- calc:board-count -->
**The Belka**: 48 parts placed, of 20 kinds, 11 of them basic and 2 preferred; **Zvjozdočka**: 53
parts placed, of 22 kinds, 13 of them basic and 2 preferred; **Kryska**: 47 parts placed, of 19
kinds, 11 of them basic and 2 preferred; **Povodok**: 33 parts placed, of 18 kinds, 9 of them basic
and 2 preferred; the module and the contact in the lid aside — Zvjozdočka the Belka's board, her
ICM, R24 and TDK's capacitors fitted, their pads empty on the Belka, and each unit of the Belka's
board with two of its code's four resistors.
<!-- /calc -->

## The footprints

For drawing the boards in EasyEDA: each part's land, whether LCSC's own footprint for its code
serves, and what to hold it against before it is placed. A footprint taken from the library is
held against its maker's sheet all the same — the pads, pin 1 and the orientation — and the drawn
schematic's netlist against the board's by `board/netcheck.py`.

| ref | the land | LCSC's footprint | hold against |
|---|---|---|---|
| U1 | LGA-90, ten columns A–K, no I, by nine rows: round pads of Ø 0.4 mm at 0.9 mm both ways, column A's centres 0.95 mm from the side, row 9 open to the edge, 0.4 mm wide; one land for the BM20F, the BM20M and the WM02C20C (Fanstel's BM20C specification v1.00, *Mechanical Drawings*; the WM02C20C's draft 0.82) | none: drawn from Fanstel's drawing | A1 at the corner beside the antenna's end, seen from above; the antenna's area beyond row 1 kept clear of copper on both layers (*U1*, *The antenna*) |
| U2 | QFN32 of 5 × 5 mm, 0.5 mm pitch, pads 0.25 × 0.4 mm, the exposed pad 3.5 × 3.5 mm (the nPM1300's specification v1.1, table 37) | C7501206 | pin 1's corner; the exposed pad's size and its vias to the ground plane, as Nordic's layout (9.3.5) |
| U3 | LGA-8 of 8 × 6 × 0.75 mm, 1.27 mm pitch (CS's sheet V1.1, 2.2) | C2691593 | the pads' numbers against the sheet's 2.1 (*U3*) |
| U5, U6 | X2SON-4 of 1 × 1 mm, the thermal pad 5 (TI's SBVS338H, DQN0004A) | C5220164 | 1 OUT, 2 GND, 3 EN, 4 IN, the thermal pad on GND |
| U5, Povodok's | WSON-10 (DSK) of 2.5 × 2.5 mm, 0.5 mm pitch, the thermal pad (TI's SLVSET3D, the package outline) | C1518762 | 1 EN, 2 SEL, 3 CFG1, 4 CFG2, 5 CFG3, 6 VOUT, 7 LX2, 8 GND, 9 LX1, 10 VIN, the pad on GND (table 5-1); the capacitors and the coil as TI's layout (10.1, 10.2) |
| L1 | 2.5 × 2.0 mm, Murata's recommended land (its DFE252012P sheet) | C391305 | beside U5, after the capacitors (*Povodok*) |
| U7 | LGA-14 of 2.5 × 3 mm, 0.5 mm pitch, pads 0.25 × 0.475 mm, one land for the three sensors (DS13510 Rev 4, figure 33; DS14623 Rev 3, figure 31; DS-000639 v1.0, 10.2) | C5267406 | pin 1 at the top left, X along the 3 mm side, square to the board's edges, the axes on the silkscreen (*U7*) |
| U8, U9 | SOT-23 (TI's DBZ) | C266118 | 1 VCC, 2 OUT, 3 GND (SLVSDC7H, table 5-1) |
| Q1 | SOT-23 | C20917 | 1 G, 2 S, 3 D (AOS's sheet, Rev 3.1, the top view) |
| D1 | SOD-123FL | C19077506 | one-way: pad 1 the anode on GND, pad 2 the cathode on VBUS, the cathode at the part's band (Hongjiacheng's sheet, the marking) |
| D2 | SOT-23 | C20615824 | 1 and 2 the lines, 3 GND (its sheet's function diagram) |
| D3 | four pads in 1.6 × 1.5 mm, 0.6 × 0.4 mm each (Lite-On's sheet, the package's drawing) | C125104 | the pads' numbers: 1 and 2 the anodes, 3 the green cathode, 4 the red, by Lite-On's polarity drawing — a two-colour LED's footprint is numbered otherwise often |
| FB1, FB2, resistors, capacitors | 0402, 0603, 0805 and 1206 as the bill says | their codes' | the case the bill names |
| J1 | five pins of Ø 0.6 mm through the board at 2.2 mm, pads of Ø 1.6 mm on holes of Ø 0.8 mm (Promax's NF2347-05B drawing) | none: drawn from Promax's drawing | pin 1 at its mark; the magnets' poles as the cable's half meets them (*J1*) |
| J2 | the Belka's and Povodok's JST S3B-PH-SM4-TB; Kryska's SM03B-SRSS-TB, 5.0 × 4.25 × 2.9 mm, pins at 1.0 mm (JST's SR/SZ catalog) | C265101; Kryska's chosen when drawn | BAT, GND, NTC in the order of the cell's lead |
| J3 | Megastar's ZX-TF-281.6J, its recommended land on its drawing | C7419839 | the contacts' numbers and the shell's four pads (*J3*) |
| TC1 | Tag-Connect's TC2030-NL: six pads at 1.27 mm and three holes, no paste (its TC2030-IDC-NL footprint) | none: Tag-Connect's | pad 1 by Tag-Connect's drawing; no track or via in its keep-out |
| TP1–TP3 | a bare pad for a probe | none | the net beside it on the silkscreen |
