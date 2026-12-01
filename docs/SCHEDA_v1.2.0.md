# ESP32-S3-CAM_PDX DATV Beacon — scheda tecnica v1.2.0

Beacon televisivo amatoriale **DVB-S2** autonomo per la banda dei 13 cm (2300–2450 MHz), e con un mixer esterno per
qualsiasi altra banda, realizzato con **una sola scheda ESP32-S3 con camera**. Il trasmettitore Wi-Fi del chip viene
usato come modulatore I/Q; video, multiplexer MPEG-TS, codifica DVB-S2 (BCH, LDPC, framing) e modulazione QPSK con
filtro RRC sono calcolati sull'ESP32-S3 stesso. Dalla v1.2.0 la stessa radio fa anche da **ricevitore**: il beacon
ascolta sulla sua frequenza e risponde a chi lo chiama (**modo Parrot**). Niente SDR, PC o Raspberry Pi.

Progetto GPL-3.0 di Luigi D'Arcangelo IZ7PDX — https://github.com/Photoluis/Esp32s3-cam-pdx-datv-beacon — release
v1.2.0 del 07/11/2026.

> **NOVITÀ DELLA v1.2.0**
> - **Modo Parrot:** nelle pause del ciclo il beacon riceve e decodifica sul chip una stazione DVB-S2 (QPSK fino a
>   500 kS), legge il nominativo e risponde in aria con il rapporto di ricezione e la costellazione ricevuta.
> - **Schema del ciclo** nella pagina web: TX, ascolto e pause in scala, tempi di un QSO, istruzioni per il
>   corrispondente.
> - **LED a semaforo:** verde = ricezione, giallo = standby, rosso lampeggiante = TX (più veloce a livello più alto).
> - **Modi dal vivo in 16:9** (camera, PiP, immagine, risposta) e sovrimpressione trasparente al 50%.
> - **Camera ribaltabile** in orizzontale e in verticale.
> - **Pulsante di STOP su GPIO0** (BOOT o pulsante esterno verso GND); dopo ogni TX la scheda riparte in configurazione.
> - **Aggiornamento sicuro:** il firmware si aggiorna a `0x10000` senza toccare le impostazioni.

![Risposta del modo Parrot ricevuta su un Portsdown 4: QSO IZ7PDX a 500 kS con la costellazione ricevuta](img/parrot_reply_500k_portsdown.jpg)

## 1. Caratteristiche tecniche

| Voce | Valore |
|---|---|
| Hardware | ESP32-S3 N16R8 (16 MB flash, 8 MB PSRAM), camera OV3660, porta COM (CH340) e OTG, LED RGB su GPIO48 |
| Frequenza | 2300–2450 MHz diretta; IF per transverter con frequenza finale in sovrimpressione e nella SDT |
| Modulazione | DVB-S2 QPSK, filtro RRC roll-off 0,35, frame normali con pilot |
| Symbol rate | 125 / 250 / 333 / 500 / 1000 kS (1000 kS solo monoscopio standard) |
| FEC | da 1/2 a 9/10 (menu web o `SET fec`) |
| Livello | da −40 a −5 dB rispetto al massimo del modulatore, lineare fino a circa −6 dB |
| MER misurato in ricezione | 23–27 dB (Portsdown 4, Minitiouner), 25 dB anche a 500 e 1000 kS |
| Codificatore DVB-S2 | scritto dalla norma ETSI EN 302 307-1, verificato bit per bit (42/42 casi) |
| Monoscopio | H.265 640x360 25 fps + tono AAC, loop di 19,2 s senza stacchi; standard, personalizzato (video dal PC) o di Halloween |
| Modi dal vivo | camera, camera in PiP sul monoscopio, immagine fissa dal telefono: **H.264 320x180 16:9** (v1.2.0) |
| Sovrimpressione | QRZ, frequenza, SR, FEC, QTH locator, telemetria (temperatura, accensione, ciclo), fondi trasparenti al 50% |
| Servizio DVB (SDT) | nome = QRZ; fornitore = "BEACON <frequenza> <locator>", oppure il rapporto QRK nella risposta del Parrot |
| Ciclo del beacon | monoscopio / camera / pausa con durate libere, partenza automatica all'accensione annullabile |
| Modo Parrot (v1.2.0) | ascolto nelle pause, ricezione DVB-S2 QPSK fino a 500 kS, risposta con QSO e QRK |
| Configurazione | pagina web dal telefono (access point `<QRZ>-BEACON`, 11 lingue) e comandi seriali (115200 baud) |
| LED | semaforo (v1.2.0); luminosità normale, minima o spento per batteria e pannello solare |
| Arresto | pulsante BOOT = GPIO0 (anche esterno verso GND) o un carattere sulla seriale |
| Installazione | dal browser (Chrome/Edge), pacchetto Windows a doppio clic, Python esptool o compilazione ESP-IDF 6.1 |

## 2. Il modo Parrot

Nelle pause del ciclo il beacon **ascolta sulla propria frequenza (±200 kHz)**. Quando arriva un segnale DVB-S2:

1. lo rileva con brevi occhiate allo spettro (soglia circa 10 dB sopra il rumore, confermata da una seconda occhiata);
2. aspetta che il trasmettitore del corrispondente si stabilizzi (*Attesa prima della cattura*, 0–30 s);
3. registra 2 s di segnale a 1 milione di campioni al secondo;
4. lo **decodifica sul chip**: sincronismo, PL header, LDPC, Transport Stream, tabella SDT, da cui legge il nominativo;
5. si riavvia con la radio pulita e **trasmette la risposta** per la durata impostata (10–250 s), poi riprende il ciclo.

La risposta usa il **symbol rate della stazione ricevuta** e riporta: QSO e nominativo, **MER**, margine **D** (MER meno
la soglia di quel FEC), livello **RF** in dBFS, SR, FEC e scarto di frequenza. Nell'angolo c'è un riquadro con quanto
ricevuto:

| La stazione ricevuta trasmette | Riquadro nella risposta |
|---|---|
| H.264 profilo Baseline | la sua immagine (in grigi) |
| H.264 profilo Main / High (es. Portsdown 4) | la costellazione QPSK ricevuta |
| H.265 | la costellazione QPSK ricevuta |

![Risposta del Parrot generata dalla scheda, 16:9](img/parrot_reply_16x9.png)

**Prove in aria del 06/11/2026** con un Portsdown 4 su 2390 MHz (H.264 High 1024x576, QPSK 3/4):

| SR | MER | Margine D | Pacchetti TS | Risposta dopo l'inizio della TX |
|---|---|---|---|---|
| 333 kS | 18,6–20,1 dB | 14,6–16,1 | 317–545, nessun errore | circa 32 s |
| 500 kS | 13,5 dB | 9,5 | 577/578 | circa 38 s |

Una stazione che risponde da sola è una **stazione automatica**: va verificato che la propria licenza lo consenta.

## 3. Diagramma di flusso del ciclo

![Diagramma di flusso del ciclo del beacon con il modo Parrot](img/flusso_ciclo_v120.svg)

## 4. Schema del ciclo nella pagina web

La pagina web disegna il ciclo impostato e si aggiorna mentre si modificano i campi. In alto un ciclo in scala (rosso
= TX, verde = ascolto Parrot, giallo = pausa), in basso i passi di un QSO, poi le percentuali di TX e RX e la ricetta
per il corrispondente: frequenza, durata minima della sua trasmissione e dopo quanto arriva la risposta.

![Schema del ciclo nella pagina web](img/schema_ciclo_it.png)

**Come fare un QSO:** aspettare il **LED verde fisso**, trasmettere in DVB-S2 sulla frequenza del beacon per circa
15 s, poi passare in ricezione. Il LED **verde veloce** indica che il nominativo è stato letto; poi il LED diventa
**rosso** e la risposta è in aria.

## 5. LED a semaforo

| LED | Significato |
|---|---|
| giallo fisso | standby: attesa, configurazione, decodifica |
| rosso lampeggiante | trasmissione; da 1 Hz a −40 dB fino a 5 Hz a −5 dB |
| verde fisso | ricezione: ascolto Parrot nella pausa, è il momento di trasmettere |
| verde veloce | il Parrot ha letto un nominativo, fino all'inizio della risposta |
| giallo lento per 3 s | impostazioni applicate o salvate |
| breve verde veloce | comando dalla seriale o richiesta dalla pagina web |

## 6. Pulsante di STOP su GPIO0

Il pulsante **BOOT** della scheda (lato connettore TTL) è il **GPIO0**, con pull-up interno: premuto porta il GPIO0 a
**GND**. Il firmware lo legge come **STOP**: ferma trasmissione, pausa o ascolto, e la scheda riparte in configurazione
con l'access point acceso. Un pulsante esterno **normalmente aperto** si collega **tra GPIO0 e GND**, senza resistenze.

**Attenzione:** con il GPIO0 a GND durante l'accensione o il reset la scheda entra in modo programmazione e il beacon
non parte. Premere il pulsante solo a scheda avviata e non usare interruttori che restano chiusi.

## 7. Modi video

![Camera in PiP sul monoscopio, 16:9](img/v120_pip_16x9.png)

![Immagine fissa personalizzata dal telefono, 16:9](img/v120_immagine_16x9.png)

![Monoscopio di Halloween incluso](img/halloween.png)

- **Monoscopio standard** H.265 640x360 con barre e scritte, o **video personalizzato** preparato sul PC
  (`tools/make_es.py`), caricato dalla pagina web.
- **Camera dal vivo**, a pieno schermo o in **PiP** sul monoscopio, ribaltabile.
- **Immagine fissa** caricata dal telefono, adattata a 16:9 direttamente nel browser.
- **Barre con dati in tempo reale** (frequenza, temperatura, accensione, ciclo).

## 8. Pagina web di configurazione

![Pagina web di configurazione](img/web_it.png)

Access point `<QRZ>-BEACON`, indirizzo http://192.168.4.1, attiva solo a trasmissione ferma. 11 lingue (IT, EN, DE,
ES, FR, PT, NL, PL, EL, JA, AR). Sezioni: stato e temperatura del chip, trasmissione, transverter, ciclo del beacon,
Parrot con l'ultimo QSO, schema del ciclo, Wi-Fi, monoscopi personalizzati.

## 9. Hardware, antenna e misure

![Scheda ESP32-S3-CAM N16R8 con camera OV3660](img/board_esp32s3_cam_n16r8.jpg)

- **Uscita RF di fabbrica sull'antenna stampata:** per usare il connettore IPEX va spostato un componente 0402 sul
  modulo (vedi `docs/ANTENNA_IPEX.md`).
- **Il filtro passa-banda sull'uscita è obbligatorio** per l'uso in aria: il DAC genera immagini.
- Perché l'ESP32-S3 e non il C3: due core, 8 MB di PSRAM e porta camera parallela, indispensabili per camera, H.264 e
  DVB-S2 insieme.

![Spettro a 2375 MHz, 333 kS](img/spettro_2375_333k.jpg)

![Ricezione con Portsdown 4 e Minitiouner: MER 26 dB](img/test_mer_20261030/05_m9.6dB_MER26.0.jpg)

| Prova | Risultato |
|---|---|
| Linearità del livello (30/10/2026) | lineare fino a circa −6 dB, compressione sopra −3,5 dB |
| Symbol rate (01/11/2026) | 500 kS monoscopio e PiP MER 25; 1000 kS monoscopio MER 25 |
| Prova termica | circa 20 min di ciclo a 1000 kS senza dissipatore: chip a 55 °C (42 °C a riposo) |
| Parrot (06/11/2026) | 333 kS MER 18,6–20,1 dB; 500 kS MER 13,5 dB; risposte ricevute |

## 10. Installazione e aggiornamento

| File della release | Scrivere a | Contenuto |
|---|---|---|
| `…_v1.2.0_full.bin` | `0x0` | tutto, con monoscopio e sfondo standard: **cancella** impostazioni e file personalizzati |
| `…_v1.2.0_app_0x10000.bin` | `0x10000` | solo il firmware: **conserva** impostazioni e file personalizzati |
| `…_v1.2.0_Windows.zip` | — | `esptool.exe` e script a doppio clic |

- **Dal browser:** https://photoluis.github.io/Esp32s3-cam-pdx-datv-beacon/ (Chrome o Edge). *Erase device* solo per la
  prima installazione.
- **Ritorno alla v1.1.0:** possibile; la v1.1.0 non legge le impostazioni della v1.2.0 ma non le cancella.
- **Nota:** nelle v1.0.0 / v1.1.0 il file `…_app_only.bin` scritto a `0x0` cancellava le impostazioni; dalla v1.2.0 il
  problema è risolto.

## 11. Limiti noti

- Parrot: soglia di rilevamento circa 10 dB sopra il rumore; immagine nel riquadro solo per H.264 Baseline; a 500 kS il
  MER letto è qualche dB più basso che a 333 kS.
- Camera, PiP e immagine fissa solo fino a 500 kS (a 1000 kS si passa al monoscopio standard).
- Circa 1 fotogramma H.264 su 100 non decodificabile in PiP e immagine fissa (il TS è integro).
- Potenza in dBm e livello RF del Parrot non ancora tarati.

**Solo per radioamatori con licenza**, sulle frequenze e con le potenze consentite dalla propria licenza e dal band
plan, sempre con un filtro adeguato sull'uscita. 73 de IZ7PDX — iz7pdx@gmail.com
