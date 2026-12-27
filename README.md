<div align="center">

<img src="NIC-Strelka.jpg" width="420"/>

★ N.I.C. ★

# NIC-Strelka

**English** · [Čeština](README.cs.md) · [Русский](README.ru.md)

**The motion of an animal, for a veterinary examination** — small units fastened on the legs,
the trunk and the head of a dog, a horse or a cow record how it moves, every unit on one common
time, so that each leg, the trunk and the head can be laid side by side, step by step. Live on the
vet's phone wherever the radio reaches, and the whole record afterwards.

[![License: MIT](https://img.shields.io/badge/License-MIT-red.svg)](https://opensource.org/licenses/MIT)
[![License: CERN-OHL-P v2](https://img.shields.io/badge/License-CERN--OHL--P%20v2-red.svg)](https://ohwr.org/cern_ohl_p_v2.txt)
![Version: 0.9 — concept](https://img.shields.io/badge/version-0.9%20concept-blue.svg)

</div>

> ⚠️ **Concept 0.9:** a design on paper, the boards described for drawing, each unit on its own —
> the Belka, [Kryska](kryska/README.md), the small Belka, and Povodok — the firmware built against
> the SDK for each, ESB's turns by Nordic's way, the application's base in Flutter with its six
> menus, the calibration computed by the Belka itself, the record on NIC-SDK's MUF, a boot log in
> every unit; nothing has run on hardware yet; it waits for boards to run on. The drawn boards come
> after 0.9.

> ⚠️ **The radio rules — read before switching on.** Strelka transmits on 2.4 GHz, and Povodok on 5
> GHz Wi-Fi as a client: set the access point it joins to your country and to 5 GHz. The Czech
> Republic's and the EU's rules, quoted, are in [`REGULATIONS.md`](REGULATIONS.md); elsewhere the
> national office's.

## What it is

A set of identical units, one to thirty-two, fastened on the animal by hook and loop, on a strap
or a hoof boot. Each carries a motion sensor, a radio with its processor, a card for the whole
examination and a cell for fifteen minutes at least. One to four Povodoks round the animal give
the set its time and pass what it measures to the phone or the computer.

**Everything on the animal:** no camera, no walkway. **One set for any animal**, fitted by the
number of units it carries. **Only the motion:** Strelka does not track where the animal goes.

**To replace the cheap sensor sets sold today** — at their price or below if it can be, better in
any case.

## Do you know this?

Nothing is built yet, so an answer can still change the design. One sentence is enough, “not worth
it” too. GitHub needs an account, e-mail does not.

- **Do you examine lame horses or dogs?** What do you want to see on the phone while you stand
  beside the animal?
  → [answer on GitHub](https://github.com/Project-NIC/NIC-Strelka/issues/new?title=NIC-Strelka%3A%20Do%20you%20examine%20lame%20horses%20or%20dogs%3F&body=Do%20you%20examine%20lame%20horses%20or%20dogs%3F%20What%20do%20you%20want%20to%20see%20on%20the%20phone%20while%20you%20stand%20beside%20the%20animal%3F%0A%0AAnswer%3A%20) · [by e-mail](mailto:n.i.c.laboratories@gmail.com?subject=NIC-Strelka%3A%20Do%20you%20examine%20lame%20horses%20or%20dogs%3F&body=Do%20you%20examine%20lame%20horses%20or%20dogs%3F%20What%20do%20you%20want%20to%20see%20on%20the%20phone%20while%20you%20stand%20beside%20the%20animal%3F%0A%0AAnswer%3A%20)
- **Do you put bandages, boots or sensors on animals?** What stays on a leg without being chewed
  or pawed off?
  → [answer on GitHub](https://github.com/Project-NIC/NIC-Strelka/issues/new?title=NIC-Strelka%3A%20Do%20you%20put%20bandages%2C%20boots%20or%20sensors%20on%20animals%3F&body=Do%20you%20put%20bandages%2C%20boots%20or%20sensors%20on%20animals%3F%20What%20stays%20on%20a%20leg%20without%20being%20chewed%20or%20pawed%20off%3F%0A%0AAnswer%3A%20) · [by e-mail](mailto:n.i.c.laboratories@gmail.com?subject=NIC-Strelka%3A%20Do%20you%20put%20bandages%2C%20boots%20or%20sensors%20on%20animals%3F&body=Do%20you%20put%20bandages%2C%20boots%20or%20sensors%20on%20animals%3F%20What%20stays%20on%20a%20leg%20without%20being%20chewed%20or%20pawed%20off%3F%0A%0AAnswer%3A%20)
- **Do you study how animals move?** Do you need how hard the hoof strikes, or only when the leg
  lands and leaves the ground?
  → [answer on GitHub](https://github.com/Project-NIC/NIC-Strelka/issues/new?title=NIC-Strelka%3A%20Do%20you%20study%20how%20animals%20move%3F&body=Do%20you%20study%20how%20animals%20move%3F%20Do%20you%20need%20how%20hard%20the%20hoof%20strikes%2C%20or%20only%20when%20the%20leg%20lands%20and%20leaves%20the%20ground%3F%0A%0AAnswer%3A%20) · [by e-mail](mailto:n.i.c.laboratories@gmail.com?subject=NIC-Strelka%3A%20Do%20you%20study%20how%20animals%20move%3F&body=Do%20you%20study%20how%20animals%20move%3F%20Do%20you%20need%20how%20hard%20the%20hoof%20strikes%2C%20or%20only%20when%20the%20leg%20lands%20and%20leaves%20the%20ground%3F%0A%0AAnswer%3A%20)

<details>
<summary><b>More questions</b></summary>

- **Do you judge lameness?** By eye or with an instrument, and what does not suit you about the
  instrument?
  → [answer on GitHub](https://github.com/Project-NIC/NIC-Strelka/issues/new?title=NIC-Strelka%3A%20Do%20you%20judge%20lameness%3F&body=Do%20you%20judge%20lameness%3F%20By%20eye%20or%20with%20an%20instrument%2C%20and%20what%20does%20not%20suit%20you%20about%20the%20instrument%3F%0A%0AAnswer%3A%20) · [by e-mail](mailto:n.i.c.laboratories@gmail.com?subject=NIC-Strelka%3A%20Do%20you%20judge%20lameness%3F&body=Do%20you%20judge%20lameness%3F%20By%20eye%20or%20with%20an%20instrument%2C%20and%20what%20does%20not%20suit%20you%20about%20the%20instrument%3F%0A%0AAnswer%3A%20)
- **Would you have two minutes for a calibration before an examination?** Each unit is laid on its
  six faces, 5 seconds each. Would you do it, and how often?
  → [answer on GitHub](https://github.com/Project-NIC/NIC-Strelka/issues/new?title=NIC-Strelka%3A%20Would%20you%20have%20two%20minutes%20for%20a%20calibration%20before%20an%20examination%3F&body=Would%20you%20have%20two%20minutes%20for%20a%20calibration%20before%20an%20examination%3F%20Each%20unit%20is%20laid%20on%20its%20six%20faces%2C%205%20seconds%20each.%20Would%20you%20do%20it%2C%20and%20how%20often%3F%0A%0AAnswer%3A%20) · [by e-mail](mailto:n.i.c.laboratories@gmail.com?subject=NIC-Strelka%3A%20Would%20you%20have%20two%20minutes%20for%20a%20calibration%20before%20an%20examination%3F&body=Would%20you%20have%20two%20minutes%20for%20a%20calibration%20before%20an%20examination%3F%20Each%20unit%20is%20laid%20on%20its%20six%20faces%2C%205%20seconds%20each.%20Would%20you%20do%20it%2C%20and%20how%20often%3F%0A%0AAnswer%3A%20)
- **Do you charge a set of instruments at your clinic?** How many at once, and what holds you up?
  → [answer on GitHub](https://github.com/Project-NIC/NIC-Strelka/issues/new?title=NIC-Strelka%3A%20Do%20you%20charge%20a%20set%20of%20instruments%20at%20your%20clinic%3F&body=Do%20you%20charge%20a%20set%20of%20instruments%20at%20your%20clinic%3F%20How%20many%20at%20once%2C%20and%20what%20holds%20you%20up%3F%0A%0AAnswer%3A%20) · [by e-mail](mailto:n.i.c.laboratories@gmail.com?subject=NIC-Strelka%3A%20Do%20you%20charge%20a%20set%20of%20instruments%20at%20your%20clinic%3F&body=Do%20you%20charge%20a%20set%20of%20instruments%20at%20your%20clinic%3F%20How%20many%20at%20once%2C%20and%20what%20holds%20you%20up%3F%0A%0AAnswer%3A%20)
- **Do you work with Visual3D, QTM or Nexus in a laboratory?** Does your program open a C3D file
  with analog channels alone, no markers?
  → [answer on GitHub](https://github.com/Project-NIC/NIC-Strelka/issues/new?title=NIC-Strelka%3A%20Do%20you%20work%20with%20Visual3D%2C%20QTM%20or%20Nexus%20in%20a%20laboratory%3F&body=Do%20you%20work%20with%20Visual3D%2C%20QTM%20or%20Nexus%20in%20a%20laboratory%3F%20Does%20your%20program%20open%20a%20C3D%20file%20with%20analog%20channels%20alone%2C%20no%20markers%3F%0A%0AAnswer%3A%20) · [by e-mail](mailto:n.i.c.laboratories@gmail.com?subject=NIC-Strelka%3A%20Do%20you%20work%20with%20Visual3D%2C%20QTM%20or%20Nexus%20in%20a%20laboratory%3F&body=Do%20you%20work%20with%20Visual3D%2C%20QTM%20or%20Nexus%20in%20a%20laboratory%3F%20Does%20your%20program%20open%20a%20C3D%20file%20with%20analog%20channels%20alone%2C%20no%20markers%3F%0A%0AAnswer%3A%20)
- **Do you shoe horses, or work with plastic shoes?** Where in the shoe would a small sensor
  survive?
  → [answer on GitHub](https://github.com/Project-NIC/NIC-Strelka/issues/new?title=NIC-Strelka%3A%20Do%20you%20shoe%20horses%2C%20or%20work%20with%20plastic%20shoes%3F&body=Do%20you%20shoe%20horses%2C%20or%20work%20with%20plastic%20shoes%3F%20Where%20in%20the%20shoe%20would%20a%20small%20sensor%20survive%3F%0A%0AAnswer%3A%20) · [by e-mail](mailto:n.i.c.laboratories@gmail.com?subject=NIC-Strelka%3A%20Do%20you%20shoe%20horses%2C%20or%20work%20with%20plastic%20shoes%3F&body=Do%20you%20shoe%20horses%2C%20or%20work%20with%20plastic%20shoes%3F%20Where%20in%20the%20shoe%20would%20a%20small%20sensor%20survive%3F%0A%0AAnswer%3A%20)

</details>

## The parts

| part | what it is |
|---|---|
| <img src="pictures/belka.jpg" width="90"/><br/>[**Belka**](PARTS.md) | the unit fastened on the animal, with its sensor and its card, on its own base board, [Materinka](BOARD.md), whose core every unit shares. |
| <img src="pictures/zvjozdocka.jpg" width="90"/><br/>[**Zvjozdočka**](PARTS.md) | the Belka for industry, with the ICM-42686-P's raw data up to 32 kHz: for machines in a hall, a set of its own with its own Povodok |
| <img src="pictures/ugoljok.jpg" width="90"/><br/>[**Ugoljok**](PARTS.md) | a concept: the Belka for large shocks on the hoof, with the LSM6DSV320X to ±320 g in a sturdier box; described but not made, whoever needs it builds it. Kryska, with the same sensor, serves the shocks' examinations meanwhile |
| <img src="pictures/povodok.jpg" width="90"/><br/>[**Povodok**](BOARD.md#povodok) | the set's commander, one to four in a set for the reach: it sends the time, gathers what the phone asks for and passes it on, by USB or Wi-Fi; its own Materinka with the Wi-Fi module, neither sensor nor card — its board in [`BOARD.md`](BOARD.md#povodok), its firmware in [`FIRMWARE.md`](FIRMWARE.md), its link to the phone in [`PHONE.md`](PHONE.md) |
| <img src="pictures/materinka.jpg" width="90"/><br/>[**Materinka**](BOARD.md) | the base board every unit is built on: one core drawn the same, each unit its own |
| <img src="pictures/kryska.jpg" width="90"/><br/>[**Kryska**](kryska/README.md) | the small Belka, for small animals and the ordinary examinations: its memory on its board, built sturdy as standard |
| <img src="pictures/pusinka.jpg" width="90"/><br/>[**Pušinka**](APP.md) | the application on the vet's phone or a computer; its base in [`app/`](app/) |
| <img src="pictures/stykovka.jpg" width="90"/><br/>[**Stykovka**](PARTS.md#the-inlet) | part of the hardware: the five-pin magnetic contact, Promax's NC2347-05B on the cable against the NF2347-05B in the unit's lid, on a lead or on a station for the whole set with a USB hub, the station not designed yet. It serves the charge and USB to a computer alone, a computer copying every unit at once |
| <img src="pictures/korabl.jpg" width="90"/><br/>[**Korabl**](koroljov/README.md) | the box of a unit, each of its own size: the sealed case, its window for the light, its fastening |
| <img src="pictures/semjorka.jpg" width="90"/><br/>[**Semjorka**](koroljov/README.md) | the case that carries a whole set |
| <img src="pictures/koroljov.jpg" width="90"/><br/>[**Koroljov**](koroljov/README.md) | the builder: the unit and the set as a structure — the Korabls, the unit on the body, Stykovka and Semjorka |

Why the dogs, and what the names mean, is under [Names](NAMES.md).

**Pušinka's screens, sketched** — an idea, not the finished look; every one in
[`APP.md`](APP.md), *The menus*:

<table align="center"><tr>
<td align="center"><img src="app/mockups/en/measurement-a-choice.png" width="290"/><br/>
the measurement: the session's units</td>
<td align="center"><img src="app/mockups/en/measurement-c-curves.png" width="290"/><br/>
the live view's curves</td>
<td align="center"><img src="app/mockups/en/data-b-download.png" width="290"/><br/>
the download into one C3D</td>
</tr></table>

## How it works

```
  Pušinka, on a phone or a computer
        │  USB on the magnetic contact, or Wi-Fi at 5 GHz:
        │  Povodok a client of a phone's hotspot, a laptop or a building's network
  Povodok 1 … 4, the leashes — the first commands
        │  Strelka's own 2.4 GHz radio: each Povodok's SYNC in a slot of its own;
        │  a Belka sends in a slot of its own, on its own clock between the SYNCs
  ┌─────┼──────┬────────┐
Belka Belka  Belka …  Belka       each hears any of the Povodoks; none relays
                                  (up to 32 units in a set)
```

- **One time for the whole set.** Each Povodok sends its SYNC every 20 ms; each Belka steers its
  sensor's clock a tick at a time until its samples fall on the set's grid, so that every unit
  samples at the same instants, to microseconds.
- **The record whole in every Belka**, on its own microSD card, in Strelka's own format written
  down to the byte ([`RECORD.md`](RECORD.md)), with converters to C3D and CSV; what the radio
  misses stays on the card. A Belka computes nothing but its turn for the live view and its
  calibration from six faces: every analysis is the application's or a computer's.
- **The live view** at 50 or 100 Hz a unit, as quaternions or the raw steps: gathered by the
  first Povodok and sent on by a USB lead or Wi-Fi, or every Povodok on one Wi-Fi network sending
  what it hears ([`PRINCIPLE.md`](PRINCIPLE.md)).
- **The lock.** The application's password is checked by a challenge and its answer and never
  crosses the lead or the air; every packet between Povodok and the Belkas, and every SYNC, is
  signed by the set's key; a firmware boots only signed by its maker.
- **The download** over the radio; or each Belka on its cable as a disk, read-only while it is in
  a set; or the whole set in a Stykovka with a USB hub, a computer copying every disk at once.
- **No button:** two magnets, A and B, and a two-coloured light — on, off, the cell's state, the
  factory settings; the measurement started and stopped by the application
  ([`FIRMWARE.md`](FIRMWARE.md), *The magnets and the light*).

The board and its parts are in [`BOARD.md`](BOARD.md) and [`PARTS.md`](PARTS.md), the firmware in
[`FIRMWARE.md`](FIRMWARE.md), the application's side to the byte in [`PHONE.md`](PHONE.md) and
[`COMMANDS.md`](COMMANDS.md).

## What exists

<details>
<summary>Systems that measure a moving animal with inertial sensors on its body: the cheap sets,
the horse's, the dog's, the cow's</summary>

- **The cheap sets — what Strelka replaces.** Wireless MPU-9250 units sold four to a set, of the
  WitMotion WT901BLECL kind: Bluetooth LE 5.0, an output of up to 200 Hz, about $48 a unit
  ([RobotShop](https://www.robotshop.com/products/witmotion-witmotion-wt901blecl-mpu9250-high-precision-9-axis-gyroscope-accelerometer-magnetometer-3-axis-bluetooth-ahrs-imu-sensor-arduino)),
  at most four at once
  ([Desertcart](https://desertcart.lk/products/511015272-bluetooth-5-0-accelerometer-inclinometer-wt-9011-dcl-mpu-9250-high-precision-9-axis-gyroscope-angle-xy-0-2-accuracy-magnetometer-with-kalman-filter-low-power-3-axis-ahrs-imu-sensor-for-arduino)).
- **Horse.** The Equinosis Lameness Locator, sold to vets: sensors on the head, the pelvis and the
  right forelimb, the data streamed to a tablet while the horse trots
  ([University of Adelaide](https://www.adelaide.edu.au/vet/ua/media/528/Client-Brochure_2019-web.pdf),
  [Horse Sport](https://horsesport.com/magazine/business/pinpointing-lameness-with-technology/)).
  EquiMoves, a research system: up to eight synchronised sensors on the poll, the withers, the
  sacrum, the sternum and each leg
  ([Bosch et al., *Sensors* 2018](https://doi.org/10.3390/s18030850)).
- **Dog.** No system sold for dogs was found. The Lameness Locator with modified software was
  tried on trotting dogs ([Stenman, SLU 2019](https://stud.epsilon.slu.se/14611/)); GaitKeeper is
  a research system ([PMC5335924](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC5335924/)).
- **Cow.** Research only: accelerometers on the hind legs on four farms
  ([*Animal* 2015](https://resolve.cambridge.org/core/journals/animal/article/abs/lameness-detection-via-legmounted-accelerometers-on-dairy-cows-on-four-commercial-farms/2B43F96D169CE6C73F559435AE828915)),
  nine sensors on the body of cows with an induced forelimb lameness
  ([Leclercq et al., *Animal* 2025](https://pub.epsilon.slu.se/id/document/20449105)).

</details>

**How we know that it works:** on the same animal at the same time, Strelka shows what a system
sold to vets shows. For a horse that is such a system; for a dog and a cow, where none is sold, a
research system or the changes its published studies report.

## What it must do

1 to 32 units on any animal, about 100 Hz into memory and up to a few kHz, the live view at 50 or
100 Hz, one time to microseconds, 15 min a charge at least — every requirement with its range in
[`REQUIREMENTS.md`](REQUIREMENTS.md).

## Where to find what

The pages are in English.

| page | what |
|---|---|
| **Start here** | |
| [`STATUS.md`](STATUS.md) | what is closed, what is open, what only a built unit can tell |
| [`COMPATIBILITY.md`](COMPATIBILITY.md) | what runs on which system, from which version, and why not elsewhere |
| [`REQUIREMENTS.md`](REQUIREMENTS.md) | what a set must do, in ranges |
| [`NAMES.md`](NAMES.md) | the dogs, and what the names mean; every part drawn |
| **For the vet and the user** | |
| [`APP.md`](APP.md) | what Pušinka, the application, does: its six menus, the calibration, the live view |
| [`app/mockups/`](app/mockups/) | Pušinka's screens sketched, a picture a screen |
| [`ANALYSIS.md`](ANALYSIS.md) | the lameness measures, a first skeleton after the published methods |
| [`RECORD.md`](RECORD.md) | what a Belka writes on its card, to the byte, the set's table in it |
| **The hardware** | |
| [`PARTS.md`](PARTS.md) | the parts, each with the requirement it meets |
| [`BOARD.md`](BOARD.md) | Materinka, the base boards of the three units — the schematic as nets, the values, the bill of materials |
| [`kryska/`](kryska/README.md) | Kryska, the small Belka, for small animals |
| [`koroljov/`](koroljov/README.md) | Koroljov, the builder: the Korabls, the unit on the body, Stykovka and Semjorka |
| [`board/`](board/) | the parts and nets as a list and as a netlist for EasyEDA; the block diagrams; the scripts that draw them |
| [`REGULATIONS.md`](REGULATIONS.md) | the radio rules, the Czech Republic's and the EU's, quoted from their texts |
| **The firmware and the radio** | |
| [`PRINCIPLE.md`](PRINCIPLE.md) | how it works: the set's rules, the radio, each block's physics and a rough calculation |
| [`FIRMWARE.md`](FIRMWARE.md) | what the Belka's and Povodok's firmware do, each on its own |
| [`firmware/`](firmware/) | the nRF Connect SDK projects of the three units, the FLPR's program, and the code they share, checked on the host |
| [`COMMANDS.md`](COMMANDS.md) | what the application, Povodok and the Belkas say to each other by SMP, to the byte |
| [`PHONE.md`](PHONE.md) | what the first Povodok and the phone say, to the byte |
| **The software and the tools** | |
| [`app/`](app/) | the application's base in Flutter: the protocol in Dart and Pušinka's six menus |
| [`tools/`](tools/) | the record's tools, to CSV and C3D; the firmware's tests; Černuška, a Povodok simulated; the set's file; the firmware's images for the application |
| [`analysis/`](analysis/) | the lameness measures' code and its checks on synthetic trots |
| [`calc/`](calc/) | the scripts behind every figure, their inputs with sources in `params.py`, and `check.py` |
| **Behind it** | |
| [`WHY.md`](WHY.md) | what was considered and set aside, and why |
| [`CONTRIBUTING.md`](CONTRIBUTING.md) | how a change comes in: the pages' form, the checks, what helps most |

## Open

What is closed, what is open and what only a built unit can tell is in [`STATUS.md`](STATUS.md).
The drawn boards come after 0.9.

The software under the MIT licence, see [LICENSE](LICENSE); the hardware design, the pages and the
pictures, under the CERN-OHL-P v2, see [LICENSE-HW](LICENSE-HW).

## Acknowledgements

To the AI assistant Claude (Anthropic), for its great help with this project.

Vive la résistance ! ✊
