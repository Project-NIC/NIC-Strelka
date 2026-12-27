<div align="center">

<img src="NIC-Strelka.jpg" width="420"/>

★ N.I.C. ★

# NIC-Strelka

[English](README.md) · **Čeština** · [Русский](README.ru.md)

**Pohyb zvířete pro veterinární vyšetření** — malé jednotky připevněné na nohách, trupu a hlavě psa,
koně nebo krávy zaznamenávají, jak se zvíře hýbe, všechny na jednom společném čase, takže jde každou
nohu, trup a hlavu položit vedle sebe, krok po kroku. Živě v telefonu veterináře, kam dosáhne rádio,
a celý záznam potom.

[![License: MIT](https://img.shields.io/badge/License-MIT-red.svg)](https://opensource.org/licenses/MIT)
[![License: CERN-OHL-P v2](https://img.shields.io/badge/License-CERN--OHL--P%20v2-red.svg)](https://ohwr.org/cern_ohl_p_v2.txt)
![Version: 0.9 — concept](https://img.shields.io/badge/version-0.9%20concept-blue.svg)

</div>

> ⚠️ **Koncept 0.9:** návrh na papíře, desky popsané pro kreslení, každá jednotka zvlášť — Belka,
> [Kryska](kryska/README.md), malá Belka, a Povodok — firmware sestavený proti SDK pro každou,
> střídání ESB podle Nordicu, základ aplikace ve Flutteru se šesti menu, kalibraci počítá Belka
> sama, záznam ve formátu MUF z NIC-SDK a deník startů v každé jednotce; na hardwaru zatím nic
> neběželo; čeká na desky, na kterých poběží. Nakreslené desky přijdou po verzi 0.9.

> ⚠️ **Rádiová pravidla — přečtěte si je před zapnutím.** Strelka vysílá na 2,4 GHz a Povodok na
> Wi-Fi 5 GHz jako klient: přístupový bod, ke kterému se připojí, nastavte na svou zemi a na 5 GHz.
> Pravidla České republiky a EU, citovaná, jsou v [`REGULATIONS.md`](REGULATIONS.md); jinde platí ta
> národního úřadu.

## Co to je

Sada stejných jednotek, jedna až dvaatřicet, připevněných na zvíře suchým zipem, na popruhu nebo na
botě na kopyto. Každá nese pohybový senzor, rádio s procesorem, kartu na celé vyšetření a článek
nejméně na patnáct minut. Jeden až čtyři Povodoky kolem zvířete dávají sadě čas a předávají, co
měří, telefonu nebo počítači.

**Všechno na zvířeti:** žádná kamera, žádný chodník. **Jedna sada pro každé zvíře**, přizpůsobená
počtem jednotek. **Jen pohyb:** Strelka nesleduje, kam zvíře jde.

**Náhrada za levné sady senzorů, které se dnes prodávají** — za jejich cenu nebo níž, pokud to
půjde, v každém případě lepší.

## Víte to?

Nic z toho ještě není postavené, takže odpověď může návrh změnit. Stačí jedna věta, i „nemá to
cenu“. GitHub chce účet, e-mail ne.

- **Vyšetřujete kulhající koně nebo psy?** Co chcete vidět na telefonu, když stojíte u zvířete?
  → [odpovědět na GitHubu](https://github.com/Project-NIC/NIC-Strelka/issues/new?title=NIC-Strelka%3A%20Vy%C5%A1et%C5%99ujete%20kulhaj%C3%ADc%C3%AD%20kon%C4%9B%20nebo%20psy%3F&body=Vy%C5%A1et%C5%99ujete%20kulhaj%C3%ADc%C3%AD%20kon%C4%9B%20nebo%20psy%3F%20Co%20chcete%20vid%C4%9Bt%20na%20telefonu%2C%20kdy%C5%BE%20stoj%C3%ADte%20u%20zv%C3%AD%C5%99ete%3F%0A%0AOdpov%C4%9B%C4%8F%3A%20) · [e-mailem](mailto:n.i.c.laboratories@gmail.com?subject=NIC-Strelka%3A%20Vy%C5%A1et%C5%99ujete%20kulhaj%C3%ADc%C3%AD%20kon%C4%9B%20nebo%20psy%3F&body=Vy%C5%A1et%C5%99ujete%20kulhaj%C3%ADc%C3%AD%20kon%C4%9B%20nebo%20psy%3F%20Co%20chcete%20vid%C4%9Bt%20na%20telefonu%2C%20kdy%C5%BE%20stoj%C3%ADte%20u%20zv%C3%AD%C5%99ete%3F%0A%0AOdpov%C4%9B%C4%8F%3A%20)
- **Dáváte zvířatům bandáže, botičky nebo senzory?** Co na noze vydrží, aby to zvíře neokousalo
  ani neshodilo?
  → [odpovědět na GitHubu](https://github.com/Project-NIC/NIC-Strelka/issues/new?title=NIC-Strelka%3A%20D%C3%A1v%C3%A1te%20zv%C3%AD%C5%99at%C5%AFm%20band%C3%A1%C5%BEe%2C%20boti%C4%8Dky%20nebo%20senzory%3F&body=D%C3%A1v%C3%A1te%20zv%C3%AD%C5%99at%C5%AFm%20band%C3%A1%C5%BEe%2C%20boti%C4%8Dky%20nebo%20senzory%3F%20Co%20na%20noze%20vydr%C5%BE%C3%AD%2C%20aby%20to%20zv%C3%AD%C5%99e%20neokousalo%20ani%20neshodilo%3F%0A%0AOdpov%C4%9B%C4%8F%3A%20) · [e-mailem](mailto:n.i.c.laboratories@gmail.com?subject=NIC-Strelka%3A%20D%C3%A1v%C3%A1te%20zv%C3%AD%C5%99at%C5%AFm%20band%C3%A1%C5%BEe%2C%20boti%C4%8Dky%20nebo%20senzory%3F&body=D%C3%A1v%C3%A1te%20zv%C3%AD%C5%99at%C5%AFm%20band%C3%A1%C5%BEe%2C%20boti%C4%8Dky%20nebo%20senzory%3F%20Co%20na%20noze%20vydr%C5%BE%C3%AD%2C%20aby%20to%20zv%C3%AD%C5%99e%20neokousalo%20ani%20neshodilo%3F%0A%0AOdpov%C4%9B%C4%8F%3A%20)
- **Zkoumáte pohyb zvířat?** Potřebujete sílu nárazu kopyta, nebo stačí vědět, kdy noha dopadla a
  kdy se zvedla?
  → [odpovědět na GitHubu](https://github.com/Project-NIC/NIC-Strelka/issues/new?title=NIC-Strelka%3A%20Zkoum%C3%A1te%20pohyb%20zv%C3%AD%C5%99at%3F&body=Zkoum%C3%A1te%20pohyb%20zv%C3%AD%C5%99at%3F%20Pot%C5%99ebujete%20s%C3%ADlu%20n%C3%A1razu%20kopyta%2C%20nebo%20sta%C4%8D%C3%AD%20v%C4%9Bd%C4%9Bt%2C%20kdy%20noha%20dopadla%20a%20kdy%20se%20zvedla%3F%0A%0AOdpov%C4%9B%C4%8F%3A%20) · [e-mailem](mailto:n.i.c.laboratories@gmail.com?subject=NIC-Strelka%3A%20Zkoum%C3%A1te%20pohyb%20zv%C3%AD%C5%99at%3F&body=Zkoum%C3%A1te%20pohyb%20zv%C3%AD%C5%99at%3F%20Pot%C5%99ebujete%20s%C3%ADlu%20n%C3%A1razu%20kopyta%2C%20nebo%20sta%C4%8D%C3%AD%20v%C4%9Bd%C4%9Bt%2C%20kdy%20noha%20dopadla%20a%20kdy%20se%20zvedla%3F%0A%0AOdpov%C4%9B%C4%8F%3A%20)

<details>
<summary><b>Další otázky</b></summary>

- **Hodnotíte kulhání?** Okem, nebo přístrojem, a co vám na tom přístroji nevyhovuje?
  → [odpovědět na GitHubu](https://github.com/Project-NIC/NIC-Strelka/issues/new?title=NIC-Strelka%3A%20Hodnot%C3%ADte%20kulh%C3%A1n%C3%AD%3F&body=Hodnot%C3%ADte%20kulh%C3%A1n%C3%AD%3F%20Okem%2C%20nebo%20p%C5%99%C3%ADstrojem%2C%20a%20co%20v%C3%A1m%20na%20tom%20p%C5%99%C3%ADstroji%20nevyhovuje%3F%0A%0AOdpov%C4%9B%C4%8F%3A%20) · [e-mailem](mailto:n.i.c.laboratories@gmail.com?subject=NIC-Strelka%3A%20Hodnot%C3%ADte%20kulh%C3%A1n%C3%AD%3F&body=Hodnot%C3%ADte%20kulh%C3%A1n%C3%AD%3F%20Okem%2C%20nebo%20p%C5%99%C3%ADstrojem%2C%20a%20co%20v%C3%A1m%20na%20tom%20p%C5%99%C3%ADstroji%20nevyhovuje%3F%0A%0AOdpov%C4%9B%C4%8F%3A%20)
- **Měli byste před vyšetřením dvě minuty na kalibraci?** Každá jednotka se položí na šest stran,
  na každou na 5 sekund. Dělali byste to, a jak často?
  → [odpovědět na GitHubu](https://github.com/Project-NIC/NIC-Strelka/issues/new?title=NIC-Strelka%3A%20M%C4%9Bli%20byste%20p%C5%99ed%20vy%C5%A1et%C5%99en%C3%ADm%20dv%C4%9B%20minuty%20na%20kalibraci%3F&body=M%C4%9Bli%20byste%20p%C5%99ed%20vy%C5%A1et%C5%99en%C3%ADm%20dv%C4%9B%20minuty%20na%20kalibraci%3F%20Ka%C5%BEd%C3%A1%20jednotka%20se%20polo%C5%BE%C3%AD%20na%20%C5%A1est%20stran%2C%20na%20ka%C5%BEdou%20na%205%20sekund.%20D%C4%9Blali%20byste%20to%2C%20a%20jak%20%C4%8Dasto%3F%0A%0AOdpov%C4%9B%C4%8F%3A%20) · [e-mailem](mailto:n.i.c.laboratories@gmail.com?subject=NIC-Strelka%3A%20M%C4%9Bli%20byste%20p%C5%99ed%20vy%C5%A1et%C5%99en%C3%ADm%20dv%C4%9B%20minuty%20na%20kalibraci%3F&body=M%C4%9Bli%20byste%20p%C5%99ed%20vy%C5%A1et%C5%99en%C3%ADm%20dv%C4%9B%20minuty%20na%20kalibraci%3F%20Ka%C5%BEd%C3%A1%20jednotka%20se%20polo%C5%BE%C3%AD%20na%20%C5%A1est%20stran%2C%20na%20ka%C5%BEdou%20na%205%20sekund.%20D%C4%9Blali%20byste%20to%2C%20a%20jak%20%C4%8Dasto%3F%0A%0AOdpov%C4%9B%C4%8F%3A%20)
- **Nabíjíte na klinice sadu přístrojů?** Kolik najednou a co vás na tom zdržuje?
  → [odpovědět na GitHubu](https://github.com/Project-NIC/NIC-Strelka/issues/new?title=NIC-Strelka%3A%20Nab%C3%ADj%C3%ADte%20na%20klinice%20sadu%20p%C5%99%C3%ADstroj%C5%AF%3F&body=Nab%C3%ADj%C3%ADte%20na%20klinice%20sadu%20p%C5%99%C3%ADstroj%C5%AF%3F%20Kolik%20najednou%20a%20co%20v%C3%A1s%20na%20tom%20zdr%C5%BEuje%3F%0A%0AOdpov%C4%9B%C4%8F%3A%20) · [e-mailem](mailto:n.i.c.laboratories@gmail.com?subject=NIC-Strelka%3A%20Nab%C3%ADj%C3%ADte%20na%20klinice%20sadu%20p%C5%99%C3%ADstroj%C5%AF%3F&body=Nab%C3%ADj%C3%ADte%20na%20klinice%20sadu%20p%C5%99%C3%ADstroj%C5%AF%3F%20Kolik%20najednou%20a%20co%20v%C3%A1s%20na%20tom%20zdr%C5%BEuje%3F%0A%0AOdpov%C4%9B%C4%8F%3A%20)
- **Pracujete v laboratoři s Visual3D, QTM nebo Nexusem?** Otevře váš program soubor C3D jen s
  analogovými kanály, bez značek?
  → [odpovědět na GitHubu](https://github.com/Project-NIC/NIC-Strelka/issues/new?title=NIC-Strelka%3A%20Pracujete%20v%20laborato%C5%99i%20s%20Visual3D%2C%20QTM%20nebo%20Nexusem%3F&body=Pracujete%20v%20laborato%C5%99i%20s%20Visual3D%2C%20QTM%20nebo%20Nexusem%3F%20Otev%C5%99e%20v%C3%A1%C5%A1%20program%20soubor%20C3D%20jen%20s%20analogov%C3%BDmi%20kan%C3%A1ly%2C%20bez%20zna%C4%8Dek%3F%0A%0AOdpov%C4%9B%C4%8F%3A%20) · [e-mailem](mailto:n.i.c.laboratories@gmail.com?subject=NIC-Strelka%3A%20Pracujete%20v%20laborato%C5%99i%20s%20Visual3D%2C%20QTM%20nebo%20Nexusem%3F&body=Pracujete%20v%20laborato%C5%99i%20s%20Visual3D%2C%20QTM%20nebo%20Nexusem%3F%20Otev%C5%99e%20v%C3%A1%C5%A1%20program%20soubor%20C3D%20jen%20s%20analogov%C3%BDmi%20kan%C3%A1ly%2C%20bez%20zna%C4%8Dek%3F%0A%0AOdpov%C4%9B%C4%8F%3A%20)
- **Kováte koně, nebo jim dáváte plastové podkovy?** Kde v podkově by malé čidlo přežilo?
  → [odpovědět na GitHubu](https://github.com/Project-NIC/NIC-Strelka/issues/new?title=NIC-Strelka%3A%20Kov%C3%A1te%20kon%C4%9B%2C%20nebo%20jim%20d%C3%A1v%C3%A1te%20plastov%C3%A9%20podkovy%3F&body=Kov%C3%A1te%20kon%C4%9B%2C%20nebo%20jim%20d%C3%A1v%C3%A1te%20plastov%C3%A9%20podkovy%3F%20Kde%20v%20podkov%C4%9B%20by%20mal%C3%A9%20%C4%8Didlo%20p%C5%99e%C5%BEilo%3F%0A%0AOdpov%C4%9B%C4%8F%3A%20) · [e-mailem](mailto:n.i.c.laboratories@gmail.com?subject=NIC-Strelka%3A%20Kov%C3%A1te%20kon%C4%9B%2C%20nebo%20jim%20d%C3%A1v%C3%A1te%20plastov%C3%A9%20podkovy%3F&body=Kov%C3%A1te%20kon%C4%9B%2C%20nebo%20jim%20d%C3%A1v%C3%A1te%20plastov%C3%A9%20podkovy%3F%20Kde%20v%20podkov%C4%9B%20by%20mal%C3%A9%20%C4%8Didlo%20p%C5%99e%C5%BEilo%3F%0A%0AOdpov%C4%9B%C4%8F%3A%20)

</details>

## Části

| část | co to je |
|---|---|
| <img src="pictures/belka.jpg" width="90"/><br/>[**Belka**](PARTS.md) | jednotka připevněná na zvířeti, se svým senzorem a kartou, na své základní desce, [Materince](BOARD.md), jejíž jádro sdílí každá jednotka. |
| <img src="pictures/zvjozdocka.jpg" width="90"/><br/>[**Zvjozdočka**](PARTS.md) | Belka pro průmysl, se surovými daty ICM-42686-P až do 32 kHz: pro stroje v hale, samostatná sada s vlastním Povodokem |
| <img src="pictures/ugoljok.jpg" width="90"/><br/>[**Ugoljok**](PARTS.md) | koncept: Belka pro velké rázy na kopytě, s LSM6DSV320X do ±320 g v pevnější krabičce; je popsaný, ale nevyrábí se, kdo ho potřebuje, postaví si ho. Vyšetření rázů zatím obslouží Kryska se stejným senzorem |
| <img src="pictures/povodok.jpg" width="90"/><br/>[**Povodok**](BOARD.md#povodok) | velitel sady, jeden až čtyři v sadě kvůli dosahu: posílá čas, sbírá, co si telefon žádá, a předává to dál, po USB nebo Wi-Fi; jeho vlastní Materinka s modulem Wi-Fi, bez senzoru a karty — jeho deska v [`BOARD.md`](BOARD.md#povodok), firmware ve [`FIRMWARE.md`](FIRMWARE.md), spojení s telefonem v [`PHONE.md`](PHONE.md) |
| <img src="pictures/materinka.jpg" width="90"/><br/>[**Materinka**](BOARD.md) | základní deska, na které je postavená každá jednotka: jedno jádro nakreslené stejně, každá jednotka svoje |
| <img src="pictures/kryska.jpg" width="90"/><br/>[**Kryska**](kryska/README.md) | malá Belka, pro malá zvířata a běžná vyšetření: paměť na své desce, odolná už v základu |
| <img src="pictures/pusinka.jpg" width="90"/><br/>[**Pušinka**](APP.md) | aplikace v telefonu veterináře nebo v počítači; její základ v [`app/`](app/) |
| <img src="pictures/stykovka.jpg" width="90"/><br/>[**Stykovka**](PARTS.md#the-inlet) | součást hardwaru: pětipinový magnetický konektor, Promax NC2347-05B na kabelu proti NF2347-05B ve víku jednotky, na kabelu nebo na stanici pro celou sadu s USB hubem, ta zatím nenavržená. Slouží jen k nabíjení a k USB do počítače, který zkopíruje všechny jednotky naráz |
| <img src="pictures/korabl.jpg" width="90"/><br/>[**Korabl**](koroljov/README.md) | krabička jednotky, každé ve své velikosti: utěsněné pouzdro, okénko pro světlo, uchycení |
| <img src="pictures/semjorka.jpg" width="90"/><br/>[**Semjorka**](koroljov/README.md) | kufr, který nese celou sadu |
| <img src="pictures/koroljov.jpg" width="90"/><br/>[**Koroljov**](koroljov/README.md) | stavitel: jednotka a sada jako stavba — Korably, jednotka na těle, Stykovka a Semjorka |

Proč psi a co znamenají jména, je ve [jménech](NAMES.md) (anglicky).

**Obrazovky Pušinky v náčrtu** — představa, ne hotový vzhled; všechny v
[`APP.md`](APP.md), *The menus* (anglicky):

<table align="center"><tr>
<td align="center"><img src="app/mockups/en/measurement-a-choice.png" width="290"/><br/>
měření: výběr jednotek</td>
<td align="center"><img src="app/mockups/en/measurement-c-curves.png" width="290"/><br/>
křivky živého pohledu</td>
<td align="center"><img src="app/mockups/en/data-b-download.png" width="290"/><br/>
stahování do jednoho C3D</td>
</tr></table>

## Jak to funguje

```
  Pušinka, v telefonu nebo počítači
        │  USB na magnetickém kontaktu, nebo Wi-Fi na 5 GHz:
        │  Povodok jako klient hotspotu telefonu, notebooku nebo sítě budovy
  Povodok 1 … 4, vodítka — první velí
        │  vlastní rádio Strelky na 2,4 GHz: SYNC každého Povodoku ve vlastním slotu;
        │  Belka vysílá ve vlastním slotu, mezi SYNCy na vlastní hodiny
  ┌─────┼──────┬────────┐
Belka Belka  Belka …  Belka       každá slyší kterýkoli Povodok; žádná nic nepřeposílá
                                  (až 32 jednotek v sadě)
```

- **Jeden čas pro celou sadu.** Každý Povodok posílá svůj SYNC každých 20 ms; každá Belka řídí
  hodiny svého senzoru tik po tiku, až její vzorky padnou na mřížku sady, takže všechny jednotky
  vzorkují ve stejných okamžicích, na mikrosekundy.
- **Záznam celý v každé Belce**, na její vlastní kartě microSD, ve vlastním formátu Strelky popsaném
  po bajtech ([`RECORD.md`](RECORD.md)), s převodníky do C3D a CSV; co rádio zmešká, zůstane na
  kartě. Belka nepočítá nic kromě svého natočení pro živý náhled a své kalibrace ze šesti stran:
  každá analýza je věc aplikace nebo počítače.
- **Živý náhled** 50 nebo 100 Hz na jednotku, jako kvaterniony nebo surové kroky: sebraný prvním
  Povodokem a poslaný dál kabelem USB nebo po Wi-Fi, nebo každý Povodok v jedné síti Wi-Fi posílá,
  co slyší ([`PRINCIPLE.md`](PRINCIPLE.md)).
- **Zámek.** Heslo aplikace se ověřuje výzvou a odpovědí a nikdy nejde kabelem ani vzduchem; každý
  paket mezi Povodokem a Belkami i každý SYNC je podepsaný klíčem sady; firmware se spustí, jen když
  je podepsaný výrobcem.
- **Stahování** po rádiu; nebo každá Belka na svém kabelu jako disk, v sadě jen ke čtení; nebo celá
  sada ve Stykovce s rozbočovačem USB, počítač zkopíruje všechny disky najednou.
- **Žádné tlačítko:** dva magnety, A a B, a dvoubarevné světlo — zapnutí, vypnutí, stav článku,
  tovární nastavení; měření spouští a zastavuje aplikace ([`FIRMWARE.md`](FIRMWARE.md),
  *The magnets and the light*).

Deska a součástky jsou v [`BOARD.md`](BOARD.md) a [`PARTS.md`](PARTS.md), firmware ve
[`FIRMWARE.md`](FIRMWARE.md), strana aplikace po bajtech v [`PHONE.md`](PHONE.md) a
[`COMMANDS.md`](COMMANDS.md) (anglicky).

## Co existuje

<details>
<summary>Systémy, které měří pohybující se zvíře inerciálními senzory na těle: levné sady, pro koně,
pro psy, pro krávy</summary>

- **Levné sady — to, co Strelka nahrazuje.** Bezdrátové jednotky MPU-9250 prodávané po čtyřech v
  sadě, typu WitMotion WT901BLECL: Bluetooth LE 5.0, výstup až 200 Hz, asi 48 $ za jednotku
  ([RobotShop](https://www.robotshop.com/products/witmotion-witmotion-wt901blecl-mpu9250-high-precision-9-axis-gyroscope-accelerometer-magnetometer-3-axis-bluetooth-ahrs-imu-sensor-arduino)),
  nejvýš čtyři najednou
  ([Desertcart](https://desertcart.lk/products/511015272-bluetooth-5-0-accelerometer-inclinometer-wt-9011-dcl-mpu-9250-high-precision-9-axis-gyroscope-angle-xy-0-2-accuracy-magnetometer-with-kalman-filter-low-power-3-axis-ahrs-imu-sensor-for-arduino)).
- **Kůň.** Equinosis Lameness Locator, prodávaný veterinářům: senzory na hlavě, pánvi a pravé hrudní
  končetině, data proudí do tabletu, zatímco kůň klusá ([University of
  Adelaide](https://www.adelaide.edu.au/vet/ua/media/528/Client-Brochure_2019-web.pdf), [Horse
  Sport](https://horsesport.com/magazine/business/pinpointing-lameness-with-technology/)).
  EquiMoves, výzkumný systém: až osm synchronizovaných senzorů na záhlaví, kohoutku, křížové kosti,
  hrudní kosti a na každé noze ([Bosch et al., *Sensors* 2018](https://doi.org/10.3390/s18030850)).
- **Pes.** Žádný systém prodávaný pro psy jsme nenašli. Lameness Locator s upraveným softwarem byl
  vyzkoušen na klusajících psech ([Stenman, SLU 2019](https://stud.epsilon.slu.se/14611/));
  GaitKeeper je výzkumný systém
  ([PMC5335924](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC5335924/)).
- **Kráva.** Jen výzkum: akcelerometry na pánevních končetinách na čtyřech farmách ([*Animal*
  2015](https://resolve.cambridge.org/core/journals/animal/article/abs/lameness-detection-via-legmounted-accelerometers-on-dairy-cows-on-four-commercial-farms/2B43F96D169CE6C73F559435AE828915)),
  devět senzorů na těle krav s vyvolaným kulháním na hrudní končetinu ([Leclercq et al., *Animal*
  2025](https://pub.epsilon.slu.se/id/document/20449105)).

</details>

**Jak víme, že to funguje:** na stejném zvířeti ve stejnou chvíli ukáže Strelka totéž, co systém
prodávaný veterinářům. U koně je to takový systém; u psa a krávy, kde se žádný neprodává, výzkumný
systém nebo změny, které uvádějí jeho publikované studie.

## Co musí umět

1 až 32 jednotek na jakémkoli zvířeti, asi 100 Hz do paměti a až několik kHz, živý náhled na 50
nebo 100 Hz, jeden čas na mikrosekundy, aspoň 15 min na jedno nabití — každý požadavek s jeho
rozsahem v [`REQUIREMENTS.md`](REQUIREMENTS.md).

## Kde co najít

Stránky jsou anglicky.

| stránka | co |
|---|---|
| **Začni tady** | |
| [`STATUS.md`](STATUS.md) | co je uzavřené, co otevřené, co řekne až postavený kus |
| [`COMPATIBILITY.md`](COMPATIBILITY.md) | co běží na kterém systému, od které verze a proč jinde ne |
| [`REQUIREMENTS.md`](REQUIREMENTS.md) | co musí sada umět, v rozsazích |
| [`NAMES.md`](NAMES.md) | psi a co znamenají jména; každá část nakreslená |
| **Pro veterináře a uživatele** | |
| [`APP.md`](APP.md) | co umí Pušinka, aplikace: šest menu, kalibrace, živý náhled |
| [`app/mockups/`](app/mockups/) | obrazovky Pušinky v náčrtu, obrázek na obrazovku |
| [`ANALYSIS.md`](ANALYSIS.md) | míry kulhání, první kostra podle publikovaných metod |
| [`RECORD.md`](RECORD.md) | co Belka zapisuje na kartu, po bajtech, i s tabulkou sady |
| **Hardware** | |
| [`PARTS.md`](PARTS.md) | součástky, každá s požadavkem, který splňuje |
| [`BOARD.md`](BOARD.md) | Materinka, základní desky tří jednotek — schéma jako spoje, hodnoty, seznam součástek |
| [`kryska/`](kryska/README.md) | Kryska, malá Belka, pro malá zvířata |
| [`koroljov/`](koroljov/README.md) | Koroljov, stavitel: Korably, jednotka na těle, Stykovka a Semjorka |
| [`board/`](board/) | součástky a sítě jako seznam a jako netlist pro EasyEDA; bloková schémata; skripty, které je kreslí |
| [`REGULATIONS.md`](REGULATIONS.md) | rádiová pravidla České republiky a EU, citovaná z jejich textů |
| **Firmware a rádio** | |
| [`PRINCIPLE.md`](PRINCIPLE.md) | jak to funguje: pravidla sady, rádio, fyzika každého bloku a hrubý výpočet |
| [`FIRMWARE.md`](FIRMWARE.md) | co dělá firmware Belky a Povodoku, každý sám |
| [`firmware/`](firmware/) | projekty nRF Connect SDK tří jednotek, program FLPR a jejich společný kód, kontrolovaný na hostiteli |
| [`COMMANDS.md`](COMMANDS.md) | co si říkají aplikace, Povodok a Belky přes SMP, po bajtech |
| [`PHONE.md`](PHONE.md) | co si říká první Povodok s telefonem, po bajtech |
| **Software a nástroje** | |
| [`app/`](app/) | základ aplikace ve Flutteru: protokol v Dartu a šest menu Pušinky |
| [`tools/`](tools/) | nástroje záznamu, do CSV a C3D; testy firmwaru; Černuška, simulovaný Povodok; soubor sady; obrazy firmwaru pro aplikaci |
| [`analysis/`](analysis/) | kód měr kulhání a jeho kontroly na syntetických klusech |
| [`calc/`](calc/) | skripty za každým číslem, jejich vstupy se zdroji v `params.py` a `check.py` |
| **Pozadí** | |
| [`WHY.md`](WHY.md) | co bylo zváženo a odloženo, a proč |
| [`CONTRIBUTING.md`](CONTRIBUTING.md) | jak se změna dostane dovnitř: forma stránek, kontroly, co pomůže nejvíc |

## Co je otevřené

Co je uzavřené, co otevřené a co řekne až postavený kus, je v [`STATUS.md`](STATUS.md). Nakreslené
desky přijdou po verzi 0.9.

Software pod licencí MIT, viz [LICENSE](LICENSE); návrh hardwaru, stránky a obrázky pod CERN-OHL-P
v2, viz [LICENSE-HW](LICENSE-HW).

## Poděkování

AI asistentovi Claude (Anthropic) za velkou pomoc s tímto projektem.

Vive la résistance ! ✊
