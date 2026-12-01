# ESP32-S3-CAM_PDX DATV Beacon

*[English](README.md) · [Italiano](README_it.md) · [Deutsch](README_de.md) · Español · [Français](README_fr.md) · [Português](README_pt.md) · [Nederlands](README_nl.md) · [Polski](README_pl.md) · [Ελληνικά](README_el.md) · [日本語](README_ja.md) · [العربية](README_ar.md) · [Русский](README_ru.md)*

Baliza autónoma de televisión de aficionados **DVB-S2** para la banda de 13 cm (2300–2450 MHz) — y, con un mezclador
externo, para cualquier otra banda — construida sobre una sola **placa ESP32-S3 con cámara**. El transmisor Wi-Fi del
chip se usa como modulador I/Q; el vídeo, el multiplexado MPEG-TS, la codificación DVB-S2 (BCH, LDPC, tramas PL) y la
QPSK con filtro RRC se calculan en el propio ESP32-S3. No hace falta SDR, PC ni Raspberry Pi.

![Recibida con Portsdown 4 y Minitiouner, MER 26 dB](docs/img/test_mer_20261030/05_m9.6dB_MER26.0.jpg)

## Novedades de la v1.3.0 — Full Release

- **Lista en la microSD:** hasta 8 cartas de ajuste (`.bin`, hasta 4 MB cada una) en la microSD de la placa,
  transmitidas por turnos, una por ciclo. Se cargan **por Wi-Fi** desde el panel o desde
  [PDX Beacon Studio](https://github.com/Photoluis/PDX-Beacon-Studio), o se copian en la carpeta `beacon` con un lector
  de tarjetas. Un archivo que no cabe en el flujo de transporte se omite (con el motivo en el registro serie) y el ciclo
  continúa.
- **Vídeo fluido en todos los receptores:** se ha rehecho el multiplexor TS de la placa (PAT/PMT cada 0,25 s, PCR cada
  80 ms, hasta 8 tramas AAC por PES, control del presupuesto real de paquetes). Antes, una carta cercana a la capacidad
  del TS llegaba tarde y los decodificadores en directo (DecSAT, Portsdown, MiniTiouner) se congelaban ~2 s; ahora el
  tiempo del flujo continúa también a través de los reinicios entre ciclos (un receptor enganchado ya no ve el reloj
  retroceder).
- **Wi-Fi cliente:** en configuración y en las pausas del ciclo la baliza se une a la red de casa (dirección del router,
  hora por NTP); si la red no responde arranca el punto de acceso habitual `<INDICATIVO>-BEACON`.
- **Panel en 12 idiomas** (IT EN DE ES FR PT NL PL EL JA AR RU, el ruso es nuevo), cuatro pestañas: BALIZA · TELECONTROL ·
  ESTACIÓN / PA · RED / SLOTS; la página va comprimida (gzip) dentro del firmware.
- **Nueva carta de ajuste estándar** pensada para 250 kS FEC 1/2 o más. Las cartas hechas con PDX Beacon Studio llevan
  en el nombre el SR y el FEC mínimos, p. ej. `IZ7PDX_SR_Min_500kS_FEC1-2.bin`.
- **Experimental (incluido, aún sin probar en el aire):** telecontrol con pares de tonos subaudio (21 canales,
  indicativos autorizados, QSY, [comandos](docs/TELECONTROLLO_COMANDI.md)), secuenciador PTT de 5 relés para un PA
  externo, corrección del cristal con la temperatura, **Parrot mudo** (solo escucha y responde a quien transmite en su
  frecuencia y SR), **hora por GPS** (NEO-6M en GPIO14), **slots sincronizados de 60 s** como FT8/WSPR y un **QSO
  automático** entre dos balizas. Los informes son bienvenidos.

| Recibida con DecSAT v1.17 — 500 kS QPSK 3/4, Es/N0 31 dB | Lista microSD y carga por Wi-Fi en el panel |
|---|---|
| ![Carta Pd4Pdx desde la microSD, DecSAT](docs/img/v130_decsat_pd4pdx_500k34.jpg) | ![Sección microSD del panel](docs/img/v130_microsd_playlist.jpg) |
| ![Carta de Halloween transmitida por IQ7GC/B](docs/img/v130_decsat_halloween.jpg) | ![Vídeo de dron IZ7PDX/B, SR mín. 500 kS FEC 1/2](docs/img/v130_decsat_iz7pdx_drone.jpg) |

![Carta IQ7GC/B, QPSK 4/5, recibida con DecSAT](docs/img/v130_decsat_iq7gc.jpg)

## Características

- **DVB-S2 QPSK**, symbol rate **125 / 250 / 333 / 500 / 1000 kS/s** (1000 kS solo con la carta de ajuste), FEC 1/2 a
  9/10, tramas normales con pilotos — recibida con **MER 23–27 dB** en Portsdown 4 y Minitiouner (MER 25 a 500 y
  1000 kS, v1.1.0). Codificador DVB-S2 escrito a partir de ETSI EN 302 307-1 y verificado bit a bit (42/42 casos).
- **2300–2450 MHz** directamente; **salida de FI para un mezclador externo** (transverter): se ajusta el oscilador local
  y la frecuencia final aparece en la sobreimpresión y en el nombre del servicio DVB; el espectro invertido se compensa.
- **Modo Parrot** (nuevo en v1.2.0): en las pausas del ciclo la baliza **escucha en su propia frecuencia**, decodifica
  una estación DVB-S2 (QPSK hasta 500 kS) en el chip, lee su indicativo y **responde en el aire** con QSO, MER, margen,
  nivel RF, SR, FEC, desvío y la constelación recibida (o la imagen) — ver la [guía del Parrot](docs/PARROT_GUIDE.md).
- **Cámara en directo** (H.264 320x180, 16:9; volteo horizontal / vertical), cámara en **imagen sobre imagen** sobre la
  carta, carta estándar H.265, carta con **datos en directo**, **cartas personalizadas** (una foto del móvil o un vídeo
  preparado en el PC) — incluida la de Halloween.
- **Baliza autónoma**: ciclo carta / cámara / pausa con **esquema del ciclo** en la página web, arranque automático al
  encender, nivel de salida en dB, **LED de estado tipo semáforo** (verde = recepción, amarillo = espera, rojo
  intermitente = TX, más rápido a más nivel; normal, mínimo o apagado para batería/solar), **botón STOP en GPIO0** (BOOT
  o un pulsador externo a GND).
- **Telemetría sobreimpresa** (opcional): temperatura del chip, tiempo encendido y número de ciclo; la temperatura también
  en la página web y en el registro serie al final de cada segmento. **Localizador QTH** en la sobreimpresión y en el
  nombre del proveedor DVB.
- **Configuración desde el móvil** en 12 idiomas (IT, EN, DE, ES, FR, PT, NL, PL, EL, JA, AR, RU) sin transmitir, en el
  punto de acceso de la baliza o en la red de casa; juego completo de comandos serie.
- **Cartas personalizadas** con [PDX Beacon Studio](https://github.com/Photoluis/PDX-Beacon-Studio) (Windows y Linux,
  12 idiomas): arrastrar un vídeo o una imagen, elegir el SR y el FEC mínimos, cargar en la microSD por Wi-Fi.
- También para la **Seeed XIAO ESP32S3 Plus** (sin cámara, hasta 40 kS) — gracias a OK1CDJ.

## Instalación

- **Desde el navegador, sin instalar nada:** https://photoluis.github.io/Esp32s3-cam-pdx-datv-beacon/ (Chrome / Edge)
- **Paquete Windows** con `esptool.exe` y scripts de doble clic: `…_Windows.zip` en la
  [página de releases](https://github.com/Photoluis/Esp32s3-cam-pdx-datv-beacon/releases)
- Guía paso a paso (navegador, Windows, Python, compilación): [docs/INSTALL.md](docs/INSTALL.md) (inglés) ·
  [italiano](docs/INSTALL_it.md)

El firmware se compila con ESP-IDF, no con Arduino: para instalarlo no hace falta el IDE de Arduino.

## Documentación

- [Guía de instalación](docs/INSTALL.md) (inglés)
- [Guía del modo Parrot](docs/PARROT_GUIDE.md) (inglés): esquema del ciclo, LED, la respuesta, botón STOP en GPIO0
  ([italiano](docs/PARROT_GUIDE_it.md))
- [El proyecto](docs/PROGETTO.md) (italiano; [PDF completo](docs/ESP32-S3-CAM_PDX_DATV_Beacon.pdf), también sin conexión)
- [Presentación en 11 idiomas](docs/presentazione/) con una invitación a colaborar (Markdown + PDF)
- [Cartas personalizadas](docs/MONOSCOPIO.md) (italiano) — más fácil con [PDX Beacon Studio](https://github.com/Photoluis/PDX-Beacon-Studio)
- [Telecontrol](docs/TELECONTROLLO.md) y [sus comandos serie](docs/TELECONTROLLO_COMANDI.md) (italiano, experimental)
- [Novedades de la v1.3.0](docs/RELEASE_v1.3.0.md) · [PDF de una página](docs/ESP32-S3-CAM_PDX_DATV_Beacon_v1.3.0_news.pdf) (inglés)
- [Prueba de MER / linealidad](docs/TEST_MER_20261030.md), 30/10/2026 (italiano)

## Hardware

- Placa ESP32-S3 N16R8 (16 MB de flash, 8 MB de PSRAM) con cámara OV3660, USB-C y serie TTL, LED RGB en GPIO48
  (probada: diymore ESP32-S3-CAM, disposición Freenove).
- Antena de 13 cm. **Para salir al aire es obligatorio un filtro paso banda** en la salida: el DAC genera imágenes.
- **Salida RF de fábrica en la antena impresa:** para usar el conector IPEX (necesario para el filtro y para medir
  potencia) hay que mover un diminuto componente 0402 del módulo — ver [docs/ANTENNA_IPEX.md](docs/ANTENNA_IPEX.md).
- Un receptor DVB-S2 (p. ej. Minitiouner / Portsdown 4, o una PlutoSDR con DecSAT).
- Opcional: tarjeta microSD (FAT32) en la ranura de la placa; módulo GPS NEO-6M (TX → GPIO14) para los slots
  experimentales.
- **No recomendada:** una placa tipo DevKitC-1 probada el 15/11/2026 tenía un error de frecuencia de ≈ 28 ppm, chip muy
  caliente y poca potencia — ver [docs/BOARD_NOT_RECOMMENDED.md](docs/BOARD_NOT_RECOMMENDED.md).

![Placa ESP32-S3-CAM N16R8 con cámara OV3660, puertos USB-C COM (CH340) y OTG](docs/img/board_esp32s3_cam_n16r8.jpg)

**¿Por qué el S3 y no el C3?** El ESP32-C3 tiene un núcleo RISC-V, sin PSRAM ni interfaz de cámara: no puede mover a la
vez la cámara, el codificador H.264 y el codificador DVB-S2. La baliza necesita el S3 (dos núcleos, 8 MB de PSRAM,
puerto de cámara paralelo); firmware y periféricos son distintos, así que el C3 no es un sustituto directo.

![Comparación ESP32-C3 y ESP32-S3](docs/img/esp32_c3_vs_s3.png)

## Compilar y grabar

Firmware (ESP-IDF 6.1):
```
cd firmware
idf.py set-target esp32s3
idf.py -p COM3 flash
```
Carta estándar y fondo PiP (PC: Python 3 con numpy y Pillow, ffmpeg con libx265):
```
cd tools
python make_es.py -o out/mono_es.bin
python make_bg.py -o out/bg_std.bin
python -m esptool --port COM3 write-flash 0x810000 out/mono_es.bin 0xC10000 out/bg_std.bin
```
Comandos serie principales (115200 baudios): `INFO`, `CONFIG`, `SET <clave> <valor>`, `SAVE`, `BEACON`, `ESPLAY`,
`MEDIA`, `LEDTEST`, `PARROT`; la lista completa está al principio de `firmware/main/main.c`. Página web: red Wi-Fi
`<INDICATIVO>-BEACON`, http://192.168.4.1.

## Colaborar

Los informes de recepción, de errores, las peticiones de mejora y las revisiones de las traducciones son muy bienvenidos:
abra un *Issue* o una *Discussion*, o escriba a **iz7pdx@gmail.com**.

## Aviso legal

La placa solo transmite entre 2300 y 2450 MHz. **Úsela solo con una licencia de radioaficionado válida, en las
frecuencias y con la potencia que permiten su licencia y el plan de bandas**, siempre con un filtro adecuado en la
salida (y después del mezclador si usa un transverter).

## Créditos

- DVB-S2: ETSI EN 302 307-1 V1.4.1. Tablas LDPC extraídas de la norma y verificadas (`tools/dvbs2/etsi_tables.py`).
- Componentes de Espressif: ESP-IDF, esp32-camera, esp_h264 (Apache 2.0; esp_h264 contiene OpenH264, BSD, y tinyh264).
- Recepción del Parrot: el motor de captura «dump» de la radio del ESP32-S3 documentado por eSpDR / esp32-sdr-trx (0BSD);
  el receptor DVB-S2 (detección, sincronismo, cabecera PL, LDPC, TS, SDT) es código propio.

## Licencia

GPL-3.0 — ver [LICENSE](LICENSE). © 2026 Luigi D'Arcangelo IZ7PDX — iz7pdx@gmail.com
