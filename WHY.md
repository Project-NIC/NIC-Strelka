<div align="center">

# Why not

**The graveyard: what was weighed and set aside, and why.**

↑ [NIC-Strelka](README.md)

</div>

---

What was considered and set aside, and why — so that nobody takes it up again without knowing.

## The requirements

- **30 m to the phone.** Round a cow's body that asks a professional radio — a long-range mode,
  more power, a better antenna — and its price. The phone is reached through Povodok, on a table,
  a stand, a wall or a ceiling by the animal, never on it.
- **Up to 40 units in a set.** 32 cover an examination of any animal; the firmware keeps room for
  63.

## The architecture

- **Slots handed out as units come.** A slot given to each unit as it joins, compacted, or drawn
  at random, and moved when two collide, would let a set grow without numbering it — at the cost
  of the slots rearranged while others send, the messages to rearrange them, and the collisions
  to find. A fixed number a unit, its slot, given once at the pairing, needs none of it: the set's
  rules (`PRINCIPLE.md`, *The inside link*) are the simpler choice, and 63 units are more than an
  animal carries.

- **A TCP port for each Belka**, 1337 + n, so that any tool of SMP's would speak to a Belka as to
  Povodok. Each port held a listening socket with its TCP state from the start, some 1 kB each, and
  64 of them filled Povodok's RAM; the Belka's number goes inside the frame instead, in 64/27, on
  one port (`COMMANDS.md`, *A unit through Povodok*), as the set's own frame carries a unit's
  number in its head.

- **Eight connections at once on Povodok**, the application opening one for each unit, and TCP's
  keep-alive finding a phone gone after a minute and a half. Povodok speaks to one unit at a time
  over the radio, so that more connections made nothing faster; one phone holds one connection,
  every unit asked through it in turn, its units' frames waiting in a queue, and a phone silent
  for 3 s is let go (`PHONE.md`, *The link*).

- **The live view mended.** It goes over UDP, a message a period, and a message lost is left
  lost, the application showing the last it had: no resend, no counting of what is missing, no
  filling in. The record on the unit is the whole, downloaded over TCP and checked by its
  SHA-256; the live view is a look at the animal, and mending it would cost more than it gives.

- **A Belka relaying for another — parents and children, three generations.** The data fly
  twice and a level a period late, and a body stands between two Belkas on one animal as it
  stands between a Belka and a Povodok: from one BM20F to another at their best, 1 m and 50 dB of
  body, some 20 dB are in hand, and straight through the flesh nothing. Up to four Povodoks round
  the animal, each sending its own sync and hearing the Belkas, carry the reach instead; no
  Belka sends anything but its own.
- **A flood, every Belka that hears the sync repeating it at once.** Repeats sent together
  collide, and every Belka's radio would stay on to repeat; the Povodoks' own syncs carry the
  time, and a Belka that hears none keeps its clock and records on.
- **Repeaters named by the commander, each sending a copy of the sync at its own delay.** The
  Povodoks send their own syncs in fixed slots, so nothing is named and no Belka sends for the
  time.
- **The SYNC's flight left uncorrected.** The flight between the Povodoks counted in the
  clock's budget alone, nothing in the radio changed. Corrected instead (`PRINCIPLE.md`, *The
  clock loop*): the first Povodok stamps the others' SYNCs and sends each its flight in four bits
  the who left free, the SYNC staying as long. Leaving it uncorrected is the simpler way, taken
  up again if the chips do not keep up with the stamps or the kit shows the correction needless.
- **A live view above 100 Hz, a choice of rates, and a Belka sending again what the Povodoks
  missed.** The live view shows that the units sit and move as they should and that the signal
  holds; the record, at its own rate, is whole in every unit's memory and comes on the table. Raw
  steps at 200 Hz would fill the period and leave no room for the Povodoks to pass the first what
  it missed; more rates or a Belka's resend would take the air for nothing the analysis uses.
- **A live step's median, its RMS or a logarithmic sum.** The median drops a lone spike — the
  very strike that is looked for; the RMS loses the sign and the direction; a logarithmic sum is
  a soft peak with no meaning on signed values. The mean and the peak remain: the mean keeps the
  turn the gyro measures, so a model of the animal moves true; the peak shows a strike whole.
- **A mesh for the data too, every Belka repeating every packet.** Each packet would take the air
  once for every hop, every Belka's radio would stay on through every slot, and the firmware would
  time every repeat; what a far Belka sends unheard is not lost — it stays in its memory and
  comes afterwards.
- **Several commanders**, one on the head, one on each flank, passing data between them. The
  children choose their parents, so no relay is chosen by hand; one commander stays, Povodok.
- **A Belka as the commander, Vožak, talking to the phone over Bluetooth LE.** One radio shared by
  Bluetooth and the set's own periods took some 6 ms of every 20 ms and the timing's care, and
  Bluetooth was the narrowest link to the phone. One box more, Povodok, commands and reaches the
  phone by USB or Wi-Fi, and the Belka's firmware drops Bluetooth whole; Povodok keeps it for its
  first minutes alone, to receive the Wi-Fi network.
- **Povodok bridging to a commander on the animal**, so that the time would not hang on the
  handler's distance. It would be a second commander's code for one case; Povodok itself rides on
  the animal when the work is far from the phone.
- **Povodok measuring too**, the sensor and the card fitted on its board as on a Belka's. Its own
  steps would have to be passed beside the Belkas' — a number and a slot among theirs, a PASS of
  its own — a second path through the link for one unit; the board is one, and a Belka beside
  Povodok measures there.
- **Each Povodok to the phone, the phone keeping one of each, as the only way.** The phone would
  join up to four Povodoks at once — four addresses, a star through a router or the phone's own
  hotspot, and none of it over a phone's one USB port. The first Povodok gathers the set by the
  set's radio, the others passing it what it missed in the period's own free time, and the phone
  joins that one; the star is the third way, beside it, where a 5 GHz network takes every Povodok
  ([`PRINCIPLE.md`](PRINCIPLE.md), *The three ways of gathering*).
- **The data encrypted, and TLS to the phone.** The data are an animal's motion, nothing to hide;
  what is guarded is the set itself — signatures keep a stranger from commanding it, the password
  is checked by a challenge and never sent, and the set's key reaches a new Belka under ECDH, once.
- **Povodok on Ethernet**, a socket, and its power by PoE or a supply of its own: another chip on
  the board and a bigger box. Povodok's USB is a device, the phone's
  or the computer's network adapter, and takes no USB–Ethernet adapter; in a stable a USB charger
  powers it and the 5 GHz Wi-Fi carries its data, and a computer takes one Povodok on its USB as
  a network card.
- **Povodok as a Wi-Fi access point.** A client follows its access point's channel and its
  country's rules, as every laptop does, and the access point answers for its clients
  ([`REGULATIONS.md`](REGULATIONS.md)).
- **A web page on Povodok for the settings, without the application.** Povodok's lead is already a
  network card with a DHCP server, and a page on it could take the Wi-Fi's name and password and
  the set's number in the service mode. It would bring little: the application gives the same in
  the first minutes, a page served over plain HTTP gets no cryptography in a browser (MDN,
  *SubtleCrypto*: secure contexts only), so over Wi-Fi it would want TLS, and an HTTP server takes
  RAM and RRAM that Povodok has little of left. The application stays the only way in, every
  command under the set's lock ([`APP.md`](APP.md)); a Belka and Kryska take `STRELKA.SET` from
  their disk.
- **Wi-Fi at 2.4 GHz to the phone.** It would deafen the set's own radio.
- **ESB in MPSL's timeslots**, the SDK's experiment since v3.3.0, `CONFIG_ESB_MPSL_TIMESLOT`, for
  ESB's turns with Strelka's frame. Nordic gives it sense only beside a protocol that needs MPSL,
  Bluetooth LE or 802.15.4 — the frame then in a timeslot session of its own too — and without one
  it only adds scheduling's overhead and latency to ESB ([Nordic
  DevZone](https://devzone.nordicsemi.com/f/nordic-q-a/129531/nrf54lm20a-ncs-v3-4-0-esb-only-in-the-rest-of-each-20-ms-period-esb_init-esb_disable-or-timeslot));
  in the frame's time no such protocol runs. In v3.4.0's `nrf/subsys/esb/esb.c` a transmitter ends
  its timeslot after every packet and asks for a new one, each sized for an acknowledgement with a
  full payload, some 2.4 ms for a packet of 252 B whose exchange takes 1.2 ms: about half the
  download's packets. The set is given over to ESB for the download instead, `esb_init()` at its
  start and `esb_disable()` at its end ([`FIRMWARE.md`](FIRMWARE.md), *The inside link*).
- **The download in rounds of the radio's own packets, without ESB**: each Belka of a group
  sending a train of packets in turn, the next starting as it hears the last end, the Povodok
  acknowledging once a round with a map of what came. Some 16 % faster than ESB's
  acknowledgements and repeats, about 220 kB/s a channel against 190, but a protocol of the set's
  own and a second way to the radio beside ESB; taken up should the kit show ESB short.
- **Every unit on its own Bluetooth link to the phone**, the way the cheap sets work. A phone holds
  a handful of links at once, seven on many Android phones, fewer on some ([Nordic
  DevZone](https://devzone.nordicsemi.com/f/nordic-q-a/77268/android-ble-issues-on-parallel-5-connection-establishments/319483)),
  and stamps time only as packets arrive. Every link takes its turns on the phone's one radio, at an
  interval the phone grants: 15 ms at the shortest on an Apple device, where Bluetooth allows 7.5 ms
  (Apple's Accessory Design Guidelines, 49.6, as [Silicon
  Labs](https://docs.silabs.com/mobile-apps/3.3.1/mobile-apps-suitable-connection-parameters/) gives
  it); Android names no figure, an application only requesting a high priority
  ([`BluetoothGatt`](https://developer.android.com/reference/android/bluetooth/BluetoothGatt)). A
  record downloaded afterwards asks nothing of that time; a live view from every unit at once asks
  for all of it, and the more links, the less each gets, whatever the application. Povodok's fixed
  slots divide the air beforehand, and the phone takes the set from it as one stream.
- **Wi-Fi inside the set.** Its receiver alone draws 84 mA
  ([Espressif, ESP32-C3](https://documentation.espressif.com/esp32-c3_datasheet_en.html)) against
  3.3 mA for a Bluetooth LE receiver of the same class
  ([Nordic, nRF54LM20A](https://www.nordicsemi.com/Products/nRF54LM20A)), and a unit listens most
  of the time.
- **A charging station with a processor**, charging up to 32 Belkas in turns and passing their
  records to USB. The records go to the phone through Povodok and the firmware over the radio, so
  a cable from a USB port is enough.
- **An addressable LED, or an RGB one.** The addressable one wants a timed data line and draws
  current dark; an emerald green, InGaN at about 525 nm, wants about 3.3 V — typical for the green
  of Kingbright's APHB1608ZGSURKC
  ([DigiKey](https://digikey.cn/en/products/detail/kingbright/APHB1608ZGSURKC/2683994)) — which a
  cell near empty does not give. Red and the classic green, about 570 nm at about 2 V, are enough
  for the state.
- **Two motion sensors a unit, back to back through the board.** Averaged, two take the white
  noise down by √2 and leave the drift they share
  ([a CubeSat IMU cluster](https://digitalcommons.usu.edu/smallsat/2014/AdvTechI/5/)); the
  displacement from an IMU is limited more by the integration and the fastening than by the noise
  ([Bosch et al., 2018](https://pmc.ncbi.nlm.nih.gov/articles/PMC5877382)).
- **Always ten samples summed to one.** A machine's knock, a jump or a study may want every
  sample, so N is chosen per session, 1 keeping them all.
- **The ICMs' gyro ranges below ±125 °/s**, ±62.5, ±31.25 and ±15.625 °/s (DS-000347 and DS-000639,
  table 1). The ranges go in whole degrees, on purpose: 64/1's `gyro` and 64/3's and 64/22's ranges
  carry them as whole numbers ([`COMMANDS.md`](COMMANDS.md)), and so do the ring between the Belka's
  cores and the C3D's GYRO_RANGE. ±125 °/s is enough for what Strelka measures, a machine turning
  once a minute too: its step, 3.8 m°/s on an ICM and 4.375 on an LSM (DS13510 Rev 4, table 3), lies
  under the noise every sample carries. The gyro's noise is the same at every range (DS13510 Rev 4,
  table 3, note 5; DS14623 Rev 3, note 5): 2.8 m°/s/√Hz on the LSM6DSV16X and the ICM-42688-P, 5.3
  on the ICM-42686-P (the same tables). A finer range would pay only in a band under some 0.2 Hz on
  the LSM and 0.04 Hz on the ICM-42686-P, where the noise falls under the step's own rounding — a
  sample every 2.5 s or 11 s; but the ICM's own filter is no narrower than 5 Hz (DS-000639, table
  1), over which its noise is some 12 m°/s, three steps at ±125 °/s, and a mean of such samples
  resolves below a step all the same: a finer range would resolve the noise. A use that wants them
  adds them without touching the record, whose groups carry the step in nano-units, ±62.5 °/s's to
  2 × 10⁻⁷: the commands' values in eighths of a degree or as floats, the ring's byte, the C3D's
  parameters and the application's menus.
- **A magnetometer.** Indoors — a clinic, a stable, steel in the floor and the walls, cables —
  the earth's field is bent: in motion laboratories the heading went up to 29° wrong
  ([de Vries et al., 2009](https://doi.org/10.1016/j.gaitpost.2008.12.004)). It serves in an
  open field and misleads where the vet works. The record needs none: the vertical comes from
  gravity, a stride's turning from the gyro, and the angles between neighbouring segments can be
  found without one ([Laidig et al.](https://arxiv.org/pdf/2002.00639)). A builder who wants it
  adds it, and every step grows by a third, 18 B for 12.
- **The application in Kotlin Multiplatform, Qt, .NET MAUI or Python.** .NET MAUI builds for
  Android, iOS, macOS and Windows, not Linux ([Microsoft, Supported
  platforms](https://learn.microsoft.com/en-us/dotnet/maui/supported-platforms)); Kotlin
  Multiplatform shares the logic, the interface being Compose Multiplatform's or each platform's own
  ([JetBrains](https://www.jetbrains.com/compose-multiplatform/)); Qt is C++, with a licence of its
  own to weigh ([Qt, Licensing](https://www.qt.io/licensing)); Python runs on a computer, not on the
  vet's phone. Flutter builds all five from one code ([Flutter,
  Multi-platform](https://flutter.dev/multi-platform)), so the base is in Flutter.
- **The session's units chosen at its start**, 64/1 naming them and the others recording nothing,
  saying their state once a second. A set half asleep while two units measure is a second mode to
  keep right and gains nothing: the whole animal is measured, every unit in the session, and the
  units chosen afterwards in the curves ([`APP.md`](APP.md), *What it must do*, 5).
- **A Belka asleep keeping the set's time**, its crystal held and its radio awake in the state's
  period once a second, 53–90 µA, most of it the crystal. Kept as idle, inside a set awake; asleep,
  the time is let go, 20–28 µA, and the set is woken by a START on one channel, which a Belka
  keeping no time can follow ([`PRINCIPLE.md`](PRINCIPLE.md), *The set asleep and awake*).

## The parts

- **The nPM1304 on Kryska.** Pin for pin and in software the nPM1300's, charging from 4 mA for a
  small cell, it stood as Kryska's PMIC beside the nPM1300. Set aside: LCSC does not list it, so
  JLCPCB would not fit it, and one PMIC on every board keeps one part and one firmware; Kryska's
  cell, of some 64 mAh and more, takes the nPM1300's least charge, 32 mA, within half its capacity
  an hour.

- **The nRF52832.** No Bluetooth long range, +4 dBm at most
  ([Nordic](https://www.nordicsemi.com/Products/nRF52832)).
- **The nRF52840.** It receives at 4.6 mA against the nRF54LM20A's 3.3 mA, its USB is full-speed, 12
  Mbit/s, against high-speed, and its modules are larger, 10.5 × 15.5 mm
  ([Nordic](https://www.nordicsemi.com/Products/nRF52840);
  [SparkFun](https://www.sparkfun.com/products/21605)).
- **The nRF54L15, on Ezurio's BL54L15µ module.** The chip first chosen: no USB at all, 1.5 MB and
  256 KB. Set aside for the nRF54LM20A of the same family and SDK — high-speed USB, 2 MB and
  512 KB ([Nordic](https://www.nordicsemi.com/Products/nRF54LM20A)).
- **Kryska with the Belka's card**: its slot, 14.4 × 13.6 mm, takes about the module's room on a
  board meant to be as small as can be, where Kryska's 400 Hz of ordinary use fills 128 MB of
  flash on the board in hours ([`kryska/`](kryska/README.md)).
- **Raw NAND flash for Kryska's memory**, Winbond's W25N series and its kin, 1 Gbit and more in the
  same WSON-8: Zephyr has no NAND driver and the nRF Connect SDK is tested with NOR flash alone
  ([Nordic
  DevZone](https://devzone.nordicsemi.com/f/nordic-q-a/126940/does-nrf54l15-have-nand-flash-driver-support/560984)),
  so a driver of one's own and a layer for its bad blocks would be asked. An SD NAND carries its
  controller, its ECC and its bad blocks inside ([`kryska/`](kryska/README.md), *The memory*).
- **NOR flash for Kryska's memory**, Winbond's W25Q01JV, 1 Gbit in two dies, WSON-8 of 8 × 6 mm, the
  record raw on it. It programs a page of 256 B in 0.7 ms, 3.5 ms at the longest, and erases a block
  of 64 KB in 150 ms, 2 s at the longest (its sheet, Rev E of March 2024, 7.6): a file system,
  erasing as it writes, cannot keep up with the record, so the record would need a writer and a
  list of sessions of its own, its pages programmed most of the time at the highest rates, and the
  set and the download by SMP on the serial port, no disk for a computer. The SD NAND is the
  Belka's card to the firmware: one firmware, one record and one disk with the Belka.
- **The nRF54LM20B.** The nRF54LM20A with an AI accelerator, pin for pin the same; Strelka needs
  no accelerator, so it would idle. Taken where its module, the BM20BF, is the one to be had.
- **The other nRF54LM20A modules.** ARAD's MN54LM-S20A, the smallest at 10.2 × 7.5 mm, brings
  out 30 of the 66 GPIO, so the pins would move, and its maker is new to Nordic's list
  ([ARAD](https://www.aradconn.com/product-detail/S20A-nrf54LM20A-module/)); Raytac's
  AN54LM-20A was "coming soon" when the modules were chosen
  ([Raytac](https://www.raytac.com/product/ins.php?index_id=180)); Ezurio's BL54LM20A has an
  MHF4 connector only ([Nordic's list](https://www.nordicsemi.com/Products/nRF54LM20A/Modules)).
  Fanstel's BM20 series brings out every GPIO but its crystal's two, is approved in the US, the
  EU, Japan, Korea, Taiwan and Australia, and has a combo with the nRF7002 on the same land; it
  chose itself. **Raytac's Wi-Fi** is a pair, not a combo: its AN7002Q, the nRF7002, beside an
  nRF5340 module, two modules on the board.
- **Fanstel's BM20C, the chip antenna**, on the same land. A unit turns on the animal, and
  Fanstel's ranges, each the mean of twelve turns, put the BM20F's PCB antenna some 8 dB ahead of
  the chip at the same peak: 358 m at 2 Mbit/s against 189 m at 1 Mbit/s. The BM20M's small PCB
  antenna, 110 m, falls behind both. An antenna of the board's own, on the BM20P's pads or the
  BM20E's connector, would need its own tuning and lose the module's approvals.
- **Periodic advertising with responses**, Bluetooth 5.4's way for one device to talk with many
  without a connection ([Silicon
  Labs](https://docs.silabs.com/bluetooth/9.1.0/bluetooth-low-power-optimization/use-case-9-i-want-to-exchange-data-with-many-low-power-peripheral-devices)).
  Its timing belongs to the Bluetooth stack, and every unit would carry one for nothing.
- **The supply set by resistors alone**, as it once stood: TI's BQ25170 charging the cell behind
  TI's TPS62933, a buck of 3.93 V from the cable, TI's LM66200, two ideal diodes, as the board's
  switch with three BSS138 and a BAT54, ADI's MAX17055 counting the charge on a 20 mΩ resistor,
  onsemi's NCP361 before the processor's VBUS. It charged right with the processor dead, nothing
  written to it; but it took some thirty parts round the charge and the switch, and 9 µA with the
  unit off. Nordic's nPM1300 does it in one chip: the power path, ship mode at 370 nA, the module's
  VBUS guarded, magnet A read through it, the light lit by the charger with the processor asleep,
  the cell measured for Nordic's fuel gauge; its charger waits for the firmware, so a firmware that
  never runs leaves the cell uncharged, never overcharged (its product specification v1.1, 6.2;
  [`BOARD.md`](BOARD.md), *U2*), and the Belka's board is some thirty parts the lighter. The supply
  as it was drawn: [`board/0.75/supply.svg`](board/0.75/supply.svg).
- **One board for every unit, fitted as each needs**, the earlier form: the Belka carried
  Povodok's antenna end, sized for the WM02C20C's 24 mm, and a supply for its 290 mA of Wi-Fi;
  Povodok carried the card's slot and the sensor's land, empty. Each unit on its own board is
  smaller, and Kryska smaller still; the core stays the same on the three ([`BOARD.md`](BOARD.md)).
  The one board as it was drawn: its signals, [`board/0.75/signals.svg`](board/0.75/signals.svg),
  and its parts and nets, [`board/0.75/nets.svg`](board/0.75/nets.svg).
- **The nPM1300's bucks for the modules' rails.** They give 200 mA (6.3.6), short of Povodok's
  nRF7002, 260 mA sending; on the Belka a buck of 3.0 V from a LiFePO4 cell of 3.1–3.5 V runs in its
  dropout most of the discharge, an LDO in effect, its 100 mV at 1 mA (6.3.6) the more at the card's
  100 mA; and they switch beside the radios. **A rail at 1.8 V from one of them**: Povodok's nRF7002
  asks 2.9 V. Every board is fed by LDOs from VSYS.
- **The memory on the nPM1300's load switch, in U6's place.** From VSYS the switch would pass the
  cable's 5 V to a memory of 3.6 V at the most. Behind U5 it would lose 20 mV at 100 mA and save
  U6 and C16, but a card's 100 mA is the switch's whole limit (200 mΩ, 100 mA; PS v1.1, 6.4,
  table 23), and the card's bursts would land on the sensor's and the radio's rail. As the PMIC's
  LDO, 50 mA (table 24), it would feed Kryska's SD NAND and no card. The memory keeps a regulator
  of its own on every board, its enable the switch: off, it leaves the memory without a supply
  whatever the other rails do.
- **Kryska on the nPM1300's BUCK2 behind an LC filter**, 3.0 V from power-on by 150 kΩ on VSET2,
  two of Sunlord's WPN201610H2R2MT, 2.2 µH in 2.0 × 1.6 mm, the buck's and the filter's, and two
  ceramics of 10 µF in 1206. At a Kryska's load the buck runs hysteretic and leaves 50 mV of
  ripple, 5 mV in PWM at 4.0 mA more (6.3.6; the product overview, table 2), where the module asks
  a supply free of ripple, and on the cell "output capacitance can help slightly, but it won't get
  rid of" it (Nordic's DevZone
  [128960](https://devzone.nordicsemi.com/f/nordic-q-a/128960/npm1300-large-vsys-ldo-ripple-in-vbat-mode-with-buck-auto-pfm-but-disappears-in-forced-pwm/570690));
  its dropout, 100 mV at 1 mA and some 300 mV at 200 mA (6.3.6, figure 35), is no less than an
  LDO's 140 mV at 300 mA (SBVS338H); and the two inductors with their capacitors take more of the
  board than the LDO's 1 × 1 mm with its three. Kryska has the Belka's supply, one drawing and one
  firmware for both.
- **A buck for Povodok's 3.3 V, TI's TPS62840**, 750 mA (SLVSEC6D): a buck alone cannot raise
  the LiFePO4 cell's 3.1–3.3 V to 3.3 V; in its 100 % mode its high-side switch passes the input,
  430–600 mΩ at 3.6 V (7.5), as an LDO in dropout, after the nPM1300's 160 mΩ between the cell
  and VSYS.
- **Other PMICs**, a charger and the rails in one chip: TI's **BQ25190**, whose buck-boost starts
  by itself at 4.8 V (SLUSF40A, its registers' reset values), which would burn the modules;
  ADI's **MAX77654**, 3.3 V for some 30 mA only; ADI's **MAX20345** and Qorvo's **ACT81460**,
  charging Li-ion alone; ADI's **ADP5360**, a buck-boost of some 190 mA and a gauge by voltage
  alone; NXP's **PCA9422**, starting at 5.0 V or 1.0–1.1 V; X-Powers' **AXP2101**, Li-ion alone;
  Nordic's **nPM6001**, a WLCSP; ADI's **MAX77658**, whose single-inductor buck-boost gives
  3.3 V from a cell at 3.2 V at some 30 mA (19-101207, table 12), the maker asking 0.7 V between
  input and output for buck or boost alone, which charges from 3.6 V, asks a custom model for
  LiFePO4 and an inductor beside the radios. Made for Li-ion, or starting too high, or feeding
  too little: the nPM1300 charges LiFePO4 from 3.50 V and leaves the rails to the board.
- **TI's BQ25170 alone on the cable's 5 V, the board on its output**, an earlier form. From 5 V it
  loses what an LDO would, (5.0 − 3.2) V × 0.3 A = 0.54 W at 300 mA; it ends the charge on its
  output's current, the load's with the cell's, so that a load over 30 mA never lets it end, and
  after its 10-hour timer it stays off until the cable or its TS pin is toggled (SLUSDJ8A,
  7.3.2.2–7.3.2.3). Behind a buck at 3.93 V and with the board on the ideal diodes it loses some
  0.19 W and sees the cell alone.
- **The BQ25170's kin**: TI's **BQ25170J** (SLUSEF8), the same with JEITA, but charging on at 50 %
  between 45 and 55 °C, over the cell's 45 °C; a resistor at the NTC that moved its hot stop to
  45 °C would leave the cold stop unreached — the NTC's 5.55 between 0 and 45 °C would have to
  grow to 7.71, and resistors only shrink it. **BQ25175** (SLUSDY7A), Li-ion at 4.35 V alone;
  **BQ25171-Q1** (SLUSDK0A), 3 × 3 mm, nothing gained.
- **TI's BQ25306**, a standalone buck, 3 × 3 mm, set by resistors alone. No power
  path: its output charges the cell and feeds the load (SLUSDC7A, 10.1), so that on the cable the
  board runs on the cell between charges, and in the cold, the charge stopped, draws it down; no
  band of a lower current between 0 and 10 °C. Some 0.06 W lost against the chain's 0.25.
- **Chargers set by I²C, with a power path**: TI's **BQ25628E** (SLUSFA4C), one chip of 2.5 × 3 mm,
  some 0.1 W, JEITA and a ship mode of 0.15 µA — but waking set for Li-ion, 4.20 V and 320 mA, so
  the firmware writes it at every start and a resistor holds its CE till then: set aside for a
  supply set by resistors alone, which no firmware can set wrong. TI's **BQ25640** (SLVSIK1),
  waking at 4.2 V and 2 A, made for amperes; **BQ25619E** (SLUSEC9B) and its twin in WCSP, the
  **BQ25618E**, whose 4.2 V comes back with their watchdog, 9.5 µA from the cell, 15 µA at most;
  **BQ25622E** (SLUSFA3C), the BQ25628E's twin of 3 A, waking at 1 040 mA. ADI's **MAX77884** and
  **MAX77885** (19-102050), 3.5 and 5.5 A, set over I²C.
- **Standalone switching chargers with a power path**, each keeping its selector awake on the
  cell: ADI's **LTC4040** (4040fb), LiFePO4 at 3.45–3.6 V by pins, but a backup that boosts the
  cell to SYS, 40 µA from it, 70 µA at most; ADI's **MAX77757** (19-100986), 3.6 or 3.7 V,
  30 µA from the cell, 50 µA at most, its input bearing 16 V, under the TVS's 19.9 V; ADI's
  **MAX8903** (A–Y), Li-ion at 4.1–4.35 V alone.
- **Bucks for the chain**: TI's **TPS629210** (SLVSGE0B), 3.8 V by one resistor and no bootstrap,
  but bearing 18 V, under the TVS's 19.9 V; ADI's **MAX17242** and **MAX17243** (19-7767), 42 V,
  but 5 × 5 mm, compensated outside, 3.3 or 5 V fixed. **A power mux**, TI's **TPS2116**
  (SLVSFG1A), 1.32 µA: two ideal diodes do it.
- **TI's LM66100, two in TI's ORing for continuous power**, an earlier chain: 91 mΩ each at
  3.6 V (SLVSEZ8A, 6.5), and no way to turn both off, so that the board had no true off. The
  LM66200 is the two in one, 40 mΩ, with one ON for both.
- **TI's load switches TPS22910A and TPS22912C** (SLVSB49F), 61 mΩ at 3.3 V, an enable and a
  current back blocked, 2 µA on at 3.6 V: one channel each, so two parts for VBUCK and the cell.
- **The cable switching the Belka on**, a transistor from VBUCK onto ON: it would run through
  every charge and could not be switched off with the cable in. The charge runs without it, the
  charger fed from VBUCK, and the gauge counts it hibernating. Povodok has it, Q3: under a
  ceiling, out of a magnet's reach, the cable is its switch.
- **A pulse from the cable** for Povodok, a capacitor from VBUCK into Q3's gate and a resistor to
  ground: a true off with the cable in, at two parts more, where on the cable an asleep Povodok
  draws on the cable alone.
- **The gauge shut down while the board is off**, 0.5 µA against 7 (the MAX17055 data sheet,
  IDD0, IDD1): it would not count a charge made with the board off, and a LiFePO4 cell's flat
  curve would not tell it afterwards.
- **Magnet A read through a diode**, Nexperia's low-leakage BAV170: its drop, 0.9 V at most at
  1 mA (its sheet, table 7), with the Hall switch's 0.3 V, could put the processor's pin between
  its VIL and VIH. A BSS138 passes it with none to speak of. **A third Hall switch** under mark A
  for the reading: a part and 1.6 µA more.
- **A P-MOSFET from magnet A's switch onto ON**, AOS's AO3401A, its gate on the switch's output:
  it pulls ON down only to its threshold, 0.5–1.3 V, into the LM66200's 0.8–1.2 V, and leaks up
  to 1 µA at 25 °C, 5 µA at 55 °C. The BAT54 takes ON to 0.54 V at the most.
- **The Schottky diodes of the basic parts**, SS14, SS34, 1N5819WS: parts of 1–3 A, leaking up
  to 0.3–0.5 mA at 40 V (JLCPCB's listings). The BAT54 leaks 2 µA at most at 25 V.
- **Linear chargers with a power path**, each losing what an LDO would, some 0.5 W at 300 mA from
  5 V: TI's **BQ25185** (SLUSF65B), set by resistors, 3.6 V at the least, SYS at 4.5 V, 4 µA from
  the cell; TI's **BQ25180** (SLUSE99C) and **BQ25188** (SLUSFJ3), 1.6 × 1.1 mm, 3.5 V by I²C,
  but waking at 4.20 V with the charge on, their watchdog bringing 4.2 V back after 160 s without
  I²C, no CE pin, and from the cell alone starting only above 3.08–3.46 V (VBATPOR), around a
  LiFePO4 cell's 3.2 V. ADI's **LTC4098-3.6** (409836f), a switching one made for LiFePO4: 3.6 V
  fixed, 25 µA from the cell, 35 µA at most.
- **Standalone bucks at 3.6 V**: TI's **BQ25300** (SLUSCZ2) and **BQ25308** (SLUSFD7), no
  3.50 V, and the BQ25308 refuses a cell under 2 V. ADI's **LTC4121** (4121fc): an inductor of
  some 15 µH, a shunt outside, switches of 0.8 and 0.5 Ω, 7–15 µA from the cell through its
  switch node. TI's **BQ24620**: a controller, its FETs outside.
- **Linear chargers made for LiFePO4**: Consonance's **CN3058E**, 3.6 V that its resistor can
  only raise, an input of 6.5 V at most, an SOP-8; Microchip's **MCP73123**, 3.60 V fixed, a DFN
  of 3 × 3 mm (DS22191E). Each as hot as any linear charger.
- **Chips that charge, count the charge and guard the cell**: ADI's **MAX17335**, 2.42–4.8 V, but
  LiFePO4 only after ADI's characterisation of the cell, the system on the charge source's 5 V,
  two FETs outside and a WLP at 0.5 mm (19-101884); ADI's **LTC4015**, 5 × 7 mm with all its power
  outside, 112–325 µA standing and 78 µA more for its counter, made for amperes (4015fb); ADI's
  **MAX20360**, charging Li-ion at 4.05–4.6 V; TI's **BQ25157**, 3.6–4.6 V, its ADC reading the
  charge current alone; ADI's **MAX17330** (19-100962), set once in its nonvolatile memory, but
  3.56 V at the least and 21 µA from the cell in hibernation, 42 µA at most, its FETs on.
- **Gauges that keep their settings in nonvolatile memory**, set once at production: ADI's
  **MAX17201** and **MAX17211** (19-8424), 9 µA in hibernation, the memory written 7 times at
  most, LiFePO4 only with a model of the cell made by ADI; TI's **BQ27220** (SLUSCB7A, SLUUBD4A),
  9 µA asleep, written once at 7.4 V on GPOUT, LiFePO4 only with CEDV parameters made from the
  cell's own discharges. The MAX17055 has LiFePO4's model, ModelID 6, at 7 µA.
- **A buck or a buck-boost for +3V0**, TI's **TPS63900** or a small buck in its 100 % mode. From
  3.1–3.5 V an LDO keeps 86–97 %, a buck-boost some 90 % (SLVSET3D, figures 8-7 and 8-9), and a
  buck in its 100 % mode is an LDO in dropout; either switches beside the radios on the animal,
  and the TPS63900 takes some 21 mm² with its parts (its features).
- **TI's TLV75530**, an earlier LDO: 25 µA of its own, 33 µA at most (SBVS320D), on the rail
  that never sleeps, against the TPS7A2030's 6.5 µA in the same work.
- **A voltage supervisor on U5's EN**, TI's **TPS3840PL30**, cutting +3V0 under 3.0 V: the
  firmware switches the board off at 3.1 V and the cell's own board cuts it at 2.3 V.
- **Promax's four-pin F708-04PB**, the earlier contact: VBUS and GND on its outer pins, so that
  a plug forced on turned round puts −5 V on VBUS, past the charger's −2 V and the NCP361's
  −0.3 V, and asks a reverse guard — AOS's AO3401A with two resistors, some 13 mm² and 43 mV at
  500 mA. Five pins wired symmetric leave a plug turned round harmless.
- **A rail of 3.3 V**, as Fanstel advises for its combos and feeds them on its boards: on a
  LiFePO4 cell an LDO at 3.3 V spends most of the discharge in dropout, where it no longer
  regulates. **Torex's XC6220**, 1 A and 0.2 Ω, drops its 3.0 V output by some 0.27 V for a step
  of 0.1 to 300 mA in its power-save mode (ETR0341-013, figure 9). TI's TLV757P, Diodes' AP2112,
  Richtek's RT9013 and RT9080, onsemi's NCP161 and TI's LP5912 and TLV1117LV are no lower in
  dropout than the TLV755P; TI's TLV758P is not in JLCPCB's assembly libraries.
- **Magnet A's switch straight on SHPHLD**: its output bears its own supply, the cell, and 0.3 V
  over it (SLVSDC7H, 6.1), and SHPHLD is pulled up inside the PMIC to the higher of the cell and
  the cable (the nPM1300's specification, 7.5), to 5 V with the cable in. An N-channel MOSFET
  with its gate on the cell stands between them.
- **A two-way TVS at the inlet, the SMF12CA**: it breaks down at 13.3 V either way, so a negative
  surge pulls VBUS that far below ground before it conducts, where U2's VBUS bears 0.3 V below
  it; the contact wired symmetric never turns VBUS round, and nothing asks the second way.
- **TI's TPS7A2033 for Povodok's +3V3**, the Belka's LDO at 3.3 V in the same X2SON of 1 × 1 mm:
  300 mA against the load's 283 mA with every part at its most, and 166.1 °C/W (SBVS338H, 5.4),
  some 80 °C over the air at that load held on the cable's 5.0 V and 103 °C at 5.5 V. **TI's
  LP5912** bears 10 µF at its output at the most (SNVSA77D, the recommended operating
  conditions), under the module's 100 µF; **TI's TLV757P** an input of 5.5 V at the most, VSYS's
  own highest with nothing to spare, as the TPS63900's that took their place, with an LDO's heat
  on the cable besides. The AP7361C's SOT-223 and SOT89-5 are larger and no cooler than its
  U-DFN3030-8.
- **Diodes' AP7361C-33FGE-7 for Povodok's +3V3**, an LDO of 1 A in U-DFN3030-8 with its pad, the
  earlier U5: 60 µA of its own, 80 µA at most, on a rail that never sleeps; 0.48–0.62 W on the
  cable at the load held, some 34–44 °C over the air at 70 °C/W (DS37274 Rev. 5-2); and Povodok
  kept to a Li-ion or Li-poly cell, the Belka's LiFePO4 at 3.1–3.5 V spending its discharge in the
  LDO's dropout. TI's TPS63900, a buck-boost, holds 3.3 V from either side of it at 0.075 µA of
  its own and some 0.13 W on the cable (SLVSET3D), at the cost of a coil, kept off the module by a
  ferrite bead and 47 µF as Fanstel asks.
- **TI's TPS63060 for Povodok's +3V3**, a buck-boost of 12 V, 17 V at the most (SLVSA92C, 7.1
  and 7.3), against VSYS's 5.5 V and more from a charger outside the standard: it starts with no
  timer, its coil's current ramped from 400 mA and then held at its limit, some 3.1–3.3 A from a
  cell of 2.5–3 V (8.3.2, figure 8-5), until its output stands; its input then asks some 3 A of
  the cell, over the 1 A the PMIC lets it give, 1.46 A typical at the limit, and VSYS falls below
  VSYSPOF and resets the PMIC (the nPM1300's specification, 6.2.11 and 6.2.12). TI's TPS63070,
  16 V, holds its input to 1 A typical as it starts, but starts only from 3.0 V (SLVSC58B, 7.5
  and 8.4.4), above a LiFePO4 cell nearly spent. The TPS63900 starts in some 3.9 ms (SLVSET3D,
  table 7-1), its output charged slowly.
- **A charger and a gauge apart for Povodok**, TI's BQ25895 and ADI's MAX17055: the BQ25895
  charges to 3.840–4.608 V (SLUSC88), no LiFePO4, switching at 1.32–1.68 MHz with a coil of its
  own; Povodok would leave the core every board shares, the nPM1300's charge, power path and
  gauge in one chip.
- **A ceiling of 1.5 A on Povodok's USB input**, the PMIC's highest: the contact carries 1 A a
  pin, and the ground returns through one.
- **ADI's MAX17262H**, the gauge with its sense resistor inside, in the cell's plus: its balls at
  0.4 mm would ask JLCPCB's Standard assembly. The MAX17055 counts on an outside 20 mΩ in the
  cell's minus and comes in a TDFN.
- **A polymer tantalum of 100 µF on SYS**, KEMET's T520A107M006ATE070: a leakage of up to 63 µA
  at 6.3 V (KEMET's T52X sheet), not given at 3–3.5 V, on a rail that is never off. A ceramic of
  100 µF in 1206 keeps half its value and leaks nothing.
- **Parts sold under the ICM-42688-P's name by Tokmas and HXY** at LCSC. They name their own
  makers, not TDK, and HXY's sheet (Huaxuanyang, for C46550687) shows another chip under the
  name: WHO_AM_I 0x6A at 0x01 and the I²C address 0x18 or 0x19, where TDK's is 0x47 at 0x75 and
  0x68 or 0x69 (DS-000347, 14.58 and 9.3); pin 9 INT2 alone, no CLKIN; the gyro's noise
  6 mdps/√Hz against 2.8; the accelerometer to 1.6 kHz and the gyro to 3.2 kHz against 32 kHz;
  1.00 mm tall; marked 7I22.
- **The ICM-45686 on the sensor's land**, cheaper and newer. Another register map, no 1 kHz rate,
  6.4 kHz at most, and its sheet does not say how its rates follow CLKIN, on which the clock
  stands; the ICM-42686-P gives the ±32 g with the same registers.
- **TDK's ICM-42688-P as the classic build's sensor**, ±16 g, on the ICM-42686-P's land with its
  registers. The classic build's ±16 g went to ST's LSM6DSV16X, on the same land: its gyro as quiet,
  2.8 mdps/√Hz, its accelerometer quieter, 60 µg/√Hz against 65–70, at 0.65 mA against 0.88 mA
  (DS13510 Rev 4, tables 3 and 4; DS-000347, tables 1 and 2), and its ODR-triggered mode aligning
  the samples to a reference on pin 9 (6.6). The ICM-42688-P stays an option on the ICM's fitting.
- **The ICM-42686-P as the hoof's sensor**, ±32 g. Research's units on a hoof carry ±200 or
  ±400 g beside ±16 g ([`PRINCIPLE.md`](PRINCIPLE.md), *The sensor's noise against the motion*);
  at 32 g the impact clips. The hoof's build went to ST's LSM6DSV320X, the LSM6DSV16X's land and
  registers with a channel to ±320 g beside; the ICM-42686-P keeps the
  industrial build's raw rates.
- **A second accelerometer beside the sensor for the impact** — ADI's ADXL372, ±200 g, or ST's
  H3LIS331DL, ±400 g: a land and a chip select more on the bus, and a clock of its own besides; the
  LSM6DSV320X carries both ranges and the gyro in one package, on the land there is.
- **A light Kryska beside the universal one**, with the LSM6DSV16X and a lighter box: a second
  build to describe, fit and test for a cheaper sensor, where one Kryska with the LSM6DSV320X and a
  sturdy box serves every examination ([`kryska/`](kryska/README.md)).
- **The common time on pin 9.** Steered, a sensor's samples stand on the grid as they come; but
  every sensor runs on its own clock at its fastest and the main core filters its samples onto the
  grid — one way for the three sensors, the vendors' clock modes and filters passed by, a low-pass
  of its own design, the same in every unit, where a steered step was the mean of its N samples, a
  box with sidelobes at −13 dB; a sensor's clock off or a sample lost changes the filter's weights,
  not its answer. Pin 9 stays wired on every board and the steered way in the code
  ([`FIRMWARE.md`](FIRMWARE.md), *The sensor and its clock*).
- **The LSM6DSV320X on the common time.** Its ODR-triggered mode takes the low-g channel and the
  gyro alone (DS14623 Rev 3, 6.1.5, table 21), so a hoof's session at ±16 g could be steered as
  the LSM6DSV16X is; set aside so that the hoof's build has one way, its own clock and its samples
  drawn onto the grid (`FIRMWARE.md`, *The sensor and its clock*).
- **8 kHz on the LSM6DSV16X**, in its high-accuracy ODR mode, whose set HAODR_SEL 01 gives 1, 2, 4
  and 8 kHz exactly (AN5763 Rev 4, 3.1, table 11). That mode runs on the sensor's own clock, not
  the set's: the ODR-triggered mode, which takes pin 9's reference, stops at ODRsel 3 200 Hz +
  33 %, some 4.26 kHz (DT0155 Rev 2), so the samples would be laid on the grid by computation, as
  the hoof's LSM6DSV320X's are. The classic build keeps the common time and records up to 4 kHz;
  above it, the ICM's industrial build, up to 32 kHz.
- **The proprietary mode at 4 Mbit/s.** Bluetooth's 2M is what the module's approvals cover; the
  4 Mbit/s mode is not, and 2 Mbit/s carries 40 units at 100 Hz live.
- **A Li-poly cell**, EEMB's LP403040, 460 mAh at 4.3 × 30.5 × 41 mm, 500 cycles, kept between
  20 and 80 % to last. Set aside for a LiFePO4 pouch of the same footprint, LTOPOW's LFP103042
  at 720 mAh and 2 000 cycles, 10 mm thick, used whole; the charger would take a Li-poly cell
  by other settings in the firmware. EEMB's LP753042, 1 000 mAh at 7.8 × 30.5 × 43 mm, would
  give 3.7 Wh against the LFP103042's 2.3 and a gauge by voltage alone; set aside for safety on
  an animal and some 500 cycles.
- **A Li-poly cell for Kryska**, EEMB's LP302024 of 85 mAh the candidate, charged to 4.0 V at
  32 mA. Set aside for LiFePO4, the Belka's chemistry, charge and end voltages: one supply and
  one charge on every unit the animal wears, and no Li-poly on a unit that takes the hoof's
  impacts, up to 320 g at its sensor.
- **Motion sensors with no CLKIN** — the ICM-42670-P, the BMI270. The fractional clock needs
  CLKIN; with the fallback in [`PRINCIPLE.md`](PRINCIPLE.md), the samples put on the grid by
  computation, they could serve.
- **A waterproof USB-C socket in the box**, and a second build beside it with a two-pin magnetic
  contact. One build, one contact: the five-pin magnetic contact charges and carries USB, and
  the box keeps one opening. A two-pin contact carried no data and, symmetrical, went on
  backwards.
- **A push button.** The box is sealed; the magnets' Hall switches work the unit through it.
- **A memory on the board: the NOR flash, Winbond's W25Q256JW, and the SLC NAND, the
  W25N02KW.** The NOR holds 32 MB, some 7 h at 100 Hz, and erases a block in 0.2–2 s; the NAND
  256 MB, some 11 min of the sensor's raw 32 kHz, both at 1.8 V, while the card and the Wi-Fi ask
  3 V. A microSD card in a slot holds a whole examination of raw data, a 16 GB card some 8 h at
  32 kHz, keeps its own bad blocks and wear, and is the user's to choose
  ([`PARTS.md`](PARTS.md), *The memory*).
- **Other slots for the card.** Würth's 693072010801, a hinged lid, its drawing not to be opened;
  Hirose's DM3D-SF, push-pull, the card held by friction alone; Molex's 503398-1892, push-push,
  springing the card out. Megastar's ZX-TF-281.6J locks its lid.
- **The card's 4-bit SD mode.** The nRF54LM20A has no SD host, its only 4-bit interface the
  QSPI emulated on its RISC-V core; SPI on SPIM20 carries some 1 MB/s against the record's
  some 0.55 MB/s, and the card's own pauses while it writes are the same on either bus.
- **The sensor on the card's bus**, three pads fewer under the module. A card switched off would
  sit on a live bus, which the SD standard forbids (6.4.1.5), unless the sensor lost its wake by
  motion or the bus were used only with the card on; some cards hold DO after CS rises; the
  sensor would wait on the card's pauses. Two buses, SPIM21 and SPIM20.
- **The card on SPIM00, the 32 Mbit/s SPI on its own pins on P2.** Its core runs at 128 MHz and its
  divisor reaches 126 at most, so it clocks no slower than 1.016 MHz (the nRF54LM20A datasheet v1.0,
  the SPIM configuration table), while a card asks 100–400 kHz at its identification (the SD
  Physical Layer Simplified Specification 9.10, 6.4.1), and Nordic sends SD cards to SPIM20–30. A
  start at 1 MHz, which many cards bear and the standard does not promise, and a start clocked by
  software on the same pins were set aside: the card sits on SPIM20 at 8 Mbit/s, some 1 MB/s against
  the record's 0.55 MB/s at most.
- **Smaller packages**: the NCP361 in a 2 × 2 mm UDFN, the MAX17055 in its 1.4 × 1.5 mm WLP, for
  pads that ask vias in or round them on a dearer board; the WLP's balls at 0.4 mm, under
  Economic assembly's 0.5 mm.
- **ARM's 10-pin Cortex header for SWD**, Samtec's FTSH-105: too large for the box. Tag-Connect's
  pads take the same cable's signals with no part on the board.
- **A reset supervisor**, TI's TPS3422 or TPS3420D, cycling the supply on a long hold of magnet A:
  their fixed times, 7.5 s and 12.5 s, collide with the hold of 6 s that switches the unit off;
  a hung firmware is reset by the chip's watchdog.
- **The cell's protection on the board**, Hycon's HY2112-AB with a dual MOSFET. At the cell it
  guards the lead as well, so the cell is bought with its protection board.
- **A resistor to filter the sensor's supply.** One that filtered, 10 Ω, would drop some 7 mV at
  0.7 mA and leave the radios' frequencies to the capacitors; a ferrite bead drops some 35 µV
  and takes them.
- **A diode across VBUS against a cable put on backwards**, the M7 first. It shorts the reversed
  supply at its own forward drop, some 0.8–1 V at 0.1–1 A, past the −0.3 V the NCP361's input
  bears (NCP361/D, maximum ratings), so the chips' own diodes would share the current; a
  Schottky, 0.3–0.5 V, still passes −0.3 V at amperes. Five pins wired symmetric leave no
  reversed supply to guard ([`BOARD.md`](BOARD.md), J1).
- **ROHM's BD6047AGUL**, a charge protection IC made for a USB port: ±30 V on its input, a
  reversed plug blocked, cut off above 5.85 V, 125 mΩ, in a 1.95 mm ball package (its datasheet,
  rev. 001, 2013). It would guard a reversed plug and the processor's VBUS in one part, but neither
  JLCPCB nor LCSC lists it for assembly, so it would be bought elsewhere and sent to the assembler.
