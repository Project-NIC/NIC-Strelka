# The firmware's code

What the firmware does is in [`../FIRMWARE.md`](../FIRMWARE.md); here is what of it is written,
how it is checked, and what the development kit still decides. Two nRF Connect SDK projects on
Zephyr, the Belka and Povodok, share the radio's code and the protocol's; the Belka's image runs
on Zvjozdočka, Ugoljok and Kryska too, each telling its board by its code; MCUboot stands beside
them.

## The layout

A file at a row: a name without an ending is a `.c` and its `.h`, and the `.h` holds the
description at length, with the page each one follows.

### `common/` — the protocol and the pure logic

Plain C11 without Zephyr, compiled on the host for the tests and into both units.

| file | what it does |
|---|---|
| **The record** | |
| [`protocol.h`](common/protocol.h) | every packet, block, header and fragment to the byte, its sizes asserted |
| [`crc32`](common/crc32.h) | the CRC-32 every block of the record ends in |
| [`record`](common/record.h) | the record's profile on MUF, MUFS: what its head, streams, groups and constants say, for NIC-SDK's writer |
| [`session`](common/session.h) | a session's file composed as the steps come |
| [`steps`](common/steps.h) | the samples summed into the record's steps by their numbers on the set's grid |
| [`resample`](common/resample.h) | a sensor's samples on its own clock drawn onto the set's grid |
| **The inside link** | |
| [`frame`](common/frame.h) | the six packets built and read, the SYNC's signature, the search's draw |
| [`timetable.h`](common/timetable.h) | the period's timetable in microseconds |
| [`link_rules.h`](common/link_rules.h) | the link's rules as numbers of periods |
| [`belka_link`](common/belka_link.h) | what the Belka says and answers period by period: the record from the SYNC's state, the LIVE and its items; idle and asleep, a START or a CHECK taken |
| [`povodok_link`](common/povodok_link.h) | what Povodok says and answers period by period: the SYNC, the MISS and the PASSes, the map and the move, the takeover, the search; the set awake or asleep, the START and the CHECK |
| [`loop`](common/loop.h) | the clock loop's arithmetic, the sensor's clock steered to the set's grid |
| **SMP, the commands** | |
| [`smp`](common/smp.h) | SMP's header, a TCP stream cut into frames, the lock on a connection |
| [`strelka_mgmt`](common/strelka_mgmt.h) | Strelka's group 64 over zcbor: each command's request read and its answer written, the unit's own doings behind `strelka_ops` |
| [`frag`](common/frag.h) | an SMP frame in fragments over ESB and back, each signed by the set's key |
| [`smp_esb`](common/smp_esb.h) | Povodok's requests to the Belkas over ESB, one Belka at a time, and a Belka's answers |
| [`fetch`](common/fetch.h) | the download as Povodok runs it, round the Belkas a frame at a time |
| [`smp_round`](common/smp_round.h) | what Povodok asks of its Belkas over ESB in turn — the table, the session, 64/0 of a number not taken, the download — and where the answers go |
| [`taking`](common/taking.h) | the taking over the radio, 64/8 and 64/9, both sides: on the search's channel at the new Belka's chip, 64/8 under the search's key, 64/9 under the key it agreed |
| [`crypto.h`](common/crypto.h) | what the firmware asks of the chip's cryptography |
| **The live view and the sensor** | |
| [`live_msg`](common/live_msg.h) | the live view's message to the phone from the first Povodok's gathering, one or two a period |
| [`quat`](common/quat.h) | a turn in 4 B |
| [`orient`](common/orient.h) | the Belka's one computation: its turn as a quaternion by Mahony's complementary filter |
| [`sensor_ring.h`](common/sensor_ring.h) | the ring between the FLPR and the Belka's main core, its head of 32 B |
| [`imu_tables`](common/imu_tables.h) | the sensors' rates, ranges and temperatures, one home for both cores |
| [`cal`](common/cal.h) | the calibration from six faces computed in the Belka, and the live view's steps calibrated |
| **The settings and the boot log** | |
| [`unit_table`](common/unit_table.h) | a unit's settings as one table of 128 B |
| [`setfile`](common/setfile.h) | the set given to a Belka by its cable, `STRELKA.SET`, read and written |
| [`bootnames`](common/bootnames.h) | the units' names for the boot log, a step's result, the text from its records; the record of 64 B and its line are NIC-SDK's `bootlog/bootlog.[ch]` |

### `shared/` — the Zephyr code of both units

| file | what it does |
|---|---|
| [`common.conf`](shared/common.conf) | the Kconfig both units share; each adds its own in its `prj.conf` |
| [`rtt.conf`](shared/rtt.conf) | the console over SEGGER RTT, for the development kit alone |
| **The power and the board** | |
| [`pmic`](shared/pmic.h) | Nordic's nPM1300 through the SDK's drivers: its events on PMIC_INT, the cable, magnet A on SHPHLD, the charge's state, its LED drivers, ship mode |
| [`power`](shared/power.h) | how a unit started and how it goes off: ship mode, or on the cable an idle of its own |
| [`gauge`](shared/gauge.h) | Nordic's nRF Fuel Gauge fed from the PMIC's charger, its state kept |
| [`light`](shared/light.h) | the red and green light's patterns on the PMIC's LED drivers, the charge's light given back to the PMIC |
| [`magnet`](shared/magnet.h) | the two magnets: A from the PMIC's events, B on a pin |
| [`clock`](shared/clock.h) | the sensor's clock, CLKIN, and the stamps on the timers; the crystal and TIMER22 let go asleep and held again |
| [`usb`](shared/usb.h) | the USB device: the console, MCUboot's door, the Belka's disk, Povodok's network adapter |
| [`store`](shared/store.h) | what a unit keeps across power-ons, one home for both |
| [`boot`](shared/boot.h) | the boot log kept: its records in a ZMS of their own, the running start's last words in RAM, the fatal error's handler |
| [`crypto_psa.c`](shared/crypto_psa.c) | `common/crypto.h` on the chip's CRACEN through PSA |
| **The commands and the phone** | |
| [`strelka_mgmt_zephyr`](shared/strelka_mgmt_zephyr.h) | group 64 registered with MCUmgr |
| [`smp_tcp`](shared/smp_tcp.h) | SMP over TCP on Povodok: port 1337 the one, one phone at a time, a unit's frame in 64/27 with her number queued, 16 kB, the lock first, a phone silent for 3 s let go |
| [`smp_link_povodok`](shared/smp_link_povodok.h) | SMP over ESB on Povodok: a Belka's frame from 64/27 bridged, the round, port 1401, the fragments' counts kept, the taking begun by 64/13 |
| [`smp_link_belka`](shared/smp_link_belka.h) | SMP over ESB on a Belka: MCUmgr's transport of its own, the fragments' counts kept; a new Belka's taking, her move once 64/9's answer is out |
| [`live_udp`](shared/live_udp.h) | the live view's messages from Povodok to the phone's address over UDP |
| [`phone_net`](shared/phone_net.h) | the phone's way to Povodok: the lead's network with DHCP for the phone, the Wi-Fi joined with the stored name and password |
| [`ble_prov`](shared/ble_prov.h) | the Wi-Fi's name and password given to Povodok over Bluetooth LE in the service mode |
| [`link.h`](shared/link.h) | the link on the radio: its turns, its timing and the units' calls |
| [`link_radio`](shared/link_radio.h) | the radio's plan: windows, packets and measurements enabled by TIMER22 through the DPPI, the frame's settings, ESB's turns |
| [`link_belka`](shared/link_belka.c) | the Belka's link thread: the SYNCs' window, her LIVE, a new Belka's HERE, the noise, ESB as the PRX; asleep, half a millisecond a second on 2480 MHz for a train |
| [`link_povodok`](shared/link_povodok.c) | Povodok's link thread: its SYNC or CALL, the slots, the MISS or its PASS, the noise, ESB as the PTX; the trains, a packet every 160 µs |

### `belka/` — the Belka's project, Zvjozdočka's, Ugoljok's and Kryska's too

| file | what it does |
|---|---|
| `CMakeLists.txt`, `Kconfig`, `prj.conf`, `VERSION` | the project, its own options, its configuration, its version |
| `sysbuild.conf`, `sysbuild.cmake`, `sysbuild/` | MCUboot beside it with two image slots, the images signed; the VBUS gate built into MCUboot; MCUboot's serial recovery on the USB port, kept with no image to start; MCUboot linked in its own partition |
| [`partitions.dtsi`](belka/partitions.dtsi) | the RRAM's partitions: MCUboot's 96 KB, the two slots of 952 KB; read by the application's devicetree and MCUboot's, so that the two agree |
| [`boards/nrf54lm20dk_nrf54lm20a_cpuapp.overlay`](belka/boards/nrf54lm20dk_nrf54lm20a_cpuapp.overlay) | the pins of `FIRMWARE.md`, the board's code's among them, the PMIC's settings, the memory's partitions |
| [`boards/flpr.overlay`](belka/boards/flpr.overlay) | the sensor on the FLPR: the FLPR's code and the ring in RAM, the last words' place |
| [`boards/sensor_on_app.overlay`](belka/boards/sensor_on_app.overlay) | the fallback, the sensor on the main core, should the FLPR not prove itself |
| [`dts/bindings/`](belka/dts/bindings/) | the motion sensor's devicetree binding |
| [`src/board.c`](belka/src/board.c) | the board's code from P1.04 and P1.05, which sets the kind in 64/0 and the charge current |
| [`src/main.c`](belka/src/main.c) | the Belka's start and loop: the PMIC and the power, the states of power as the link says them, the light, the magnets, the clock, the sensor, the card, USB, and the record's path from a sample to a block on the card |
| [`src/imu`](belka/src/imu.h) | the motion sensor's driver: ST's LSM6DSV16X and LSM6DSV320X, TDK's ICM-42686-P and ICM-42688-P, told apart by WHO_AM_I |
| [`src/sensor_flpr.c`](belka/src/sensor_flpr.c) | the same calls answered from the ring while the FLPR reads the sensor |
| [`src/card`](belka/src/card.h) | the card's writer behind its buffer: a session a file, the file's room taken in one run, a file a power cut left cut at the start |

### `flpr/` — the FLPR's program

| file | what it does |
|---|---|
| [`src/main.c`](flpr/src/main.c) | the sensor alone: found, set at the main core's word, each sample read at its data-ready into the ring; asleep, stopped and its lines let go, found again awake |
| `CMakeLists.txt`, `prj.conf`, `boards/` | the program built apart from the Belka's sysbuild; SPIM21 and the sensor in its view |
| [`merge.py`](flpr/merge.py) | the two programs merged and signed as the Belka's one image for MCUboot |

### `povodok/` — Povodok's project

| file | what it does |
|---|---|
| `CMakeLists.txt`, `Kconfig`, `prj.conf`, `VERSION` | the project, its own options, its configuration, its version |
| `sysbuild.conf`, `sysbuild.cmake`, `sysbuild/` | as the Belka's, but one image slot, and the nRF7002's driver |
| [`partitions.dtsi`](povodok/partitions.dtsi) | the RRAM's partitions: MCUboot's 96 KB, the one slot of 1 904 KB; read by the application's devicetree and MCUboot's |
| [`boards/nrf54lm20dk_nrf54lm20a_cpuapp.overlay`](povodok/boards/nrf54lm20dk_nrf54lm20a_cpuapp.overlay) | the pins, the nRF7002 repinned to the module's pins, the network adapter over USB, the memory's partitions, the last words' place |
| [`src/main.c`](povodok/src/main.c) | Povodok's start and loop: the PMIC and the power, the light, the magnets, USB, the clock, SMP and group 64, the service mode, the announcement on the network by mDNS and DNS-SD (built, not tried) |

### `tests/` — the host tests

Each run by `tools/test_firmware.py`, as the next section has them.

| file | what it checks |
|---|---|
| [`test_frame.c`](tests/test_frame.c) | the inside link's packets built and read back |
| [`test_belka_link.c`](tests/test_belka_link.c) | the Belka's side of the link against scripted SYNCs |
| [`test_povodok_link.c`](tests/test_povodok_link.c) | Povodok's side of the link against scripted frames |
| [`test_world.c`](tests/test_world.c) | the whole set: 32 Belkas and 4 Povodoks round an animal, the radio's losses drawn at random |
| [`test_loop.c`](tests/test_loop.c) | the clock loop against a simulated crystal |
| [`test_record.c`](tests/test_record.c) | the record's blocks and a session composed |
| [`test_steps.c`](tests/test_steps.c) | the samples summed into steps |
| [`test_resample.c`](tests/test_resample.c) | a sensor on its own clock filtered onto the set's grid |
| [`test_ring.c`](tests/test_ring.c) | the ring between the FLPR and the main core, and the sensors' tables |
| [`test_orient.c`](tests/test_orient.c) | the Belka's turn against synthetic motion |
| [`test_cal.c`](tests/test_cal.c) | the calibration from six faces |
| [`test_gain.c`](tests/test_gain.c) | the calibration on a live view's step |
| [`test_live.c`](tests/test_live.c) | the live view's message to the phone |
| [`test_smp.c`](tests/test_smp.c) | SMP's frames and group 64 |
| [`test_frag.c`](tests/test_frag.c) | an SMP frame in fragments over ESB and back |
| [`test_smp_esb.c`](tests/test_smp_esb.c) | SMP over ESB between Povodok and a Belka |
| [`test_fetch.c`](tests/test_fetch.c) | the download as Povodok runs it |
| [`test_smp_round.c`](tests/test_smp_round.c) | what Povodok asks of its Belkas over ESB, and where the answers go |
| [`test_taking.c`](tests/test_taking.c) | the taking over the radio, both sides and the links' part |
| [`test_setfile.c`](tests/test_setfile.c) | `STRELKA.SET` as the firmware reads and writes it |
| [`test_unit_table.c`](tests/test_unit_table.c) | a unit's settings table |
| [`test_bootlog.c`](tests/test_bootlog.c) | the boot log's names, steps and text |
| [`test.h`](tests/test.h) | the tests' one helper, a check that names what failed |
| [`fetch_belka.h`](tests/fetch_belka.h) | a Belka's side of the download, for the download's tests |
| [`ccm_soft.c`](tests/ccm_soft.c), [`sha256_soft.c`](tests/sha256_soft.c), [`x25519_soft.c`](tests/x25519_soft.c) | AES-CCM, SHA-256 with HMAC, and X25519 in software, standing in for the chip's |

## What is checked on the host

`python3 tools/test_firmware.py` compiles `common/` with gcc, `-Wall -Wextra -Werror`, together
with each test and runs it:

- the packets' sizes on the air, 18 to 42 B a LIVE, 22 B a SYNC, 26 a MISS, a HERE, a START or a
  CHECK, a PASS filled to its last byte and read back item by item; the SYNC's signature made and
  checked, a changed period or another set's address caught, a train's the same, its time outside
  it; the period's timetable as `PRINCIPLE.md`
  computes it; a turn packed into 4 B within 0.003 a component;
- the record's blocks and a whole session composed in C, 130 steps with and without lost ones,
  **byte for byte what [`tools/strelka_record.py`](../tools/strelka_record.py) builds in Python**
  — the firmware and the application hold one reference;
- the samples summed into steps: two Belkas whose sensors began at different moments number
  their steps the same, a sample lost leaves the mean of the rest, a step lost is marked;
- a frame of 2 048 B in 9 fragments of 243 and back; a replay, a tampered byte, a stranger's key
  and a fragment out of order dropped; **the AES-CCM tags held against Python's `cryptography`
  library**, so that the software AES of the tests is itself checked;
- the clock loop against a simulated crystal, ±40 ppm at 1, 8 and 32 kHz, a SYNC in ten lost:
  locked within eleven seconds, the samples within 0.05 µs of the grid over the last ten;
- a Belka's side of the link against scripted SYNCs: the record from the period after the first
  SYNC saying it runs, stopped after five saying it does not, paused after ten seconds without
  any and taken up again; the LIVE every period or once a second, trouble first, the items'
  values; the move said twice and taken in the same period; the spare tried, then every channel;
  a new Belka's window after a CALL; idle with the live view off, the radio one period in 50;
  asleep at the set's word, after ten seconds alone or two at the switching on, woken by a START
  once, an old one sent again refused, a CHECK's eight answers each after its SYNC, off after the
  setting asleep; a paused record ended "the set silent";
- a Povodok's side against scripted frames: the first after three seconds' listening at rest, its
  SYNC then once a second and the measurement every other, item 8 every other time and items 1–7 in
  turn between, the move at the application's word, the MISS and the gathering, another's repeat a
  period later and its PASS of what the MISS names, the takeover and the yield, the move decided
  from the margin, the search's CALLs and the HEREs found; the set asleep, item 0 asked and a
  CHECK every five minutes, its answers' eight periods on 2480 MHz; woken, a START ending at a
  state's period, the live view's too; recording, no train; a CHECK cut short by the set woken;
- **the whole set simulated** (`tests/test_world.c`): 32 Belkas and 4 Povodoks for some three
  minutes of periods, each Povodok hearing its side's Belkas well and the far ones poorly, every
  loss drawn at random — the gathering held every period against what went over the air, exactly;
  the start, the items, the move with a deaf Belka, the first dying and coming back with the set's
  time unbroken, eleven seconds of silence and the pause, a Belka deaf through two moves, the
  search with a collision, the stop; and the network's gathering, no MISS and no PASS sent, each
  Povodok's own message exactly what it heard;
- **the set emulated as asked** (`python3 tools/world.py --belkas 63 --povodoks 4 --seconds 60
  --live 5 -v`): the same world built as a program, as many Belkas and Povodoks as given, the share
  each Povodok hears of the Belkas on its own side, the next and the far one (`--near`, `--side`,
  `--far`), and what a set never shows — each Belka's LIVEs sent, heard by the first itself, passed
  to it and held at the period's end, the PASS windows' overflow, second by second; with `--cabled
  8`, eight Belkas given the set by the cable and admitted at their answer over ESB, and with
  `--download 50`, 50 kB of each Belka's record over SMP on ESB, its pace and the packets, `--sleep`
  sending the Belkas to sleep first, `--joined 4` downloading through four Povodoks joined to the
  phone, each on a channel of its own;
- **SMP over ESB** (`tests/test_smp_esb.c`): a request of 600 B out and an answer of 2 000 B back in
  one period, then with a fifth of the packets lost; an answer from another Belka and a spoilt MIC
  refused; two Povodoks to one Belka, each with its own count; a request let go after 3 s; the queue
  of 4;
- **the download's round** (`tests/test_fetch.c`): three Belkas asked in turn, a frame each, the
  files whole at their offsets; a missing file done at its error; a Belka never answering left to
  another Povodok after three requests, one answering and then silent gone after thirty; a download
  taken up again from the bytes given;
- **Povodok's round over ESB** (`tests/test_smp_round.c`): the set's table in three pieces and the
  session to every Belka taking this Povodok, each answered by group 64's own handling, a refused
  session's code kept, one switched off left after three tries, one taking another Povodok passed
  over; a number heard and not taken asked for 64/0 and taken with her chip; a frame from a Belka's
  port and its answer back by its token; a download of two files and a missing one, every answer to
  port 1401, the missing one said done, the end said once
- **the taking over the radio** (`tests/test_taking.c`): a Povodok gives a new Belka the set, 64/8
  and 64/9 done by group 64's own handling, another new Belka hearing every fragment and taking
  none; a 64/8 sent again no new start, a frame but 64/8 under the search's key and a 64/9 not
  under the agreed key dropped; another Povodok beginning anew and finishing, the first failing in
  its time; one answering no one and one refused, both failed; the CALLs saying it twice, the new
  Belka on ESB on the search's channel and back to the CALLs after 10 s
- **SMP and group 64 against Python** (`tests/test_smp.c`): 78 requests built by Python's
  `cbor2` — the lock refused and passed, and written again for the card's command and the
  forgetting, spent by the next frame; every command of the group, the codes for a wrong value,
  a wrong op, an unknown command, a stream cut anywhere — answered by the C and read back in
  Python as `COMMANDS.md` says; the software SHA-256 and HMAC held to `hashlib`. zcbor's C sources
  come from its Python package of the SDK's version, `pip install zcbor==0.9.1`;
- **the live view's messages** (`tests/test_live.c`): a period's gathering with a Belka passed by
  another Povodok, 47 Belkas raw at 100 Hz in one message of 1 400 B and the 48th in a second,
  the state alone in 5 B — read back in Python by `tools/live_view.py` and built there again,
  byte for byte; the quaternion's packing, the smallest three, unpacked in Python within its step;
- **the turn** (`tests/test_orient.c`) against synthetic motion at 100 steps a second: a sensor
  still and tilted takes its tilt from gravity at once; 90° turned in a second integrated within
  2°; a gyro's bias of 2 °/s held under 4° and learned away within thirty seconds, or taken off by
  the calibration; a rocking of ±20° at 1 Hz followed within 3°; the heading from the gyro alone;
- **the set by the cable** (`tests/test_setfile.c`): the file `tools/strelka_set.py` writes, read
  as a Belka reads it; one written by hand, in another order and case, read too; a key missing,
  twice or out of range refused; and 64/19 in the SMP's requests, the set's key opened under the
  write's own lock;
- **the hoof's sensor onto the grid** (`tests/test_resample.c`): the LSM6DSV320X at 7 680 Hz,
  1 % fast and 1 % slow, onto a grid of 4 kHz — every point once and in order, a ramp drawn
  exactly, a sine within 3 steps; three samples lost and the points between left missing; samples
  from before period 0 left; the ring's head byte by byte and the sensors' tables, the LSM6DSV320X's
  rates, ranges and codes among them (`tests/test_ring.c`);
- **the calibration** (`tests/test_cal.c`, `tests/test_gain.c`): from six faces, its answers and
  numbers as `tools/strelka_cal.py`'s, the high-g channel's from the same faces; the live view's
  steps calibrated as `tools/strelka_record.py`'s, 1 200 of them;
- **the settings' table** (`tests/test_unit_table.c`): every value at its default when nothing is
  kept; a value set by its name, within its limits, for its kind of unit alone; a kept table taken
  back whole, a spoilt or short one leaving the defaults; an earlier layout's taken, a later not;
- **the boot log** (`tests/test_bootlog.c`): a step's result from its errno and the first failure
  kept, the step a start stopped in, the end told by the next start's reset, three records as
  `BOOT.LOG`'s text with a damaged one left out; a Belka's and Povodok's line printed the same by
  `tools/strelka_bootlog.py`, byte for byte.

Beside it, **a Povodok simulated in Python** for the application to be written against before a
board exists: [`../tools/povodok_sim.py`](../tools/povodok_sim.py) listens on 1337 and on a port for
each Belka, speaks the lock, group 64 whole, the system and the images groups and, on a Belka's
ports, the files' group with a record built by `strelka_record.py`;
[`../tools/smp.py`](../tools/smp.py) is the client, [`../tools/live_view.py`](../tools/live_view.py)
the live view's receiver, the messages streamed over UDP with a made-up motion in them; `python3
tools/test_povodok_sim.py` drives the one with the other, the record downloaded and read back to the
byte.

The analysis under [`../analysis/`](../analysis/) and the record's tools under
[`../tools/`](../tools/) have their own tests; `.github/workflows/check.yml` runs them all.

## Built, not run

**The three build against nRF Connect SDK v3.4.0** — Zephyr 4.4.0, Zephyr SDK 1.0.1 — with sysbuild,
MCUboot and the signed update package beside the application, for the target
`nrf54lm20dk/nrf54lm20a/cpuapp`, the FLPR's program for `nrf54lm20dk/nrf54lm20a/cpuflpr`; the build
was made on a Linux host without the kit, so **nothing has run on hardware**. What the first build
taught, now in the files: the frame's head is in the radio's own order; MCUboot's recovery over CDC
ACM wants the one CDC node and no console of its own; a unit's `sysbuild/mcuboot.overlay` takes
the place of MCUboot's own and so names MCUboot's code partition, else MCUboot is linked in the
first slot; the kit's console UART is SERIAL20, the card's
SPIM20's instance, so on the kit the console is the USB port alone; MPSL's FEM-only cut, the
Belka's, left two callbacks unresolved on the nRF54LM20A, since the SDK's MCUmgr reboot hook calls
`mpsl_uninit()` whenever MPSL is in — the hook given a prompt in the Belka's `Kconfig` and turned
off in its `prj.conf`, by Nordic's advice, mends it with no patch, and Povodok keeps MPSL whole for
its Bluetooth LE, released by `bt_disable()`; the nRF7002's node wants every band's power named.

**What a review against the pages then found**, read against the SDK's sources, and what was done:
the USB driver waits for VBUS without end unless told otherwise, so MCUboot and the application
would have stood still off the cable — the wait is bounded, the application enables the device on
the stack's VBUS message alone, and MCUboot's wait for a command is gated on VBUS by NIC-SDK's VBUS gate
and its patch, since MCUboot has no hook in it and its pin hook, which the module answered before, is
never asked; the data-ready's interrupt was connected to GPIOTE20's line 0 while the application
core's interrupt group is 1, so it never ran — the pin goes through nrfx now, its channels allocated
beside Zephyr's GPIO driver, its handler on the driver's line; every sample carries the stamp taken
in the interrupt, and a lagging reader's repeat is dropped; the sensor's thread owns the record, a
stop from a magnet or the card's fault being a request it serves; a full card is a short write in
FatFs, not an error code; the Belka lets its file system go to the host on the cable and takes it
back to record; the fragment's nonce names the receiver, and the counts outlive a start; the MISS
names its sender; the first hold of magnet A is the switching-on hold, no gesture. Each file says in
its head that it is built and unrun.

| image | flash | RAM |
|---|---|---|
| Belka | 332 kB of 958 with SMP over ESB, the taking and the link, the FLPR's 24 kB at `0x78000` right above the Belka's 384 KB, in the one slot — the merged image signed and sent, 418 kB, the one image of the Belka, Zvjozdočka, Ugoljok and Kryska | 142 kB of RAM_00's 256, the filter's 16 kB of samples in it; the card's buffer of 128 kB, the ring's 25 kB and the FLPR's 96 kB in RAM_01 (`FIRMWARE.md`, The sensor on the FLPR) |
| the FLPR | 24 kB, inside the Belka's image | 29 kB of its 96 |
| Povodok | 859 kB of 1 950, its one slot, the nRF7002's driver and its firmware in it | 399 kB of 511, the link's thread, its queue of 12 packets and ESB's FIFOs in it, the network's 32 sockets and the phone's frames and queue in it, SMP over ESB's queue of four frames and port 1401's ring of four |
| MCUboot | the Belka's 89 kB of 96, the watchdog fed; Povodok's 83 kB of 96 | 37 kB; 39 kB |

**What the PMIC's build taught** (step 4 of the three boards): the SDK's LED driver for the nPM1300
keeps the modes its devicetree gives it and refuses a LED not in the host's mode, so the light
writes the PMIC's LED registers itself, through the MFD, and the devicetree names no LED node — the
PMIC's reset modes, the charger's error on LED0 and its charge on LED1, stand until the firmware
takes the light; the charger's driver writes the USB input's limit as the startup limit too, so a
cable plugged in again keeps it; ship mode is asked of the regulators' node,
`regulator_parent_ship_mode()`, so each overlay names that node, with no regulator under it;
the Belka's SD stack and FatFs serve Kryska's SD NAND as the card, built with no warning of its
own. The fuel gauge's cell model is the SDK sample's, a Li-ion
cell's, until the cell is profiled. The development kit has no PMIC on TWIM30's pins, P0.04 and
P0.03 — its own nPM1300 is set from nRF Connect for Desktop's Board Configurator (the kit's guide,
2.2) — so with no PMIC answering a unit starts as switched on, its light and its gauge silent,
Povodok never off by itself; on the kit the PMIC's trials take Nordic's nPM1300 EK, wired to P0.04,
P0.03 and P0.00.

**What the review of the PMIC's code found** (2 November 2026), read against the SDK's sources and
the sheets, and what was done: a restart off the cable — an update's swap, the factory settings, a
set given over the network, the watchdog — went into ship mode, as the hold's code had before, so
that an update would have been reverted for want of its confirmation; the reset's cause keeps the
unit on now, a mark in GPREGRET[1] saying the off on the cable and the start after the factory
settings. A Povodok switched on by magnet A off the cable went off after 5 min; the count waits for
a cable seen. After a soft reset the light took the PMIC's LEDs for the charger's while they were
still the host's; their modes are written at the start, and the light goes dark at once on the way
off. The factory settings could not be made with the unit off, both magnets held at its start
counting nothing; they are counted from magnet A's coming, and the start after them alone waits for
the magnets to be let go (since 7 November the unit on alone, both put on and magnet A let go after
6 to 8 s, the magnets at a start counting nothing). Kryska's devicetree served the nPM1300 alone, as
every board now has it. The watchdog runs on through a soft reset and MCUboot fed it not: MCUboot
feeds it now, and the firmware until main installs its own. Ship mode had no way out if the PMIC did
not take it: it is tried again each second, a cable come back restarts into the idle, and System OFF
follows. Magnet A's state was read before its events were listened to, a release between them lost;
listened to first now, and the PMIC's events left pending by the last run cleared at the start, so
that one does not hold PMIC_INT high. The fuel gauge was reached from three threads without a lock,
the PMIC's measurement too; both are under one now. The USB input's limit reached the PMIC as its
startup limit alone, 100 mA standing until a replug; it is applied at every start. The empty cell
was the gauge's 0 %, which the sample's Li-ion model would have given on a LiFePO4 cell's plateau;
the end voltage decides now, ten seconds under it. Kryska's stub named its fault at the start, its
light held red; only once a record is asked of it now. BOARD.md gave the NTC's B over 25–85 °C where
the PMIC's table, and the devicetree, take 25–50 °C.

**What a second review of the PMIC's code found** (2 November 2026), and what was done: the factory
settings kept the fuel gauge's state, the restart after them writing the old cell's state back to
the store just forgotten; that restart keeps nothing now. The idle on the cable trusted a
VBUS-removed event once seen, which a bounce of the plug can raise with the cable in, and ship mode
was written before VBUS was read; the idle reads VBUS itself now, and ship mode's tries read it
before each. A unit idling on the cable had the watchdog fed by a timer for ever, so that a hang
there was never reset, and a reset there came back switched on; the timer stops at the idle, which
feeds the watchdog from its own loop, as ship mode's tries do, and sets its mark again, and the
timer feeds for the first minute of a start at the most. The off ran on the sensor thread's 2 048 B,
with the settings' write and the log's flush, an overflow halting the processor and the watchdog's
reset bringing the unit back on; main's thread takes it now, Povodok's too, off the system work
queue. The factory settings restarted after 500 ms, their orange of 2 s cut short; they restart
after it. A record asked with no card, and always of Kryska, whose stub has none, failed with no
fault named; it names *no card* now. Magnet A's press in the idle was a flag tested and cleared in
two steps, a press between them lost; it is taken in one now. A reset by the pin or by a debugger
went into ship mode, the probe losing the target; it keeps the unit on now. The light's drive and
its hand-over to the charger ran from two threads with no lock, so that the dark on the way off
could be skipped; one now. Two are written into `FIRMWARE.md`, not changed: a PMIC that fails at the
start leaves the unit on, as on the development kit, magnet A dead and the PMIC's own 10 s the
rescue; both magnets held on past 10 s bring the PMIC's restart too, and nothing more.

**What the simulated set found**, and what was done: the search's draw was the low 16 bits of a
CRC-32 over the ID and the attempt — a CRC is linear, so two Belkas that drew one number at one
attempt drew one number at every attempt and the collision never resolved; the draw is SplitMix64's
now, `PRINCIPLE.md` with it. A Belka that lost the set began its sweep of the channels in the very
second another Povodok stood up as the first, so the whole set went deaf for 0.8 s after every
takeover; the sweep takes the set's own channel every other period now. A Povodok switched on while
another stood as the first took over with its own time and a stopped record; it listens a second
first, taking the set's time and state. A PASS from Povodok 0 read as the receiver's own hearing.

**What a second review found** (21 October 2026), read against Zephyr's sources, and what was done:
the TCP transport's table of connections was reached from three threads with no lock, so an answer
could go to a connection that had been closed and taken by another client — the table and every send
are under one mutex now, a request's buffer carries the connection's count on its slot and an answer
to a connection gone is dropped, and a connection has one request in flight at a time, the stream
read no further until it is answered; the table's bounds check wrapped in 32 bits, so an offset near
the top let a piece be written before the buffer; the card's format named the wrong drive, FatFs
wanting `SD:`; a Belka took the set's time from the last SYNC of a period and another Povodok's
SYNC, a period behind, could undo a move, both from the taken SYNC now; a Belka heard by a first
that was not Povodok 0 read as passed; the factory settings kept the password; a Belka's measurement
passed by another Povodok never reached the map; a search while the set records would have silenced
the SYNCs, refused now; SMP's versions 0 and 1 are taken alike everywhere. What is open of it is
in `STATUS.md`.

**Not written yet**, in the order the kit asks for them:

1. **the link on the kit**: the link is written and built (`shared/link.h`, `shared/link_radio.c`,
   `shared/link_belka.c`, `shared/link_povodok.c`) — Strelka's frame and ESB taking turns by
   Nordic's way, `esb_init()` when the set is given over to ESB and `esb_disable()` when the SYNCs
   return, the radio handed over clean, every action started by TIMER22 through the DPPI — and
   not run; the kit measures the figures marked its own in `shared/link.h` and `shared/clock.h`
   (`FIRMWARE.md`, *The inside link*), the first thing tried on it; a Belka's record paused by the
   link runs on, on its own clock;
2. SMP over ESB is written — MCUmgr's transport on the Belka (`shared/smp_link_belka.c`), a
   Belka's frame from 64/27, the table, the session, 64/0 of a number not taken and the download
   on port 1401 from Povodok (`shared/smp_link_povodok.c`, `common/smp_round.c`), the fragments'
   counts kept every 1 024 — and so is the taking over the radio, 64/8 and 64/9
   (`common/taking.c`), begun by 64/13; both built with the Belka and Povodok, the link calling
   them;
3. the fallback's FIFO at the raw rates, emptied by a timer — its reader `imu_read_fifo` written,
   the timer not — wanted only should the FLPR not prove itself (`FIRMWARE.md`, Reading the
   sensor);
4. the set's map's measurements on the radio (the live view over UDP, the lead's network, the
   Wi-Fi and the name and password over Bluetooth LE are written, unrun);
5. Kryska's SD NAND served as the Belka's card, built, unrun — the first thing for the kit with a
   CSNP1GCR01-BOW on its SPIM20 pins: its identification, a record to the memory's end, the power
   pulled mid-record, the disk on the cable;
6. the fuel gauge's model of each cell, made by Nordic's nPM PowerUP from the cell on the bench,
   in the place of the SDK sample's (`FIRMWARE.md`, The PMIC);
7. the FLPR idle between two data-readies, woken by the data-ready's interrupt — GPIOTE20's
   second line or the VPR's event interface, the kit's to settle — its loop polling the stamp at
   the core's full speed until then (`FIRMWARE.md`, The sensor on the FLPR);
8. the set asleep: the four states of power are written — idle, the crystal held; asleep, the
   crystal, TIMER22 and the constant latency let go, half a millisecond's listening a second on
   2480 MHz for a train; the first's START and CHECK; the sensor's supply and the card's off, their
   lines let go first, both on again awake — built, the host's tests passing, unrun on the kit,
   which measures the train's pitch
   of 160 µs, the radio's turn between two packets, and the crystal's start asleep within the
   listening's margin (`FIRMWARE.md`, The power; `PRINCIPLE.md`, The set asleep and awake).

## Building

nRF Connect SDK v3.4.0 (`FIRMWARE.md`, The platform), set up as it was for the first build, on
Linux with Python 3.12 or newer, cmake, ninja, `dtc` and `gperf`:

```
python3 -m venv ncs-venv && . ncs-venv/bin/activate && pip install west
west init -m https://github.com/nrfconnect/sdk-nrf --mr v3.4.0 ncs && cd ncs
west update --narrow -o=--depth=1
pip install -r zephyr/scripts/requirements-base.txt -r nrf/scripts/requirements-build.txt "cbor2<5.7"
```

The Zephyr SDK 1.0.1: its minimal bundle unpacked, the Arm toolchain's tarball and the RISC-V one,
`riscv64-zephyr-elf`, for the FLPR, unpacked **inside its `gnu/` folder**, then `./setup.sh -c`;
`ZEPHYR_SDK_INSTALL_DIR` names it. Then the patches, once: NIC-SDK's for MCUboot, the VBUS gate's, into the workspace's
`bootloader/mcuboot`; the firmware's two, the USB disk's write-protection and the file download's
failed read, into `zephyr` (`patches/patches.yml` says what each is); then the builds, from the
workspace:

```
west patch -b <NIC-SDK>/nrf/patches -l <NIC-SDK>/nrf/patches/patches.yml apply
west patch -b <repo>/firmware/patches -l <repo>/firmware/patches/patches.yml apply
```

```
west build -b nrf54lm20dk/nrf54lm20a/cpuflpr --no-sysbuild -d build-flpr <repo>/firmware/flpr
west build -b nrf54lm20dk/nrf54lm20a/cpuapp --sysbuild -d build-belka <repo>/firmware/belka
python3 <repo>/firmware/flpr/merge.py build-belka build-flpr
west build -b nrf54lm20dk/nrf54lm20a/cpuapp --sysbuild -d build-povodok <repo>/firmware/povodok
```

The Belka is two programs, the FLPR's apart, as Nordic's guide asks
(`nrf54l_signing_with_payload.rst`): `merge.py` merges them and signs the whole with the key and
the command the Belka's build used, into `build-belka/belka_flpr.signed.hex`, flashed after
MCUboot, and `belka_flpr.signed.bin`, the update. On the kit, untried:

```
west flash -d build-belka --domain mcuboot
west flash -d build-belka --domain belka --hex-file build-belka/belka_flpr.signed.hex
```

The sensor on the main core instead, the fallback, one program, flashed whole by `west flash`:

```
west build -b nrf54lm20dk/nrf54lm20a/cpuapp --sysbuild -d build-belka <repo>/firmware/belka -- -Dbelka_EXTRA_DTC_OVERLAY_FILE=<repo>/firmware/belka/boards/sensor_on_app.overlay -Dbelka_CONFIG_STRELKA_SENSOR_FLPR=n
```

**The console over RTT**, for the development kit alone: the log through the kit's own J-Link on
its DEBUGGER USB cable, so that no second cable is needed to read it, with the extra configuration
`shared/rtt.conf` added to the build, read with SEGGER's RTT Viewer or `JLinkRTTClient`; built for
the Belka, not run, `merge.py` then run on its folder as on `build-belka`:

```
west build -b nrf54lm20dk/nrf54lm20a/cpuapp --sysbuild -d build-belka-rtt <repo>/firmware/belka -- -Dbelka_EXTRA_CONF_FILE=<repo>/firmware/shared/rtt.conf
```

Without a key named, sysbuild signs the images with MCUboot's own development key and says so;
the maker's key, which is not in the repository, goes in as `SB_CONFIG_BOOT_SIGNATURE_KEY_FILE`
on the command line. The module's overlay differs from the kit's in one block, the crystal's load
capacitance, commented out in the overlays.
