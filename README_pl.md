# ESP32-S3-CAM_PDX DATV Beacon

*[English](README.md) · [Italiano](README_it.md) · [Deutsch](README_de.md) · [Español](README_es.md) · [Français](README_fr.md) · [Português](README_pt.md) · [Nederlands](README_nl.md) · Polski · [Ελληνικά](README_el.md) · [日本語](README_ja.md) · [العربية](README_ar.md) · [Русский](README_ru.md)*

Samodzielna radiolatarnia telewizji amatorskiej **DVB-S2** na pasmo 13 cm (2300–2450 MHz) — a przez zewnętrzny mieszacz
na dowolne inne pasmo — zbudowana na jednej **płytce ESP32-S3 z kamerą**. Nadajnik Wi-Fi układu pracuje jako modulator
I/Q; obraz, multipleksowanie MPEG-TS, kodowanie DVB-S2 (BCH, LDPC, ramki PL) i QPSK z filtrem RRC są liczone w całości
na ESP32-S3. Nie potrzeba SDR, komputera ani Raspberry Pi.

![Odbiór na Portsdown 4 i Minitiouner, MER 26 dB](docs/img/test_mer_20261030/05_m9.6dB_MER26.0.jpg)

## Nowości w v1.3.0 — Full Release

- **Lista na karcie microSD:** do 8 plansz testowych (`.bin`, każda do 4 MB) na karcie microSD płytki, nadawanych po
  kolei, po jednej na cykl. Wgrywa się je **przez Wi-Fi** z panelu albo z
  [PDX Beacon Studio](https://github.com/Photoluis/PDX-Beacon-Studio), lub kopiuje czytnikiem kart do folderu `beacon`.
  Plik, który nie mieści się w strumieniu transportowym, jest pomijany (z powodem w dzienniku szeregowym), a cykl trwa
  dalej.
- **Płynny obraz w każdym odbiorniku:** multiplekser TS płytki został przebudowany (PAT/PMT co 0,25 s, PCR co 80 ms,
  do 8 ramek AAC na PES, kontrola rzeczywistego budżetu pakietów). Wcześniej plansza bliska pojemności TS docierała za
  późno i dekodery na żywo (DecSAT, Portsdown, MiniTiouner) zatrzymywały się na ~2 s; czas strumienia płynie teraz także
  przez restarty między cyklami (zsynchronizowany odbiornik nie widzi już cofnięcia zegara).
- **Klient Wi-Fi:** w konfiguracji i w przerwach cyklu radiolatarnia łączy się z siecią domową (adres z routera, czas
  przez NTP); jeśli sieć nie odpowiada, startuje zwykły hotspot `<ZNAK>-BEACON`.
- **Panel w 12 językach** (IT EN DE ES FR PT NL PL EL JA AR RU, rosyjski jest nowy), cztery karty: RADIOLATARNIA ·
  ZDALNE STEROWANIE · STACJA / PA · SIEĆ / SLOTY; strona jest zapisana w firmware w postaci skompresowanej (gzip).
- **Nowa standardowa plansza testowa** dla 250 kS FEC 1/2 i wyżej. Plansze z PDX Beacon Studio mają w nazwie minimalne
  SR i FEC, np. `IZ7PDX_SR_Min_500kS_FEC1-2.bin`.
- **Eksperymentalne (wbudowane, jeszcze nie testowane w eterze):** zdalne sterowanie parami tonów podakustycznych
  (21 kanałów, uprawnione znaki, QSY, [polecenia](docs/TELECONTROLLO_COMANDI.md)), sekwencer PTT z 5 przekaźnikami dla
  zewnętrznego PA, korekcja kwarcu z temperaturą, **cichy Parrot** (tylko słucha i odpowiada stacjom na swojej
  częstotliwości i SR), **czas z GPS** (NEO-6M na GPIO14), **zsynchronizowane sloty 60 s** jak FT8/WSPR oraz
  **automatyczne QSO** między dwiema radiolatarniami. Raporty są mile widziane.

| Odbiór w DecSAT v1.17 — 500 kS QPSK 3/4, Es/N0 31 dB | Lista microSD i wgrywanie przez Wi-Fi w panelu |
|---|---|
| ![Plansza Pd4Pdx z microSD, DecSAT](docs/img/v130_decsat_pd4pdx_500k34.jpg) | ![Sekcja microSD panelu](docs/img/v130_microsd_playlist.jpg) |
| ![Plansza Halloween nadawana przez IQ7GC/B](docs/img/v130_decsat_halloween.jpg) | ![Film z drona IZ7PDX/B, SR min 500 kS FEC 1/2](docs/img/v130_decsat_iz7pdx_drone.jpg) |

![Plansza IQ7GC/B, QPSK 4/5, odbiór w DecSAT](docs/img/v130_decsat_iq7gc.jpg)

## Cechy

- **DVB-S2 QPSK**, symbol rate **125 / 250 / 333 / 500 / 1000 kS/s** (1000 kS tylko z planszą), FEC od 1/2 do 9/10,
  ramki normalne z pilotami — odbiór z **MER 23–27 dB** na Portsdown 4 i Minitiouner (MER 25 przy 500 i 1000 kS,
  v1.1.0). Koder DVB-S2 napisany według ETSI EN 302 307-1 i sprawdzony bit po bicie (42/42 przypadki).
- **2300–2450 MHz** bezpośrednio; **wyjście p.cz. dla zewnętrznego mieszacza** (transwerter): ustawia się generator i
  częstotliwość końcowa pojawia się w napisach i w nazwie usługi DVB; odwrócone widmo jest kompensowane.
- **Tryb Parrot** (nowość w v1.2.0): w przerwach cyklu radiolatarnia **słucha na własnej częstotliwości**, dekoduje stację
  DVB-S2 (QPSK do 500 kS) w układzie, odczytuje znak i **odpowiada w eterze** z QSO, MER, zapasem, poziomem RF, SR, FEC,
  odchyłką i odebraną konstelacją (lub obrazem) — zobacz [przewodnik Parrot](docs/PARROT_GUIDE.md).
- **Kamera na żywo** (H.264 320x180, 16:9; odbicie poziome / pionowe), kamera jako **obraz w obrazie** na planszy,
  standardowa plansza H.265, plansza z **danymi na żywo**, **własne plansze** (zdjęcie z telefonu lub film przygotowany
  na komputerze) — w zestawie plansza halloweenowa.
- **Samodzielna radiolatarnia**: cykl plansza / kamera / przerwa ze **schematem cyklu** na stronie www, automatyczny start
  po włączeniu, poziom wyjścia w dB, **dioda stanu jak sygnalizator** (zielony = odbiór, żółty = czuwanie, czerwony
  migający = TX, szybciej przy wyższym poziomie; normalna, minimalna lub wyłączona przy zasilaniu z baterii/słońca),
  **przycisk STOP na GPIO0** (BOOT lub zewnętrzny przycisk do GND).
- **Telemetria w obrazie** (opcja): temperatura układu, czas pracy i numer cyklu; temperatura także na stronie www i w
  dzienniku szeregowym na końcu każdego segmentu. **Lokator QTH** w napisach i w nazwie dostawcy DVB.
- **Konfiguracja z telefonu** w 12 językach (IT, EN, DE, ES, FR, PT, NL, PL, EL, JA, AR, RU), gdy nic nie jest nadawane,
  przez hotspot radiolatarni lub sieć domową; pełny zestaw poleceń szeregowych.
- **Własne plansze** w [PDX Beacon Studio](https://github.com/Photoluis/PDX-Beacon-Studio) (Windows i Linux, 12 języków):
  przeciągnij film lub obraz, wybierz minimalne SR i FEC, wgraj na microSD przez Wi-Fi.
- Także dla **Seeed XIAO ESP32S3 Plus** (bez kamery, do 40 kS) — podziękowania dla OK1CDJ.

## Instalacja

- **Z przeglądarki, bez instalowania:** https://photoluis.github.io/Esp32s3-cam-pdx-datv-beacon/ (Chrome / Edge)
- **Pakiet dla Windows** z `esptool.exe` i skryptami uruchamianymi dwuklikiem: `…_Windows.zip` na
  [stronie wydań](https://github.com/Photoluis/Esp32s3-cam-pdx-datv-beacon/releases)
- Przewodnik krok po kroku (przeglądarka, Windows, Python, kompilacja): [docs/INSTALL.md](docs/INSTALL.md) (angielski) ·
  [italiano](docs/INSTALL_it.md)

Firmware jest budowany w ESP-IDF, nie w Arduino: do instalacji nie jest potrzebne Arduino IDE.

## Dokumentacja

- [Przewodnik instalacji](docs/INSTALL.md) (angielski)
- [Przewodnik trybu Parrot](docs/PARROT_GUIDE.md) (angielski): schemat cyklu, dioda, odpowiedź, przycisk STOP na GPIO0
  ([italiano](docs/PARROT_GUIDE_it.md))
- [Projekt](docs/PROGETTO.md) (włoski; [pełny PDF](docs/ESP32-S3-CAM_PDX_DATV_Beacon.pdf), także offline)
- [Prezentacja w 11 językach](docs/presentazione/) z zaproszeniem do współpracy (Markdown + PDF)
- [Własne plansze](docs/MONOSCOPIO.md) (włoski) — łatwiej z [PDX Beacon Studio](https://github.com/Photoluis/PDX-Beacon-Studio)
- [Zdalne sterowanie](docs/TELECONTROLLO.md) i [jego polecenia szeregowe](docs/TELECONTROLLO_COMANDI.md) (włoski, eksperymentalne)
- [Nowości w v1.3.0](docs/RELEASE_v1.3.0.md) · [PDF na jedną stronę](docs/ESP32-S3-CAM_PDX_DATV_Beacon_v1.3.0_news.pdf) (angielski)
- [Test MER / liniowości](docs/TEST_MER_20261030.md), 30.10.2026 (włoski)

## Sprzęt

- Płytka ESP32-S3 N16R8 (16 MB flash, 8 MB PSRAM) z kamerą OV3660, USB-C i portem szeregowym TTL, dioda RGB na GPIO48
  (sprawdzona: diymore ESP32-S3-CAM, układ Freenove).
- Antena na 13 cm. **Do nadawania obowiązkowy jest filtr pasmowy na wyjściu**: przetwornik DAC wytwarza produkty
  lustrzane.
- **Wyjście RF fabrycznie na antenie drukowanej:** aby użyć złącza IPEX (potrzebnego dla filtra i pomiarów mocy), trzeba
  przełożyć malutki element 0402 na module — zobacz [docs/ANTENNA_IPEX.md](docs/ANTENNA_IPEX.md).
- Odbiornik DVB-S2 (np. Minitiouner / Portsdown 4 albo PlutoSDR z DecSAT).
- Opcjonalnie: karta microSD (FAT32) w gnieździe płytki; moduł GPS NEO-6M (TX → GPIO14) do eksperymentalnych slotów.
- **Niezalecana:** płytka typu DevKitC-1 sprawdzona 15.11.2026 miała błąd częstotliwości ≈ 28 ppm, gorący układ i małą
  moc — zobacz [docs/BOARD_NOT_RECOMMENDED.md](docs/BOARD_NOT_RECOMMENDED.md).

![Płytka ESP32-S3-CAM N16R8 z kamerą OV3660, porty USB-C COM (CH340) i OTG](docs/img/board_esp32s3_cam_n16r8.jpg)

**Dlaczego S3, a nie C3?** ESP32-C3 ma jeden rdzeń RISC-V, nie ma PSRAM ani interfejsu kamery: nie obsłuży naraz kamery,
kodera H.264 i kodera DVB-S2. Radiolatarnia potrzebuje S3 (dwa rdzenie, 8 MB PSRAM, równoległy port kamery); firmware i
peryferia są inne, więc C3 nie jest bezpośrednim zamiennikiem.

![Porównanie ESP32-C3 i ESP32-S3](docs/img/esp32_c3_vs_s3.png)

## Kompilacja i wgrywanie

Firmware (ESP-IDF 6.1):
```
cd firmware
idf.py set-target esp32s3
idf.py -p COM3 flash
```
Standardowa plansza i tło PiP (komputer: Python 3 z numpy i Pillow, ffmpeg z libx265):
```
cd tools
python make_es.py -o out/mono_es.bin
python make_bg.py -o out/bg_std.bin
python -m esptool --port COM3 write-flash 0x810000 out/mono_es.bin 0xC10000 out/bg_std.bin
```
Główne polecenia szeregowe (115200 bodów): `INFO`, `CONFIG`, `SET <klucz> <wartość>`, `SAVE`, `BEACON`, `ESPLAY`,
`MEDIA`, `LEDTEST`, `PARROT`; pełna lista jest na początku `firmware/main/main.c`. Strona www: sieć Wi-Fi
`<ZNAK>-BEACON`, http://192.168.4.1.

## Współpraca

Raporty odbioru, zgłoszenia błędów, propozycje ulepszeń i poprawki tłumaczeń są bardzo mile widziane: otwórz *Issue* lub
*Discussion* albo napisz na **iz7pdx@gmail.com**.

## Informacja prawna

Płytka nadaje tylko między 2300 a 2450 MHz. **Używaj jej wyłącznie z ważnym pozwoleniem krótkofalarskim, na
częstotliwościach i z mocą dozwolonymi przez pozwolenie i plan pasma**, zawsze z odpowiednim filtrem na wyjściu (i za
mieszaczem przy pracy z transwerterem).

## Podziękowania

- DVB-S2: ETSI EN 302 307-1 V1.4.1. Tablice LDPC wyodrębnione z normy i sprawdzone (`tools/dvbs2/etsi_tables.py`).
- Komponenty Espressif: ESP-IDF, esp32-camera, esp_h264 (Apache 2.0; esp_h264 zawiera OpenH264, BSD, i tinyh264).
- Tor odbiorczy Parrot: mechanizm przechwytywania „dump” radia ESP32-S3 opisany przez eSpDR / esp32-sdr-trx (0BSD);
  odbiornik DVB-S2 (wykrywanie, synchronizacja, nagłówek PL, LDPC, TS, SDT) to własny kod.

## Licencja

GPL-3.0 — zobacz [LICENSE](LICENSE). © 2026 Luigi D'Arcangelo IZ7PDX — iz7pdx@gmail.com
