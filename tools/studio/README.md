# PDX Beacon Studio

App per Windows (in sviluppo, fase A1) per preparare i monoscopi del beacon e caricarli sulla scheda, senza riga di
comando. Usa gli stessi strumenti del repository: `make_es.py`, `make_bg.py`, il protocollo di `upload_media.py` e le API
della dashboard.

## Schede

**Monoscopio .bin**
- si trascina un video (MP4, MOV, MKV, AVI…) o un'immagine (JPG, PNG…) e si vede il fotogramma come andrà in aria;
- si scelgono il punto di inizio, la durata del loop (19,2 s × 1–5) e l'inquadratura 16:9 (riempi ritagliando oppure intero
  con bande nere);
- audio: tono da 1 kHz, audio del video o file audio, 32–64 kbit/s;
- SR minimo e FEC più robusto con cui si trasmetterà: ne dipende il bitrate del video;
- scritte QRZ / frequenza e fascia con il contatore dei fotogrammi, facoltative;
- stima prudente della dimensione rispetto ai 3 MB e del bitrate del video, aggiornata mentre si cambiano le impostazioni;
- alla fine: anteprima del `.bin` (ricostruito in MP4: è esattamente ciò che il beacon trasmetterà) e passaggio diretto
  al caricamento.

- telecontrollo facoltativo: i toni di un canale CH00–CH20 sommati all'audio (programma ripulito sotto 280 Hz),
  verificati alla fine con il riconoscitore del beacon.

**Telecontrollo** (parte 2, non ancora pubblicata)
- tabella dei 21 canali (coppie di toni CTCSS 91,5–210,7 Hz), livello per tono (−24 dBFS predefinito);
- uscite: WAV solo toni in loop senza clic (ingresso audio del trasmettitore), MP4 cartello di prova con QRZ (file
  MEDIA del Pd4), MP4 da un video dell'utente con i toni sommati, monoscopio .bin (passa alla scheda Monoscopio);
- ogni file creato viene verificato con lo stesso riconoscitore del beacon (finestre da 1,9 s, S/N per tono);
- «Verifica un file»: qualsiasi WAV/MP4/TS/.bin, anche un TS registrato dal ricevitore.
- Logica in `tele_core.py`, prova `test_tele_core.py` (WAV, cartello, video, 4 monoscopi, giro del loop, falsi allarmi).

**Carica sul beacon**
- via **Wi-Fi** (PC collegato a `<QRZ>-BEACON`, dashboard su 192.168.4.1) o via **USB** (porta COM della scheda);
- stato della scheda (file presenti), caricamento del video personalizzato o dell'immagine personalizzata (le immagini
  JPG/PNG sono convertite da sole a 320x180), cancellazione dei file personalizzati;
- la TX dev'essere ferma.

## Avvio (sviluppo)

```
cd tools
python -m venv .venv
.venv\Scripts\python -m pip install PySide6 numpy pyserial
.venv\Scripts\python studio\pdx_studio.py
```

Serve ffmpeg con libx265 (es. `winget install Gyan.FFmpeg`). Prova del nucleo senza scheda:
`.venv\Scripts\python studio\test_studio_core.py`.

Il pacchetto `.exe` unico (PyInstaller, con ffmpeg dentro) arriverà alla fine della fase A1.
