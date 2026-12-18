<div align="center">

# Status

**Concept 0.89:** a design on paper, the boards described for drawing, each unit on its own,
the firmware built against the SDK for each, the application's base in Flutter, the record on
NIC-SDK's MUF, a boot log in every unit; nothing run on hardware. The drawn boards come with 0.9.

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

- **the sensor's switch in the firmware**: the boards feed the sensor through the PMIC's load
  switch 2 ([`BOARD.md`](BOARD.md), *U7*); the code does not switch it yet,
- **the schematic**, to be drawn from [`BOARD.md`](BOARD.md); the board is not drawn, and is drawn
  for 0.9 alone, once the kit and the makers have answered,
- **Povodok's ports**, one a Belka, 64 at once: kept, or opened on demand, as the kit's memory
  says; and the MIC's cost a fragment, measured on the kit, lowering the download's pace if it
  tells,
- **Povodok's supply**: the PMIC cuts VBUS above 5.5 V, typical with no limits given, which is
  U5's highest recommended input, 5.9 V its most — the cut's spread asked of Nordic; L1's code at
  JLCPCB, a 2.2 µH of 2 A at the least by saturation, and R19's class there
  ([`BOARD.md`](BOARD.md), *Povodok*),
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
  with MCUboot ([`firmware/README.md`](firmware/README.md)); the radio under the link and SMP over
  ESB are not written, and nothing has run on hardware; the LSM6DSV16X's reading is written beside
  the ICMs', its ODR-triggered mode by ST's AN5763, its axes the ICM's on the shared land by both
  sheets; every sensor on its own clock at its fastest, its samples filtered onto the set's grid by
  their stamps — bins, then a windowed sinc for 40 dB in the main core, held on the host — the
  LSM6DSV320X's, both of its accelerometer channels kept at once where the session asks, the high-g
  in a stream of its own and the live view's period from it where the low-g clipped; the record in
  NIC-SDK's format MUF, its head describing each group of its data by name, unit, step and range,
  its calibration in the constants, so that a channel added is a group more and the format the same;
  a boot log, the last 64 starts with each step and how each run ended, kept apart from the record
  ([`FIRMWARE.md`](FIRMWARE.md), *The boot log*); the three ways of gathering — by the set's radio,
  one station, by the network — the network's in the link's logic and the whole set's simulation,
  the application's joining of the Povodoks' messages still to write; the set given by the cable, a
  file on a Belka's disk and 64/19 to a Povodok; a Belka asleep with the live view off, off by
  itself with every Povodok gone; the sensor read by the FLPR, its program merged into the Belka's
  image and signed as one, the main core's reading kept as the fallback; a Belka's disk read-only on
  the cable while it is in a set, opened by the application's word with the password given again, by
  a patch to Zephyr's disk class; ESB's turns with the frame by Nordic's way, `esb_init()` and
  `esb_disable()` every period, the Belka's MPSL never started, and Povodok's released by
  `bt_disable()`, the clock's DPPI channels through `nrfx_gppi` — in the code and built, the turns
  themselves in `shared/link.h` as its shape, not yet as code; the PMIC through the SDK's drivers —
  the charge, ship mode as the off, the cable's wake and idle, magnet A on its SHPHLD, the light on
  its LEDs, Nordic's fuel gauge with the SDK sample's cell model — built,
- **on the development kits and the first boards:** ESB on the nRF54LM20A as the primary transmitter
  — as the receiver it has run on Nordic's kit beside an nRF54L15 — and its turns with Strelka's
  frame, the times of `esb_init()` and `esb_disable()` measured; SMP over TCP; phones taking Povodok
  as a USB network adapter, and the USB device of three classes at once; the sensor read by the
  FLPR, the RISC-V coprocessor; every sensor filtered onto the grid from its own clock at its
  fastest, the main core's load, the ICMs at 32 kHz read sample by sample; the sensor's clock
  steered a tick at a time, should the steered way come back, which TDK says the ICM takes; the SYNC
  stamped through the DPPI's bridge, some 125 ns of variation by Nordic's word, in Constant Latency
  mode; the SYNC's flight between the Povodoks taken off, the first stamping theirs; the disk's
  write-protection as Windows, macOS, Linux and Android show it,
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

- the magnetic contact's drawing and its seal; the cell's connector matched to its lead.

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
  on the 8 MHz bus.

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
