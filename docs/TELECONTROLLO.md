# Telecontrollo del beacon con coppie di toni sub-audio (parte 2)

Obiettivo: comandare a distanza un beacon in modo Parrot con l'audio di una normale trasmissione DATV (Portsdown 4 o
qualsiasi altro trasmettitore), senza collegamenti dati. Il beacon riceve la stazione come già fa il Parrot. Se nell'audio
trova la coppia di toni di un canale e il nominativo della stazione (SDT) è tra quelli autorizzati:

1. trasmette la risposta con il QRK e, in evidenza, il comando riconosciuto (es. **OK CH05 BEACON OFF IN 10 SECONDS**);
2. subito dopo la risposta esegue la funzione abbinata al canale.

L'abbinamento canale → funzione e la lista dei nominativi autorizzati si impostano dalla dashboard.

## Stato

| Fase | Contenuto | Stato |
|---|---|---|
| **T0** | piano dei toni, generatore, riconoscitore e banco di prova sul PC | [OK TESTATO sul PC] 1050/1050 |
| **T1** | decodifica dell'audio ricevuto (AAC/MP2) e riconoscimento in C sull'ESP32-S3, sulla cattura del Parrot | [OK TESTATO sulla scheda B, senza RF] |
| T2 | tabella canali → funzioni, lista QRZ autorizzati, menu della dashboard | da fare |
| T3 | risposta con il comando in evidenza ed esecuzione dopo la risposta | da fare |
| T4 | prova in RF con CH00 (TX dell'utente con l'audio attivo) | da fare |

## I toni

Sette toni della serie CTCSS: **91,5 · 110,9 · 127,3 · 141,3 · 162,2 · 192,8 · 210,7 Hz**. Sono stati scelti perché:
- distano almeno 7 Hz dalle armoniche della rete elettrica (50 e 60 Hz);
- doppi, tripli, somme e differenze di due toni cadono ad almeno 8 Hz da un terzo tono (il ronzio e la distorsione di un
  canale non ne imitano un altro);
- tra due toni vicini ci sono almeno 14 Hz.

Ogni canale è una **coppia** di toni presenti insieme. Con 7 toni si ottengono esattamente 21 coppie, cioè 21 canali:
**CH00** (canale di prova) e **CH01–CH20**.

| Canale | Toni (Hz) | Canale | Toni (Hz) | Canale | Toni (Hz) |
|---|---|---|---|---|---|
| CH00 | 91,5 + 110,9 | CH07 | 110,9 + 141,3 | CH14 | 127,3 + 210,7 |
| CH01 | 91,5 + 127,3 | CH08 | 110,9 + 162,2 | CH15 | 141,3 + 162,2 |
| CH02 | 91,5 + 141,3 | CH09 | 110,9 + 192,8 | CH16 | 141,3 + 192,8 |
| CH03 | 91,5 + 162,2 | CH10 | 110,9 + 210,7 | CH17 | 141,3 + 210,7 |
| CH04 | 91,5 + 192,8 | CH11 | 127,3 + 141,3 | CH18 | 162,2 + 192,8 |
| CH05 | 91,5 + 210,7 | CH12 | 127,3 + 162,2 | CH19 | 162,2 + 210,7 |
| CH06 | 110,9 + 127,3 | CH13 | 127,3 + 192,8 | CH20 | 192,8 + 210,7 |

Perché toni bassi e non ultrasuoni: l'AAC a 32–48 kbit/s dei trasmettitori DATV taglia sopra circa 8–10 kHz, mentre i
toni tra 90 e 210 Hz passano intatti in AAC e in MP2. A −24 dBFS, sotto un programma normale, su un altoparlante piccolo
sono appena udibili.

## Come si producono e si trasmettono

Strumenti in `tools/subtone/` (Python 3 con numpy; ffmpeg per video e formati diversi dal WAV):

```
cd tools/subtone
python make_subtone.py --table                                   tabella dei canali
python make_subtone.py --all -o ../out/subtones                  CH00.wav ... CH20.wav
python make_subtone.py --ch 0 --video mio.mp4 -o ../out/mix      video con i toni nell'audio
python make_subtone.py --ch 0 --mix musica.wav -o ../out/mix     audio proprio + toni (WAV)
python subtone_detect.py ../out/mix/mio_CH00.mp4                 verifica: quale canale c'è nel file
```

- **WAV di soli toni**: 48 kHz, 16 bit, mono, 10 s, −24 dBFS per tono. In 10 s ogni tono fa un numero intero di cicli,
  quindi il file **si ripete in loop senza clic**. Pesano circa 1 MB l'uno e saranno allegati alla release (non nel
  repository).
- **Video con i toni** (`--video`): il video è copiato senza ricodifica; all'audio originale si sommano i toni.
- **Pulizia del programma**: quando si mixa (`--mix`, `--video`), all'audio del programma viene tolta la banda sotto
  280 Hz, così voce e musica non coprono i toni. Su altoparlanti piccoli quasi non si sente. Si può disattivare con
  `--no-clean`, ma è sconsigliato (vedi i risultati).

Per trasmettere il comando, la coppia di toni deve essere presente **per tutta la trasmissione** verso il beacon: il Parrot
la cerca nella sua cattura di 2 s, che parte dopo l'attesa di stabilizzazione. Modi possibili:
- **Portsdown 4 o altro trasmettitore DATV**: il WAV del canale in loop sull'ingresso audio (dal PC o dal telefono), oppure
  un video preparato con `--video` come sorgente. Il trasmettitore deve avere **l'audio attivo**: la cattura del
  Portsdown 4 usata finora per il Parrot non aveva nessuna traccia audio. [DA VERIFICARE sul Portsdown 4: sorgente audio e
  codec]
- **Da un altro beacon**: monoscopio preparato con `make_es.py --audio CH05.wav` (o con un audio mixato).

## Come il beacon riconosce il canale

Lo stesso algoritmo è in Python (`tools/subtone/subtone.py`, per il PC e lo Studio) e in C sull'ESP32-S3
(`firmware/main/subtone_det.c`, dalla fase T1), con risultati identici:

0. sulla scheda (`firmware/main/tele_audio.c`): dal TS ricostruito dal Parrot si leggono PAT e PMT, si prende il primo
   audio (AAC ADTS o MPEG audio/MP2; l'AAC LATM non è gestito), si ricompongono i PES integri (un PES con un pacchetto
   perso o errato si scarta e l'audio ricomincia da capo come nuovo tratto), si decodifica con `esp_audio_codec` e si
   analizza il **tratto continuo più lungo**;
1. audio decodificato (48 kHz o altra frequenza) → filtro passa-basso FIR a 300 Hz, calcolato solo sui campioni d'uscita
   → circa 1 kHz;
2. finestra di Hann su tutto il tratto (minimo 0,9 s, al massimo i ~2 s della cattura) e, a parte, sulle due metà;
3. Goertzel sui 7 toni; il rumore è la mediana della potenza a ±4–9 Hz da ogni tono;
4. canale valido se:
   - esattamente due toni hanno S/N ≥ 12 dB e il terzo sta almeno 8 dB sotto il più debole dei due;
   - i **livelli** dei due toni differiscono di non più di 15 dB (fino alla T0 si confrontavano gli S/N: con un rumore
     diverso sotto i due toni scartava coppie di toni uguali) e superano −60 dBFS;
   - gli stessi due toni hanno S/N ≥ 8 dB in tutte e due le metà della cattura (una nota o una voce che per caso cade su
     due toni non dura tutta la cattura).

## Sicurezza

- Il comando vale solo se il **nominativo letto dalla SDT** (nome del servizio, come per il QSO del Parrot) è nella lista
  dei QRZ autorizzati impostata dalla dashboard.
- Il telecontrollo si può disattivare del tutto dalla dashboard; ogni canale si può lasciare senza funzione.
- Il beacon tiene un registro degli ultimi comandi ricevuti (canale, QRZ, MER, ora), visibile nella dashboard.
- La risposta dichiara sempre in aria il comando riconosciuto, prima di eseguirlo.

## Risultati della fase T0 (07/11/2026, solo PC)

`python tools/subtone/test_t0.py`: ogni prova passa da un vero encoder audio dentro un TS (ffmpeg): **AAC 32 kbit/s mono**
come il beacon, **AAC 128 kbit/s stereo**, **MP2 192 kbit/s stereo** come molti trasmettitori DATV. Poi si decodifica e si
prende una finestra di 1,9 s in un punto qualsiasi, come la cattura del Parrot. Programmi sotto i toni: silenzio, tono da
1 kHz del beacon, rumore rosa, voce sintetica (fondamentale che scivola tra 100 e 180 Hz, cioè armoniche che attraversano
tutti i toni), musica del monoscopio di Halloween.

| Prova | Esito |
|---|---|
| 21 canali a −24 dBFS su rumore rosa e voce, AAC 32k | tutti riconosciuti |
| Livello minimo riconosciuto, CH00 e CH20, 5 programmi × 3 codec | fino a −48 dBFS (−36 dBFS nel caso peggiore: rumore rosa in AAC 128k) |
| Falsi allarmi: 930 finestre senza toni con programmi **grezzi** | nessuno |
| Un tono solo / tre toni | nessun canale |
| Totale | **1050 controlli, 0 errori** |

Informativo (microfono dal vivo, **senza** pulizia del programma, AAC 32k): con voce forte servono toni a −18/−24 dBFS,
con la musica −24/−30 dBFS. Per questo i file da trasmettere si preparano con `make_subtone`, che pulisce il programma.

Prova completa sul percorso reale: video di Halloween → `make_subtone --video` (CH00, −24 dBFS) → TS H.264 + AAC 32k →
`subtone_detect.py`: CH00 in ogni finestra, livelli letti −23,8 / −24,4 dBFS. Lo stesso video senza toni: nessun canale
(la musica ha una nota forte proprio a 110,9 Hz, scartata perché è un tono solo).

Correzioni fatte durante la fase: la verifica nelle due metà richiedeva lo stesso canale completo e scartava catture buone
(ora chiede solo i due toni in ogni metà); con il solo tono da 1 kHz in AAC 128k il fondo sotto i 300 Hz è a −104 dBFS
e qualunque briciola di arrotondamento sembrava un tono (ora c'è la soglia assoluta di −60 dBFS).

## Risultati della fase T1 (08/11/2026, scheda B, senza RF)

Firmware di prova `v1.3.0-dev-T1` (v1.2.0 + `subtone_det.c` + `tele_audio.c` + `esp_audio_codec`) sulla scheda B. Dopo
ogni decodifica del Parrot (QSO, `PARROTDEC`) la seriale stampa una riga `TONI …`; per ora **solo riconoscimento,
nessuna azione** (le azioni sono T2/T3). Comandi di prova: `TONETEST <ch> <dBFS> [s] [rumore dBFS]` (toni sintetici nel
riconoscitore C), `TONEDEC` (di nuovo sull'ultimo TS decodificato). Collaudo: `python tools/subtone/t1_board_test.py COM5`.

**Quanto audio serve** (`tools/subtone/test_t1_window.py`, PC): la cattura del Parrot dura 2 s e l'audio utile è meno.
Con toni a −24/−36 dBFS sotto programmi forti, 3 codec: finestra 1,0 s → 99,3 % riconosciuti, 1,2 s → 99,6 %,
1,5 s → 99,9 %, 1,9 s → 99,8 %; falsi allarmi **0** su oltre 2000 finestre per durata. Minimo sulla scheda: 0,9 s.

| Prova sulla scheda | Esito |
|---|---|
| TONETEST: 10 casi (canali, −24…−40 dBFS, 0,6–1,9 s, rumore fino a −10 dBFS, toni a −70 dBFS) | 10/10 come atteso; S/N e livelli **identici al Python** (es. 77,1/77,1 dB, −24,07/−24,14 dBFS) |
| Cattura DVB-S2 333 kS 3/4 Es/N0 10 dB, CH00 −24 dBFS, AAC 32k | QSO IZ7PDX + **CH00**, 1,80 s di audio, S/N 58/55 dB |
| Idem, CH13 sotto rumore rosa −20 dBFS rms ripulito, AAC 64k | **CH13**, 1,36 s, S/N 44/40 dB |
| Idem, nessun tono, rumore rosa grezzo, AAC 32k | **nessun canale** |
| Idem, CH20 −30 dBFS, **MP2** 128k | **CH20**, 1,50 s, S/N 70/70 dB |

Tempi sulla scheda: estrazione + decodifica + riconoscimento 180–230 ms (contro 20–60 s della decodifica DVB-S2).
Catture: `tools/subtone/make_t1_captures.py` (usa `tools/parrot/s2_synth.py --audio`).

Da fare prima della T4: catture con pacchetti persi (più tratti di audio), audio a 44,1 kHz, verifica del codec audio del
Portsdown 4 dell'utente (deve trasmettere con l'audio attivo).

## Funzioni proposte per i canali (da decidere nella fase T2)

BEACON OFF tra N secondi · riprendi il ciclo · monoscopio STD / VIDEO / IMMAGINE / DATI IN TEMPO REALE · SR 333 / 500 kS ·
livello −3 dB / +3 dB · Parrot OFF · riavvio · solo QRK (nessuna azione, per la prova). CH00 resta il canale di prova:
risponde "OK CH00 TEST" senza eseguire nulla.
