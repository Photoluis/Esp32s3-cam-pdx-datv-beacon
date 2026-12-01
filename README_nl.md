# ESP32-S3-CAM_PDX DATV Beacon

*[English](README.md) · [Italiano](README_it.md) · [Deutsch](README_de.md) · [Español](README_es.md) · [Français](README_fr.md) · [Português](README_pt.md) · Nederlands · [Polski](README_pl.md) · [Ελληνικά](README_el.md) · [日本語](README_ja.md) · [العربية](README_ar.md) · [Русский](README_ru.md)*

Een zelfstandig **DVB-S2**-amateurtelevisiebaken voor de 13 cm-band (2300–2450 MHz) — en via een externe mixer voor
elke andere band — gebouwd op één enkel **ESP32-S3-camerabord**. De wifizender van de chip werkt als I/Q-modulator;
video, MPEG-TS-multiplexing, DVB-S2-codering (BCH, LDPC, PL-frames) en QPSK met RRC-filter worden volledig op de
ESP32-S3 berekend. Geen SDR, pc of Raspberry Pi nodig.

![Ontvangen met Portsdown 4 en Minitiouner, MER 26 dB](docs/img/test_mer_20261030/05_m9.6dB_MER26.0.jpg)

## Nieuw in v1.3.0 — Full Release

- **microSD-afspeellijst:** tot 8 testbeelden (`.bin`, elk tot 4 MB) op de microSD van het bord, beurtelings
  uitgezonden, één per cyclus. Uploaden **via wifi** vanuit het dashboard of met
  [PDX Beacon Studio](https://github.com/Photoluis/PDX-Beacon-Studio), of met een kaartlezer in de map `beacon` zetten.
  Een bestand dat niet in de transportstroom past wordt overgeslagen (met de reden in het seriële logboek) en de cyclus
  gaat door.
- **Vloeiend beeld op elke ontvanger:** de TS-multiplexer van het bord is opnieuw gebouwd (PAT/PMT elke 0,25 s, PCR elke
  80 ms, tot 8 AAC-frames per PES, controle van het echte pakketbudget). Vroeger kwam een testbeeld dicht bij de
  TS-capaciteit te laat aan en bleven live-decoders (DecSAT, Portsdown, MiniTiouner) ~2 s stilstaan; de tijd van de stroom
  loopt nu ook door over de herstarts tussen de cycli (een vergrendelde ontvanger ziet de klok niet meer terugspringen).
- **Wifi-client:** in de configuratie en in de pauzes van de cyclus maakt het baken verbinding met het thuisnetwerk
  (adres van de router, tijd via NTP); antwoordt het netwerk niet, dan start de gewone hotspot `<ROEPNAAM>-BEACON`.
- **Dashboard in 12 talen** (IT EN DE ES FR PT NL PL EL JA AR RU, Russisch is nieuw), vier tabbladen: BAKEN ·
  AFSTANDSBEDIENING · STATION / PA · NETWERK / SLOTS; de pagina staat gecomprimeerd (gzip) in de firmware.
- **Nieuw standaardtestbeeld** voor 250 kS FEC 1/2 en hoger. Testbeelden van PDX Beacon Studio dragen de minimale SR en
  FEC in hun naam, bijv. `IZ7PDX_SR_Min_500kS_FEC1-2.bin`.
- **Experimenteel (ingebouwd, nog niet in de lucht getest):** afstandsbediening met paren subaudiotonen (21 kanalen,
  geautoriseerde roepnamen, QSY, [commando's](docs/TELECONTROLLO_COMANDI.md)), PTT-sequencer met 5 relais voor een externe
  PA, kristalcorrectie met de temperatuur, **stille Parrot** (luistert alleen en antwoordt stations op zijn frequentie en
  SR), **GPS-tijd** (NEO-6M op GPIO14), **gesynchroniseerde slots van 60 s** zoals FT8/WSPR en een **automatisch QSO**
  tussen twee bakens. Rapporten zijn welkom.

| Ontvangen met DecSAT v1.17 — 500 kS QPSK 3/4, Es/N0 31 dB | microSD-afspeellijst en upload via wifi in het dashboard |
|---|---|
| ![Testbeeld Pd4Pdx van de microSD, DecSAT](docs/img/v130_decsat_pd4pdx_500k34.jpg) | ![microSD-sectie van het dashboard](docs/img/v130_microsd_playlist.jpg) |
| ![Halloween-testbeeld via IQ7GC/B](docs/img/v130_decsat_halloween.jpg) | ![Dronevideo IZ7PDX/B, SR min 500 kS FEC 1/2](docs/img/v130_decsat_iz7pdx_drone.jpg) |

![Testbeeld IQ7GC/B, QPSK 4/5, ontvangen met DecSAT](docs/img/v130_decsat_iq7gc.jpg)

## Kenmerken

- **DVB-S2 QPSK**, symbol rate **125 / 250 / 333 / 500 / 1000 kS/s** (1000 kS alleen met het testbeeld), FEC 1/2 tot
  9/10, normale frames met pilots — ontvangen met **MER 23–27 dB** op Portsdown 4 en Minitiouner (MER 25 bij 500 en
  1000 kS, v1.1.0). DVB-S2-encoder geschreven volgens ETSI EN 302 307-1 en bit voor bit gecontroleerd (42/42 gevallen).
- **2300–2450 MHz** rechtstreeks; **MF-uitgang voor een externe mixer** (transverter): stel de lokale oscillator in en de
  eindfrequentie verschijnt in de tekst in beeld en in de DVB-servicenaam; een omgekeerd spectrum wordt gecompenseerd.
- **Parrot-modus** (nieuw in v1.2.0): in de pauzes van de cyclus **luistert het baken op zijn eigen frequentie**,
  decodeert een DVB-S2-station (QPSK tot 500 kS) op de chip, leest de roepnaam en **antwoordt in de lucht** met QSO, MER,
  marge, RF-niveau, SR, FEC, afwijking en de ontvangen constellatie (of het beeld) — zie de
  [Parrot-handleiding](docs/PARROT_GUIDE.md).
- **Live camera** (H.264 320x180, 16:9; horizontaal / verticaal te spiegelen), camera als **beeld-in-beeld** op het
  testbeeld, standaardtestbeeld H.265, testbeeld met **live gegevens**, **eigen testbeelden** (een foto van de telefoon of
  een op de pc voorbereide video) — met Halloween erbij.
- **Zelfstandig baken**: cyclus testbeeld / camera / pauze met **cyclusschema** op de webpagina, automatische start bij
  inschakelen, uitgangsniveau in dB, **status-led als verkeerslicht** (groen = ontvangst, geel = stand-by, rood
  knipperend = TX, sneller bij hoger niveau; normaal, minimaal of uit voor batterij/zon), **STOP-knop op GPIO0** (BOOT of
  een externe drukknop naar GND).
- **Telemetrie in beeld** (optioneel): chiptemperatuur, bedrijfstijd en cyclusnummer; temperatuur ook op de webpagina en
  in het seriële logboek aan het eind van elk segment. **QTH-locator** in beeld en in de DVB-providernaam.
- **Instellen vanaf de telefoon** in 12 talen (IT, EN, DE, ES, FR, PT, NL, PL, EL, JA, AR, RU) als er niet wordt
  uitgezonden, via de hotspot van het baken of het thuisnetwerk; volledige set seriële commando's.
- **Eigen testbeelden** met [PDX Beacon Studio](https://github.com/Photoluis/PDX-Beacon-Studio) (Windows en Linux,
  12 talen): video of afbeelding erin slepen, minimale SR en FEC kiezen, via wifi naar de microSD uploaden.
- Ook voor de **Seeed XIAO ESP32S3 Plus** (zonder camera, tot 40 kS) — met dank aan OK1CDJ.

## Installeren

- **Vanuit de browser, niets te installeren:** https://photoluis.github.io/Esp32s3-cam-pdx-datv-beacon/ (Chrome / Edge)
- **Windows-pakket** met `esptool.exe` en dubbelklikscripts: `…_Windows.zip` op de
  [releasepagina](https://github.com/Photoluis/Esp32s3-cam-pdx-datv-beacon/releases)
- Stap-voor-staphandleiding (browser, Windows, Python, vanuit de broncode): [docs/INSTALL.md](docs/INSTALL.md) (Engels) ·
  [italiano](docs/INSTALL_it.md)

De firmware is gebouwd met ESP-IDF, niet met Arduino: de Arduino-IDE is niet nodig om hem te installeren.

## Documentatie

- [Installatiehandleiding](docs/INSTALL.md) (Engels)
- [Handleiding Parrot-modus](docs/PARROT_GUIDE.md) (Engels): cyclusschema, led, het antwoord, STOP-knop op GPIO0
  ([italiano](docs/PARROT_GUIDE_it.md))
- [Het project](docs/PROGETTO.md) (Italiaans; [volledige pdf](docs/ESP32-S3-CAM_PDX_DATV_Beacon.pdf), ook offline)
- [Presentatie in 11 talen](docs/presentazione/) met een uitnodiging om mee te werken (Markdown + pdf)
- [Eigen testbeelden](docs/MONOSCOPIO.md) (Italiaans) — eenvoudiger met [PDX Beacon Studio](https://github.com/Photoluis/PDX-Beacon-Studio)
- [Afstandsbediening](docs/TELECONTROLLO.md) en [de seriële commando's](docs/TELECONTROLLO_COMANDI.md) (Italiaans, experimenteel)
- [Nieuw in v1.3.0](docs/RELEASE_v1.3.0.md) · [pdf van één pagina](docs/ESP32-S3-CAM_PDX_DATV_Beacon_v1.3.0_news.pdf) (Engels)
- [MER-/lineariteitstest](docs/TEST_MER_20261030.md), 30-10-2026 (Italiaans)

## Hardware

- ESP32-S3 N16R8-bord (16 MB flash, 8 MB PSRAM) met camera OV3660, USB-C en seriële TTL, RGB-led op GPIO48
  (getest: diymore ESP32-S3-CAM, Freenove-indeling).
- 13 cm-antenne. **Voor uitzenden is een banddoorlaatfilter op de uitgang verplicht**: de DAC maakt spiegelfrequenties.
- **RF-uitgang af fabriek op de printantenne:** om de IPEX-connector te gebruiken (nodig voor het filter en voor
  vermogensmetingen) moet een piepklein 0402-onderdeel op de module worden verplaatst — zie [docs/ANTENNA_IPEX.md](docs/ANTENNA_IPEX.md).
- Een DVB-S2-ontvanger (bijv. Minitiouner / Portsdown 4, of een PlutoSDR met DecSAT).
- Optioneel: microSD-kaart (FAT32) in de sleuf van het bord; GPS-module NEO-6M (TX → GPIO14) voor de experimentele slots.
- **Niet aanbevolen:** een bord van het type DevKitC-1, getest op 15-11-2026, had een frequentiefout van ≈ 28 ppm, een
  hete chip en weinig vermogen — zie [docs/BOARD_NOT_RECOMMENDED.md](docs/BOARD_NOT_RECOMMENDED.md).

![Bord ESP32-S3-CAM N16R8 met camera OV3660, USB-C-poorten COM (CH340) en OTG](docs/img/board_esp32s3_cam_n16r8.jpg)

**Waarom de S3 en niet de C3?** De ESP32-C3 heeft één RISC-V-kern, geen PSRAM en geen camera-interface: hij kan camera,
H.264-encoder en DVB-S2-codeerder niet tegelijk laten draaien. Het baken heeft de S3 nodig (twee kernen, 8 MB PSRAM,
parallelle camerapoort); firmware en randapparatuur verschillen, dus de C3 is geen directe vervanger.

![Vergelijking ESP32-C3 en ESP32-S3](docs/img/esp32_c3_vs_s3.png)

## Bouwen en flashen

Firmware (ESP-IDF 6.1):
```
cd firmware
idf.py set-target esp32s3
idf.py -p COM3 flash
```
Standaardtestbeeld en PiP-achtergrond (pc: Python 3 met numpy en Pillow, ffmpeg met libx265):
```
cd tools
python make_es.py -o out/mono_es.bin
python make_bg.py -o out/bg_std.bin
python -m esptool --port COM3 write-flash 0x810000 out/mono_es.bin 0xC10000 out/bg_std.bin
```
Belangrijkste seriële commando's (115200 baud): `INFO`, `CONFIG`, `SET <sleutel> <waarde>`, `SAVE`, `BEACON`, `ESPLAY`,
`MEDIA`, `LEDTEST`, `PARROT`; de volledige lijst staat bovenaan in `firmware/main/main.c`. Webpagina: wifinetwerk
`<ROEPNAAM>-BEACON`, http://192.168.4.1.

## Meewerken

Ontvangstrapporten, foutmeldingen, verbeterwensen en nalezingen van de vertalingen zijn zeer welkom: open een *Issue* of
een *Discussion*, of schrijf naar **iz7pdx@gmail.com**.

## Juridische opmerking

Het bord zendt alleen tussen 2300 en 2450 MHz. **Gebruik het alleen met een geldige zendvergunning, op de frequenties en
met het vermogen die uw vergunning en het bandplan toestaan**, altijd met een geschikt filter op de uitgang (en na de
mixer bij gebruik van een transverter).

## Dankwoord

- DVB-S2: ETSI EN 302 307-1 V1.4.1. LDPC-tabellen uit de norm gehaald en gecontroleerd (`tools/dvbs2/etsi_tables.py`).
- Espressif-componenten: ESP-IDF, esp32-camera, esp_h264 (Apache 2.0; esp_h264 bevat OpenH264, BSD, en tinyh264).
- Ontvangstpad van de Parrot: de "dump"-opname van de radio van de ESP32-S3 zoals beschreven door eSpDR / esp32-sdr-trx
  (0BSD); de DVB-S2-ontvanger (detectie, timing, PL-header, LDPC, TS, SDT) is eigen code.

## Licentie

GPL-3.0 — zie [LICENSE](LICENSE). © 2026 Luigi D'Arcangelo IZ7PDX — iz7pdx@gmail.com
