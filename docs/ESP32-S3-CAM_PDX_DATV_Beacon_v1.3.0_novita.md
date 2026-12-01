# ESP32-S3-CAM_PDX DATV Beacon v1.3.0 e PDX Beacon Studio 0.2.0

**Le novità in breve — 1 dicembre 2026 — IZ7PDX**

Beacon DVB-S2 per radioamatori su una sola scheda ESP32-S3 con camera: il trasmettitore Wi-Fi del chip fa da
modulatore I/Q, tutto il resto (video, MPEG-TS, DVB-S2, QPSK) è calcolato sull'ESP. Firmware e programma per PC sono
liberi (GPL-3.0).

![Ricezione con DecSAT v1.17: 500 kS QPSK 3/4, Es/N0 31 dB, 0 errori CRC](img/v130_decsat_pd4pdx_500k34.jpg)

## Beacon v1.3.0 — Full Release

- **Scaletta sulla microSD:** fino a 8 monoscopi `.bin` (4 MB l'uno) trasmessi a rotazione, uno per ciclo. Si caricano
  via Wi-Fi dal telefono o dal PC; un file che non sta nel flusso viene saltato e il ciclo continua.
- **Video fluido su ogni ricevitore:** multiplexer TS rifatto (tabelle più rade, audio raggruppato, controllo sul conto
  vero dei pacchetti). Spariscono i blocchi di ~2 s sui ricevitori dal vivo come DecSAT, Portsdown e MiniTiouner.
- **Wi-Fi di casa:** a TX ferma il beacon entra nella rete fissa (ora da Internet); senza rete torna l'hotspot.
- **Dashboard in 12 lingue** (IT EN DE ES FR PT NL PL EL JA AR RU), compressa nel firmware.
- **Nuovo monoscopio standard** adatto da 250 kS FEC 1/2 in su; variante per **Seeed XIAO ESP32S3 Plus** (di OK1CDJ).
- **Sperimentali** (presenti, da provare in aria): telecontrollo a toni sub-audio, sequencer PTT a 5 relè per un PA,
  correzione del quarzo, Parrot Muto, ora da GPS NEO-6M, slot sincronizzati da 60 s come FT8/WSPR, QSO automatico tra
  beacon.

## PDX Beacon Studio 0.2.0 (Windows e Linux)

- Trascini un video o una foto, scegli SR minimo e FEC, il programma crea il monoscopio `.bin` già dimensionato per il
  firmware v1.3.0 e lo **carica sulla microSD via Wi-Fi**.
- Il nome del file dice con cosa trasmetterlo: `IZ7PDX_SR_Min_500kS_FEC1-2.bin`.
- Campo libero in sovrimpressione «Frequenza/SR/FEC ecc.», anteprima del `.bin` in MP4, scheda Telecontrollo.
- **Interfaccia in 12 lingue** (EN IT DE FR ES PT NL PL CS RU JA ZH).

| Scaletta microSD nella dashboard | Ricezione di un monoscopio dalla microSD |
|---|---|
| ![Sezione microSD](img/v130_microsd_playlist.jpg) | ![IZ7PDX/B, SR min 500 kS FEC 1/2](img/v130_decsat_iz7pdx_drone.jpg) |

## Dove trovarli

- Beacon: https://github.com/Photoluis/Esp32s3-cam-pdx-datv-beacon — installazione dal browser:
  https://photoluis.github.io/Esp32s3-cam-pdx-datv-beacon/
- Studio: https://github.com/Photoluis/PDX-Beacon-Studio
- Contatto: iz7pdx@gmail.com — segnalazioni, prove in aria e traduzioni sono benvenute.

*Solo radioamatori con licenza, sulle frequenze e con la potenza consentite, sempre con un filtro in uscita.*
