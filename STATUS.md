<div align="center">

# Status

**Concept 0.9:** a design on paper, the boards described for drawing, each unit on its own, the
firmware built against the SDK for each, the application's base in Flutter, the record on NIC-SDK's
MUF, a boot log in every unit; nothing run on hardware; it waits for boards to run on. The drawn
boards come after 0.9.

↑ [NIC-Strelka](README.md)

</div>

---

This is a concept at the design stage. Every block has its page, every packet and every block of
the record is written down to the byte, and the figures are computed by scripts from their inputs
with sources; no board has been drawn and no part has been bought. What is here comes from four
kinds of source, and each page says which:

| kind | what it means | where it shows |
|---|---|---|
| **from a datasheet** | a figure read in the part's own document, cited by document, table or section | most numbers in [`PARTS.md`](PARTS.md) and [`BOARD.md`](BOARD.md) |
| **computed on paper** | a figure derived from the inputs in [`calc/params.py`](calc/params.py) by a script, checked on every push | the tables and lines between `calc:` markers in the pages |
| **an estimate** | a figure with no source yet, marked *assumed* | the processor's and the card's duties, the SYNC's error, SMP's share of a frame, the dock's hub, the card's size |
| **awaiting measurement** | what only a built unit can tell | the list at the end of this page |

## What is closed

- what a set is for, what it must do and how it is put together ([README](README.md),
  [`REQUIREMENTS.md`](REQUIREMENTS.md)): up to 32 Belkas and
  one to four Povodoks, the first commanding and gathering the set; the SYNCs and the Belkas in
  fixed slots, no Belka relaying anything; the phone joined to the first Povodok alone; no
  computation in the unit,
- the inside link to the byte ([`PRINCIPLE.md`](PRINCIPLE.md)): six packets of one head, the
  set's state and the Belka's, the channels measured and the move, the power by EN 300 328, the
  lock,
- the physics of every block, computed ([`PRINCIPLE.md`](PRINCIPLE.md)): the period's timetable,
  the card, the download by ESB, by the cable and in the dock, the current, the reach, the clock
  loop simulated, the sensor's noise against the motion,
- the record on the card to the byte ([`RECORD.md`](RECORD.md)),
- the parts, each with the requirement it meets ([`PARTS.md`](PARTS.md)): Fanstel's BM20F, BM20M and
  WM02C20C, ST's LSM6DSV16X or LSM6DSV320X or TDK's ICM-42686-P on one land, a microSD slot, CS's SD
  NAND for Kryska, Nordic's nPM1300 PMIC on every board, a LiFePO4 cell for every unit,
  a five-pin magnetic contact carrying USB, a Hammond 1551 box,
- Materinka, the base boards of the three units, one core the same on each, as nets, pin by pin,
  every pin checked against the sheets ([`BOARD.md`](BOARD.md)), and each as a netlist for EasyEDA,
  `board/belka.kicad_sch`, `kryska.kicad_sch` and `povodok.kicad_sch`, by `board/schematic.py`,
- the firmware, described ([`FIRMWARE.md`](FIRMWARE.md)): the Belka's and Povodok's projects and
  the FLPR's, Kryska's the Belka's built for its board,
- the commands by SMP to the byte ([`COMMANDS.md`](COMMANDS.md)),
- the phone's interface to the byte ([`PHONE.md`](PHONE.md)), what the application must do
  ([`APP.md`](APP.md)) and its base in Flutter, the protocol in Dart held to the simulator
  ([`app/`](app/)),
- the radio rules ([`REGULATIONS.md`](REGULATIONS.md)),
- a first skeleton of the lameness measures, checked on synthetic trots
  ([`ANALYSIS.md`](ANALYSIS.md)).

## What is open

- **the schematic**, to be drawn from [`BOARD.md`](BOARD.md); the board is not drawn, and is drawn
  after 0.9, once the kit and the makers have answered,
- **the MIC's cost a fragment** over ESB, measured on the kit, lowering the download's pace if it
  tells,
- **Kryska's contact**, the Belka's pair for now: a smaller magnetic pair of four contacts — VBUS,
  D+, D−, GND — its magnets' poles opposite so it mates one way alone, its drawing asked of a
  seller,
- **the unit against the animal**: a horse reaches nearly all of itself with its teeth and paws at
  what it cannot reach; the inside potted soft, the box flush, the places out of reach, a boot or a
  bitter strap — asked of those who handle the animals,
- **the boards' order**: Kryska first, then Povodok, the Belka and Zvjozdočka,
- **the firmware's code:** the protocol's and the record's code, the inside link's logic on both
  sides and SMP with Strelka's group 64 are written and checked on the host, the link against a
  simulated set of 32 Belkas and 4 Povodoks; the Belka, Kryska and Povodok build against the SDK
  with MCUboot ([`firmware/README.md`](firmware/README.md)); the link on the radio is written and
  built, SMP over ESB and the taking over the radio with it, checked on the host; the states of
  power are not written, and nothing has run on hardware; the sensor's switch and the card's late
  set-up are built, the FLPR's wait for the sensor's supply written, not
  built; the LSM6DSV16X's reading is written beside the ICMs', its ODR-triggered mode by ST's
  AN5763, its axes the ICM's on the shared land by both sheets; every sensor on its own clock at its
  fastest, its samples filtered onto the set's grid by their stamps — bins, then a windowed sinc for
  40 dB in the main core, held on the host — the LSM6DSV320X's, both of its accelerometer channels
  kept at once where the session asks, the high-g in a stream of its own and the live view's period
  from it where the low-g clipped; the record in NIC-SDK's format MUF, its head describing each
  group of its data by name, unit, step and range, its calibration in the constants, so that a
  channel added is a group more and the format the same; a boot log, the last 64 starts with each
  step and how each run ended, kept apart from the record ([`FIRMWARE.md`](FIRMWARE.md), *The boot
  log*); the three ways of gathering — by the set's radio, one station, by the network — the
  network's in the link's logic and the whole set's simulation, the application's joining of the
  Povodoks' messages still to write; the set given by the cable, a file on a Belka's disk and 64/19
  to a Povodok; a Belka asleep with the live view off, off by itself with every Povodok gone; the
  sensor read by the FLPR, its program merged into the Belka's image and signed as one, the main
  core's reading kept as the fallback; a Belka's disk read-only on the cable while it is in a set,
  opened by the application's word with the password given again, by a patch to Zephyr's disk class;
  ESB's turns with the frame by Nordic's way, `esb_init()` as the set is given over to ESB and
  `esb_disable()` as the SYNCs return, the Belka's MPSL never started, and Povodok's released by
  `bt_disable()`, every send and receive started by TIMER22 through the DPPI — in the code and
  built; the PMIC through the SDK's drivers — the charge, ship mode as the off, the
  cable's wake and idle, magnet A on its SHPHLD, the light on its LEDs, Nordic's fuel gauge with the
  SDK sample's cell model — built,
- **on the development kits and the first boards:** ESB on the nRF54LM20A as the primary transmitter
  — as the receiver it has run on Nordic's kit beside an nRF54L15 — and its turns with Strelka's
  frame, the times of `esb_init()` and `esb_disable()` measured; SMP over TCP; phones taking Povodok
  as a USB network adapter, and the USB device of three classes at once; Povodok's own firmware sent
  by the application to its MCUboot's recovery, and a unit's that does not start, its recovery
  caught within its 3 s, from an Android phone and from a computer; the sensor read by the FLPR, the
  RISC-V coprocessor; every sensor filtered onto the grid from its own clock at its fastest, the
  main core's load, the ICMs at 32 kHz read sample by sample; the sensor's clock steered a tick at a
  time, should the steered way come back, which TDK says the ICM takes; the SYNC stamped through the
  DPPI's bridge, some 125 ns of variation by Nordic's word, in Constant Latency mode; the SYNC's
  flight between the Povodoks taken off, the first stamping theirs; the disk's write-protection as
  Windows, macOS, Linux and Android show it,
- **Kryska**, the small Belka ([`kryska/`](kryska/README.md)): what it must do and the way taken —
  400 Hz in ordinary use and 2 kHz at the most, its memory an SD NAND on the board, the Belka's card
  soldered, its firmware the Belka's, the BM20M, Nordic's nPM1300 and the Belka's LDOs, its sensor's
  supply as ST asks it, its cell on a JST SH of 1.0 mm — written; its board to be drawn first, then
  the box, some 35 × 30 × 10 mm, and its cell, a LiFePO4 pouch made to measure, its capacity and its
  charge at 32 mA its maker's to say; its firmware's last change, the supply and the cell made the
  Belka's, not built yet ([`firmware/README.md`](firmware/README.md)),
- **the dock**, the charging station with its USB hub,
- **a C3D file** opened in a gait laboratory's own software,
- **from the radio rules:** the finished unit's own assessment under EN 300 328 for Strelka's
  frame and ESB at every power, the BM20F's reports covering Bluetooth LE and 802.15.4 alone; the
  WM02C20C's reports, Fanstel's WT02C40C's, expected in the second quarter of 2027
  ([`REGULATIONS.md`](REGULATIONS.md)),
- **the units on the body**: the two Korabls, the Belka family's and Kryska's, and how each is held
  — strap, glue or boot, the box empty or potted — what research has used read in its papers, no
  study found comparing them ([`koroljov/`](koroljov/README.md), *The unit on the body*),
- **the gallop**: the classic's ±16 g clips at the cannon, the hoof's ±320 g at the hardest strikes
  on turf, some 2 % of the strides ([`PRINCIPLE.md`](PRINCIPLE.md), *The sensor's noise*) — whether
  a build for the gallop is wanted,
- **the record's profile of MUF, MUFS**: its head describing each group of the data, the hoof's
  high-g stream, the constants, the units and the place in the set's table
  ([`RECORD.md`](RECORD.md)) — to be read by someone who knows recording formats,

- the magnetic contact's drawing and its seal; the cell's connector matched to its lead,
- **the module's stock**: the BM20M listed at JLCPCB with none in stock when looked, to be asked
  before the boards are ordered,
- **the images' key**: the images are signed with MCUboot's development key; the project's own key,
  and who signs with it, are decided when the first units exist,
- **the link's timing against the timetable** ([`FIRMWARE.md`](FIRMWARE.md), *What the timetable
  leaves short*): the timetable kept until the kit measures the period's end and the making of a
  packet, then `LINK_END_US` and `LINK_PREP_US` moved to what it shows; the windows changed only if
  Povodok 3's still falls short,
- **a Belka through a pause**: it records on, on its own clock, its steps kept — whether a pause
  should stop the steps instead, the pages do not say,
- **Strelka's own frame carries no version**, where the record, SMP and the live view do; units of a
  later design mixed with these would need one,
- **Povodok's service mode**: whether Bluetooth LE and ESB can share the radio under MPSL, so that
  Bluetooth LE stays on through the whole of it,
- **two firsts that never hear each other**: the application does not show who follows whom yet; a
  Povodok at a chain's end keeps the time but passes nothing, hearing no MISS,
- **the live view's slots compacted** to the units in the session, designed once ESB's times are
  measured; with it, a number heard twice told by Povodok as a fault,
- **the application, still to write**: the set it makes up, given by the cable, and `STRELKA.SET`
  written on a Belka's disk; the joining of every Povodok's messages; a unit's settings editor and
  its boot log's screen ([`APP.md`](APP.md), 14); the screens past the base; a plugin each for what
  Flutter does not carry — Android's wired network, the iPhone's wired interface and local network,
  Bluetooth LE for the Wi-Fi's name and password; Android 17's local-network permission asked once
  the target is its API level 37; the languages' tables read by a speaker of each,
- **the boot log's empty fields**: UTC, the temperature and the firmware's commit are not filled —
  whether a Belka knows UTC at all,
- **the PMIC, the light and the gauge** are the firmware's own copies in `firmware/shared/`;
  NIC-SDK's `nrf/` holds them made universal, and they are brought to the SDK's with the next large
  piece of firmware work,
- **a PMIC silent at the start** leaves a unit on with magnet A and the light dead: whether a unit
  tries the PMIC's start again,
- **the Belka's box**: the cell and the stack do not fit the 1551G (20.8 mm against 16.00, the cell
  30 mm against 29.73) — the 1551K with the cell beside the board, a Korabl of the Belka's own, or
  LTOPOW's LFP502542, 5 × 25 × 42 mm and 300 mAh, which fits the 1551G on the edge at less than half
  the hours,
- **Zvjozdočka at 32 kHz** draws 30–104 mA, 7–24 h on the LFP103042: one size and one cell with the
  Belka, the difference in the base board for the raw rate — the card on a bus of 32 Mbit/s for the
  record, or a lower raw rate; her own schematic file, nets and bill column,
- **Povodok's charge**: its current set with its cell, 200 mA until then,
- **the drawing**: U7 perhaps behind the module, never under the antenna's end, Kryska's U3 beside
  the module's body likewise; two layers or four, seen as the board is drawn — four keep a ground
  under the module and make USB's 90 Ω pair narrow; the eye diagram seen on the first board, D2's
  sheet, the H5VUT2U's, naming no USB use,
- **the boards checked before they are ordered**: the drawn schematic's netlist held by
  `board/netcheck.py`, each footprint against its sheet — the module, the sensor and the PMIC first
  — JLCPCB's DFM, the BOM and the CPL with its rotations; the first power-up on a limited supply,
  the rails measured, the programming after,
- **Kryska in a plastic horseshoe**: whether it fits a shoe once its board is drawn, and how a
  softening shoe damps the impacts; woken by the cable, how long it shows the charge before it
  sleeps, and which light says what,
- **left of the code's review**: Povodok's pinned key and the password's twelve characters, held by
  the application,
- **every part through again for price**: JLCPCB's basic or preferred parts where one fits — the
  LDOs, the PMIC, the Hall switches, the LED, the connector, the slot, the flash and the inductors —
  quality kept where the board meets a cable,
- **the analysis**: the thresholds for a horse are Equinosis's, tied to its system, and Strelka's
  own are derived beside them; for a dog and a cow none is published; what a signal clipped at ±32 g
  makes of the contact's timing, nobody has measured,
- **the USB disk's write-protection**, a patch to Zephyr's disk class, offered upstream once it has
  run.

## Awaiting measurement

- the sensor under CLKIN's one-tick steps, and the loop's lock on two units,
- the USB PHY's current on VBUS, and VBUSOUT's drop under it,
- the PMIC's own current with its load switch 2 on, in no table of its specification,
- Povodok's +3V3 at the Wi-Fi's bursts behind FB2, how long a burst lasts, and U5's heat,
- the crystal's wander on the animal, assumed 1 ppm a minute,
- the body's shadow on a cow, and the reach,
- the e.i.r.p., and at the full power the power in any 1 MHz,
- the current of a built unit, low and high,
- the cell's model for the PMIC's fuel gauge, made on the bench by Nordic's nPM PowerUP,
- a LiFePO4 cell left under 2.9 V: whether the charger's tenth of the current, on Kryska 3.2 mA,
  brings it over the threshold within the 10 min,
- the SYNC's stamp through the DPPI's bridge, its mean delay and its jitter,
- the first Povodok's mean of the others' SYNCs, whether it comes finer than a tick,
- the busy times of the cards users have, against the SD standard's longest, and the sustained rate
  on the 8 MHz bus,
- the SYNC through a download: two periods a minute off ESB, and the turns' length,
- the link on the radio: the transmitter's off time, the receiver's END delay, the start to the
  first bit after TXEN, `LINK_PREP_US`, the RSSI's settling, whether the nRF54L takes PACKETPTR at
  START, whether Wi-Fi's threads hold the link's thread back, and ESB's pace with a Belka's fragment
  in every other acknowledgement,
- the set asleep: the train's pitch of 160 µs, the crystal's start each second, half a millisecond's
  listening on the RC oscillator at ±500 ppm; whether a phone joined to a Povodok not the first
  reaches every unit,
- a phone's hotspot carrying four Povodoks at 5 GHz,
- Kryska's Hall switch on SHPHLD pulling low 96 ms and more against the pin's 50 kΩ; its SD NAND's
  identification at 400 kHz, a record at 400 Hz and at 4 kHz to its end, the cell pulled mid-record,
  the current while it records,
- the light's 1.5 kΩ resistor, by eye,
- the LSM6DSV16X's reference locked within ±33 % of its rate; each sensor's axes — top up +1 g on Z,
  a turn left about Z positive; the hoof's LSM6DSV320X drawn onto the grid at a boot's impact of
  ±320 g,
- a unit's mounted resonance on the body, by a tap recorded at 32 kHz,
- ST's time from the supply to the first register read, in no sheet; 30 ms are waited.

## What anyone can check

The pages cite their sources, so a reader with the datasheets can check any number; the scripts
under [`calc/`](calc/) compute every table from [`calc/params.py`](calc/params.py), and `python3
calc/check.py` says whether the pages still match them. The analysis under [`analysis/`](analysis/)
runs with its tests; the record's reader under [`tools/`](tools/) builds, reads and exports
[`RECORD.md`](RECORD.md)'s record and runs with its tests; the firmware's common code is compiled
on the host and held to the same record, `python3 tools/test_firmware.py`. A wrong number, a
misread datasheet or a broken link goes into
[Issues](https://github.com/Project-NIC/NIC-Strelka/issues); a question, an
alternative or "we tried that and it failed" goes into
[Discussions](https://github.com/Project-NIC/NIC-Strelka/discussions), where [`WHY.md`](WHY.md)
grows from. The design is published as it is, the software under the MIT licence and the hardware
under the CERN-OHL-P v2, for whoever finds it useful; nothing is sold.
