# ESP32-S3-CAM_PDX DATV Beacon

*[English](README.md) · [Italiano](README_it.md) · Deutsch · [Español](README_es.md) · [Français](README_fr.md) · [Português](README_pt.md) · [Nederlands](README_nl.md) · [Polski](README_pl.md) · [Ελληνικά](README_el.md) · [日本語](README_ja.md) · [العربية](README_ar.md) · [Русский](README_ru.md)*

Eine eigenständige **DVB-S2**-Amateurfernseh-Bake für das 13-cm-Band (2300–2450 MHz) — und über einen externen Mischer
für jedes andere Band — auf einer einzigen **ESP32-S3-Kameraplatine**. Der WLAN-Sender des Chips arbeitet als
I/Q-Modulator; Video, MPEG-TS-Multiplex, DVB-S2-Codierung (BCH, LDPC, PL-Rahmen) und QPSK mit RRC-Filter werden
vollständig auf dem ESP32-S3 berechnet. Kein SDR, kein PC, kein Raspberry Pi nötig.

![Empfangen mit Portsdown 4 und Minitiouner, MER 26 dB](docs/img/test_mer_20261030/05_m9.6dB_MER26.0.jpg)

## Neu in v1.3.0 — Full Release

- **microSD-Abfolge:** bis zu 8 Testbilder (`.bin`, je bis 4 MB) auf der microSD der Platine, rotierend gesendet, eines
  pro Zyklus. Hochladen **über WLAN** aus dem Dashboard oder mit [PDX Beacon Studio](https://github.com/Photoluis/PDX-Beacon-Studio),
  oder mit einem Kartenleser in den Ordner `beacon` kopieren. Eine Datei, die nicht in den Transportstrom passt, wird
  übersprungen (Grund im seriellen Protokoll) und der Zyklus läuft weiter.
- **Flüssiges Video auf jedem Empfänger:** der TS-Multiplexer der Platine wurde neu gebaut (PAT/PMT alle 0,25 s, PCR
  alle 80 ms, bis zu 8 AAC-Frames pro PES, Prüfung des echten Paketbudgets). Vorher kam ein Testbild nahe an der
  TS-Kapazität zu spät an und Live-Decoder (DecSAT, Portsdown, MiniTiouner) standen ~2 s still; die Zeit des Stroms läuft
  jetzt auch über die Neustarts zwischen den Zyklen weiter (ein eingerasteter Empfänger sieht die Uhr nicht mehr springen).
- **WLAN-Client:** in der Konfiguration und in den Zykluspausen verbindet sich die Bake mit dem Heimnetz (Adresse vom
  Router, Uhrzeit per NTP); antwortet das Netz nicht, startet der gewohnte Hotspot `<RUFZEICHEN>-BEACON`.
- **Dashboard in 12 Sprachen** (IT EN DE ES FR PT NL PL EL JA AR RU, Russisch ist neu), vier Reiter: BAKE ·
  FERNSTEUERUNG · STATION / PA · NETZ / SLOTS; die Seite liegt komprimiert (gzip) in der Firmware.
- **Neues Standard-Testbild** ausgelegt für 250 kS FEC 1/2 und mehr. Mit PDX Beacon Studio erstellte Testbilder tragen
  minimale SR und FEC im Namen, z. B. `IZ7PDX_SR_Min_500kS_FEC1-2.bin`.
- **Experimentell (eingebaut, noch nicht auf Sendung erprobt):** Fernsteuerung mit Subaudio-Tonpaaren (21 Kanäle,
  berechtigte Rufzeichen, QSY, [Befehle](docs/TELECONTROLLO_COMANDI.md)), PTT-Sequenzer mit 5 Relais für eine externe PA,
  Quarzkorrektur mit der Temperatur, **stummer Parrot** (hört nur und antwortet Stationen auf seiner Frequenz und SR),
  **GPS-Zeit** (NEO-6M an GPIO14), **synchronisierte 60-s-Slots** wie FT8/WSPR und ein **automatisches QSO** zwischen
  zwei Baken. Berichte sind willkommen.

| Empfangen mit DecSAT v1.17 — 500 kS QPSK 3/4, Es/N0 31 dB | microSD-Abfolge und WLAN-Upload im Dashboard |
|---|---|
| ![Testbild Pd4Pdx von der microSD, DecSAT](docs/img/v130_decsat_pd4pdx_500k34.jpg) | ![microSD-Bereich des Dashboards](docs/img/v130_microsd_playlist.jpg) |
| ![Halloween-Testbild von IQ7GC/B](docs/img/v130_decsat_halloween.jpg) | ![Drohnenvideo IZ7PDX/B, SR min 500 kS FEC 1/2](docs/img/v130_decsat_iz7pdx_drone.jpg) |

![Testbild IQ7GC/B, QPSK 4/5, empfangen mit DecSAT](docs/img/v130_decsat_iq7gc.jpg)

## Eigenschaften

- **DVB-S2 QPSK**, Symbolrate **125 / 250 / 333 / 500 / 1000 kS/s** (1000 kS nur mit Testbild), FEC 1/2 bis 9/10,
  normale Rahmen mit Piloten — empfangen mit **MER 23–27 dB** auf Portsdown 4 und Minitiouner (MER 25 bei 500 und
  1000 kS, v1.1.0). DVB-S2-Encoder nach ETSI EN 302 307-1 geschrieben und bitgenau geprüft (42/42 Testfälle).
- **2300–2450 MHz** direkt; **ZF-Ausgang für einen externen Mischer** (Transverter): Oszillator einstellen, die
  Endfrequenz erscheint in der Einblendung und im DVB-Dienstnamen; invertiertes Spektrum wird kompensiert.
- **Parrot-Modus** (neu in v1.2.0): in den Zykluspausen **hört die Bake auf ihrer eigenen Frequenz**, decodiert eine
  DVB-S2-Station (QPSK bis 500 kS) auf dem Chip, liest das Rufzeichen und **antwortet auf Sendung** mit QSO, MER, Reserve,
  HF-Pegel, SR, FEC, Ablage und der empfangenen Konstellation (oder dem Bild) — siehe die
  [Parrot-Anleitung](docs/PARROT_GUIDE.md).
- **Live-Kamera** (H.264 320x180, 16:9; horizontal / vertikal spiegelbar), Kamera als **Bild-im-Bild** auf dem Testbild,
  Standard-Testbild H.265, Testbild mit **Live-Daten**, **eigene Testbilder** (Foto vom Telefon oder am PC vorbereitetes
  Video) — Halloween inklusive.
- **Eigenständige Bake**: Zyklus Testbild / Kamera / Pause mit **Zyklusdiagramm** auf der Webseite, automatischer Start
  beim Einschalten, Ausgangspegel in dB, **Ampel-Status-LED** (grün = Empfang, gelb = Bereitschaft, rot blinkend = TX,
  schneller bei höherem Pegel; normal, minimal oder aus für Batterie-/Solarbetrieb), **STOP-Taste an GPIO0** (BOOT oder
  externer Taster nach GND).
- **Telemetrie-Einblendung** (optional): Chiptemperatur, Laufzeit und Zyklusnummer; Temperatur auch auf der Webseite und
  im seriellen Protokoll am Ende jedes Segments. **QTH-Locator** in der Einblendung und im DVB-Providernamen.
- **Einrichtung vom Telefon** in 12 Sprachen (IT, EN, DE, ES, FR, PT, NL, PL, EL, JA, AR, RU) bei gestoppter Sendung,
  über den Hotspot der Bake oder das Heimnetz; vollständiger serieller Befehlssatz.
- **Eigene Testbilder** mit [PDX Beacon Studio](https://github.com/Photoluis/PDX-Beacon-Studio) (Windows und Linux,
  12 Sprachen): Video oder Bild hineinziehen, minimale SR und FEC wählen, per WLAN auf die microSD laden.
- Auch für den **Seeed XIAO ESP32S3 Plus** (ohne Kamera, bis 40 kS) — danke an OK1CDJ.

## Installation

- **Aus dem Browser, ohne Installation:** https://photoluis.github.io/Esp32s3-cam-pdx-datv-beacon/ (Chrome / Edge)
- **Windows-Paket** mit `esptool.exe` und Doppelklick-Skripten: `…_Windows.zip` auf der
  [Release-Seite](https://github.com/Photoluis/Esp32s3-cam-pdx-datv-beacon/releases)
- Schritt-für-Schritt-Anleitung (Browser, Windows, Python, aus den Quellen): [docs/INSTALL.md](docs/INSTALL.md) (englisch) ·
  [italiano](docs/INSTALL_it.md)

Die Firmware ist mit ESP-IDF gebaut, nicht mit Arduino: zur Installation wird keine Arduino-IDE gebraucht.

## Dokumentation

- [Installationsanleitung](docs/INSTALL.md) (englisch)
- [Anleitung zum Parrot-Modus](docs/PARROT_GUIDE.md) (englisch): Zyklusdiagramm, LED, die Antwort, STOP-Taste an GPIO0
  ([italiano](docs/PARROT_GUIDE_it.md))
- [Das Projekt](docs/PROGETTO.md) (italienisch; [vollständiges PDF](docs/ESP32-S3-CAM_PDX_DATV_Beacon.pdf), auch offline)
- [Präsentation in 11 Sprachen](docs/presentazione/) mit einer Einladung zur Mitarbeit (Markdown + PDF)
- [Eigene Testbilder](docs/MONOSCOPIO.md) (italienisch) — einfacher mit [PDX Beacon Studio](https://github.com/Photoluis/PDX-Beacon-Studio)
- [Fernsteuerung](docs/TELECONTROLLO.md) und [ihre seriellen Befehle](docs/TELECONTROLLO_COMANDI.md) (italienisch, experimentell)
- [Neu in v1.3.0](docs/RELEASE_v1.3.0.md) · [PDF auf einer Seite](docs/ESP32-S3-CAM_PDX_DATV_Beacon_v1.3.0_news.pdf) (englisch)
- [MER-/Linearitätstest](docs/TEST_MER_20261030.md), 30.10.2026 (italienisch)

## Hardware

- ESP32-S3-N16R8-Platine (16 MB Flash, 8 MB PSRAM) mit Kamera OV3660, USB-C und serieller TTL-Schnittstelle, RGB-LED an
  GPIO48 (getestet: diymore ESP32-S3-CAM, Freenove-Layout).
- 13-cm-Antenne. **Für den Sendebetrieb ist ein Bandpassfilter am Ausgang Pflicht**: der DAC erzeugt Spiegelfrequenzen.
- **HF-Ausgang ab Werk auf der Leiterplattenantenne:** für den IPEX-Anschluss (nötig für Filter und Leistungsmessung)
  muss ein winziges 0402-Bauteil auf dem Modul versetzt werden — siehe [docs/ANTENNA_IPEX.md](docs/ANTENNA_IPEX.md).
- Ein DVB-S2-Empfänger (z. B. Minitiouner / Portsdown 4 oder eine PlutoSDR mit DecSAT).
- Optional: microSD-Karte (FAT32) im Steckplatz der Platine; GPS-Modul NEO-6M (TX → GPIO14) für die experimentellen Slots.
- **Nicht empfohlen:** eine am 15.11.2026 geprüfte Platine vom Typ DevKitC-1 hatte ≈ 28 ppm Frequenzfehler, hohe
  Chiptemperatur und wenig Leistung — siehe [docs/BOARD_NOT_RECOMMENDED.md](docs/BOARD_NOT_RECOMMENDED.md).

![Platine ESP32-S3-CAM N16R8 mit Kamera OV3660, USB-C-Anschlüssen COM (CH340) und OTG](docs/img/board_esp32s3_cam_n16r8.jpg)

**Warum der S3 und nicht der C3?** Der ESP32-C3 hat einen RISC-V-Kern, kein PSRAM und keine Kameraschnittstelle: er
kann Kamera, H.264-Encoder und DVB-S2-Codierer nicht gleichzeitig betreiben. Die Bake braucht den S3 (zwei Kerne, 8 MB
PSRAM, paralleler Kameraport); Firmware und Peripherie sind verschieden, der C3 ist kein direkter Ersatz.

![Vergleich ESP32-C3 und ESP32-S3](docs/img/esp32_c3_vs_s3.png)

## Bauen und flashen

Firmware (ESP-IDF 6.1):
```
cd firmware
idf.py set-target esp32s3
idf.py -p COM3 flash
```
Standard-Testbild und PiP-Hintergrund (PC: Python 3 mit numpy und Pillow, ffmpeg mit libx265):
```
cd tools
python make_es.py -o out/mono_es.bin
python make_bg.py -o out/bg_std.bin
python -m esptool --port COM3 write-flash 0x810000 out/mono_es.bin 0xC10000 out/bg_std.bin
```
Wichtigste serielle Befehle (115200 Baud): `INFO`, `CONFIG`, `SET <Schlüssel> <Wert>`, `SAVE`, `BEACON`, `ESPLAY`,
`MEDIA`, `LEDTEST`, `PARROT`; die vollständige Liste steht am Anfang von `firmware/main/main.c`. Webseite: WLAN
`<RUFZEICHEN>-BEACON`, http://192.168.4.1.

## Mitmachen

Empfangsberichte, Fehlermeldungen, Verbesserungswünsche und Korrekturen der Übersetzungen sind sehr willkommen: ein
*Issue* oder eine *Discussion* eröffnen oder an **iz7pdx@gmail.com** schreiben.

## Rechtlicher Hinweis

Die Platine sendet nur zwischen 2300 und 2450 MHz. **Nur mit gültiger Amateurfunklizenz verwenden, auf den Frequenzen
und mit der Leistung, die Lizenz und Bandplan erlauben**, immer mit einem geeigneten Filter am Ausgang (und nach dem
Mischer bei Transverterbetrieb).

## Danksagungen

- DVB-S2: ETSI EN 302 307-1 V1.4.1. LDPC-Tabellen aus der Norm entnommen und geprüft (`tools/dvbs2/etsi_tables.py`).
- Espressif-Komponenten: ESP-IDF, esp32-camera, esp_h264 (Apache 2.0; esp_h264 enthält OpenH264, BSD, und tinyh264).
- Parrot-Empfangsweg: die „Dump“-Aufzeichnung des ESP32-S3-Funkteils, wie von eSpDR / esp32-sdr-trx (0BSD) beschrieben;
  der DVB-S2-Empfänger (Erkennung, Takt, PL-Header, LDPC, TS, SDT) ist eigener Code.

## Lizenz

GPL-3.0 — siehe [LICENSE](LICENSE). © 2026 Luigi D'Arcangelo IZ7PDX — iz7pdx@gmail.com
