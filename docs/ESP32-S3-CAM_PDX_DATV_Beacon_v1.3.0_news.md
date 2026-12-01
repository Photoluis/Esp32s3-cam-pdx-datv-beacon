# ESP32-S3-CAM_PDX DATV Beacon v1.3.0 and PDX Beacon Studio 0.2.0

**What's new in short — 1 December 2026 — IZ7PDX**

A DVB-S2 amateur television beacon on a single ESP32-S3 camera board: the chip's Wi-Fi transmitter works as an I/Q
modulator, everything else (video, MPEG-TS, DVB-S2, QPSK) is computed on the ESP. Firmware and PC program are free
software (GPL-3.0).

![Received with DecSAT v1.17: 500 kS QPSK 3/4, Es/N0 31 dB, 0 CRC errors](img/v130_decsat_pd4pdx_500k34.jpg)

## Beacon v1.3.0 — Full Release

- **microSD playlist:** up to 8 `.bin` test cards (4 MB each) transmitted in rotation, one per cycle. Upload them over
  Wi-Fi from your phone or PC; a file that does not fit the stream is skipped and the cycle goes on.
- **Smooth video on every receiver:** rebuilt TS multiplexer (fewer tables, grouped audio, check on the real packet
  budget). The ~2 s freezes on live receivers such as DecSAT, Portsdown and MiniTiouner are gone.
- **Home Wi-Fi:** while not transmitting the beacon joins your network (time from the Internet); without it the
  hotspot comes back.
- **Dashboard in 12 languages** (IT EN DE ES FR PT NL PL EL JA AR RU), compressed in the firmware.
- **New standard test card** fit for 250 kS FEC 1/2 and up; build for the **Seeed XIAO ESP32S3 Plus** (by OK1CDJ).
- **Experimental** (built in, to be tested on the air): remote control with sub-audio tones, 5-relay PTT sequencer for a
  PA, crystal correction, Silent Parrot, NEO-6M GPS time, 60 s synchronised slots like FT8/WSPR, automatic QSO between
  beacons.

## PDX Beacon Studio 0.2.0 (Windows and Linux)

- Drop a video or a picture, choose minimum SR and FEC: the program makes the `.bin` test card already sized for the
  v1.3.0 firmware and **uploads it to the microSD over Wi-Fi**.
- The file name tells you how to transmit it: `IZ7PDX_SR_Min_500kS_FEC1-2.bin`.
- Free overlay field "Frequency/SR/FEC etc.", MP4 preview of the `.bin`, Telecontrol tab.
- **Interface in 12 languages** (EN IT DE FR ES PT NL PL CS RU JA ZH).

| microSD playlist in the dashboard | A test card from the microSD on the air |
|---|---|
| ![microSD section](img/v130_microsd_playlist.jpg) | ![IZ7PDX/B, SR min 500 kS FEC 1/2](img/v130_decsat_iz7pdx_drone.jpg) |

## Where to get them

- Beacon: https://github.com/Photoluis/Esp32s3-cam-pdx-datv-beacon — install from the browser:
  https://photoluis.github.io/Esp32s3-cam-pdx-datv-beacon/
- Studio: https://github.com/Photoluis/PDX-Beacon-Studio
- Contact: iz7pdx@gmail.com — reports, on-air tests and translations are welcome.

*Licensed radio amateurs only, on the frequencies and at the power allowed by your licence, always with an output filter.*
