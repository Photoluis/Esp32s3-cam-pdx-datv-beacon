# Telecontrollo del beacon — comandi seriali

Firmware di riferimento: **v1.3.0-dev-T2c** (scheda B). Documento del 12/11/2026, ricavato dal codice
(`firmware/main/main.c`, `tele_cfg.c`, `tele_cmd.c`, `beacon_cfg.c`).

## Come si collega

- Porta **seriale USB** della scheda (UART0, porta TTL CH340), **115200 baud 8N1**. Il beacon non ha SSH né una shell.
- Un comando per riga, maiuscole o minuscole indifferenti. Ogni comando risponde con `OK …` oppure `ERR …` e il motivo.
- **Attenzione:** qualsiasi carattere ricevuto durante una trasmissione **ferma la TX**. I comandi si danno a beacon fermo.
- Le stesse impostazioni si danno anche dalla dashboard web (hotspot `<QRZ>-BEACON`, `http://192.168.4.1`).
- `SET` cambia solo la memoria: per conservare le modifiche dopo il riavvio serve **`SAVE`**, che salva insieme
  beacon e telecontrollo.
- Nelle tabelle `ON/OFF` significa: si scrive `ON` oppure `OFF`.

## Telecontrollo

| Comando | Valori | Note |
|---|---|---|
| `TELE` | — | stato: ON/OFF, nominativi, frequenze QSY, canali, PIN, BEACON OFF |
| `SET tele` | `ON/OFF` | di fabbrica **OFF**; acceso serve almeno un nominativo |
| `SET tcall0` … `SET tcall9` | `<QRZ>` oppure `-` | fino a 10 nominativi autorizzati; si salva il nominativo base (IZ7PDX/P = IZ7PDX); `-` cancella |
| `SET tqsy1` … `SET tqsy6` | `<MHz>` oppure `0` | frequenze F1–F6, 2300.000–2450.000 MHz; `0` = non impostata |
| `SET tch0` … `SET tch20` | `<funzione>` | funzione del canale (tabella sotto) |
| `SET tret` | `0`–`168` ore | ritorno alla frequenza base dopo un QSY; `0` = mai; predefinito 6 |
| `SET tpin` | `<PIN>` oppure `-` | 4–8 lettere o cifre; se impostato, il PIN deve comparire nel **fornitore SDT** di chi comanda |
| `SET toff` | `ON/OFF` | BEACON OFF (solo ascolto) acceso o spento a mano |
| `TELESAFE` | — | la configurazione attuale del beacon diventa quella "sicura" richiamata dal canale `safe` |
| `SAVE` | — | salva in NVS beacon e telecontrollo |

## Funzioni dei canali

| Funzione (`tch`) | Nome in aria | Cosa fa |
|---|---|---|
| `none` | – | canale senza funzione |
| `help` | HELP | elenco dei comandi nella risposta, poi ascolto 30 s per il canale successivo |
| `resume` | RESUME | esce dal BEACON OFF, il ciclo riparte subito |
| `off` | BEACON OFF | niente ciclo, solo ascolto; risponde solo ai comandi validi |
| `qsy` | QSY MENU | mostra F1–F6, poi ascolto 120 s per la scelta |
| `qsy1` … `qsy6` | QSY F1 … F6 | passa alla frequenza (valido entro 120 s dal QSY MENU) |
| `lvldn` / `lvlup` | LEVEL −3 dB / +3 dB | livello entro −40 … −5 dB |
| `srnext` | SR NEXT | symbol rate successivo, dal ciclo seguente |
| `status` | STATUS | pagina di stato nella risposta |
| `monostd` | MONO STD | monoscopio standard nel ciclo |
| `monousr` | MONO USER | video personalizzato nel ciclo (se caricato) |
| `cam` | CAMERA | camera accesa o spenta nel ciclo |
| `safe` | SAFE CFG | richiama la configurazione salvata con `TELESAFE` |
| `reboot` | REBOOT | riavvio dopo la risposta |
| `test` | TEST | pagina di prova nella risposta |
| `wifi` | WIFI SETUP | hotspot e dashboard per 10 minuti senza TX, poi torna allo stato di prima |

Abbinamento di fabbrica:

| Canale | Funzione | Canale | Funzione | Canale | Funzione |
|---|---|---|---|---|---|
| CH00 | `help` | CH07 | `status` | CH14 | `qsy5` |
| CH01 | `resume` | CH08 | `monostd` | CH15 | `qsy6` |
| CH02 | `off` | CH09 | `monousr` | CH16 | `cam` |
| CH03 | `qsy` | CH10 | `qsy1` | CH17 | `safe` |
| CH04 | `lvldn` | CH11 | `qsy2` | CH18 | `reboot` |
| CH05 | `lvlup` | CH12 | `qsy3` | CH19 | `wifi` |
| CH06 | `srnext` | CH13 | `qsy4` | CH20 | `test` |

## Parrot (necessario per il telecontrollo)

Il telecontrollo funziona solo con il Parrot acceso: i toni si leggono nella registrazione della pausa.

| Comando | Valori | Note |
|---|---|---|
| `SET parrot` | `ON/OFF` | Parrot nelle pause del ciclo |
| `SET preply` | `10`–`250` s | durata della risposta |
| `SET pstab` | `0`–`30` s | attesa di stabilizzazione prima della registrazione |
| `SET pause` | `0`–`3600` s | pausa del ciclo (con il Parrot almeno 30 s, altrimenti avviso) |

## Prove senza RF

| Comando | Cosa fa |
|---|---|
| `PARROTPAUSE <s> dry` | ascolto della pausa senza trasmettere |
| `PARROTPAUSE <s> QSY` | ascolto con la finestra QSY aperta (canali F1–F6 validi) |
| `PARROTDEC [QSY]` | decodifica di nuovo l'ultima registrazione e mostra il verdetto |
| `TELEEXEC` | applica in RAM, **senza salvare**, il comando deciso dall'ultimo `PARROTDEC` |
| `TONETEST <ch> <dBFS> [s] [rumore dBFS]` | prova del riconoscitore con toni sintetici |
| `TONEDEC` | cerca i toni nell'ultima registrazione |
| `TELEWIFI <s> dry` | prova del WIFI SETUP senza riavvio finale |
| `TELEOFF` | avvia il BEACON OFF (solo ascolto) |

## Beacon in generale

| Comando | Cosa fa |
|---|---|
| `INFO` | informazioni sulla scheda e sul firmware |
| `CONFIG` | configurazione attuale del beacon |
| `SET <chiave> <valore>` | cambia una voce (chiavi sotto) |
| `SAVE` / `DEFAULTS` | salva in NVS / torna ai valori di fabbrica |
| `BEACON` | avvia il ciclo con la configurazione attuale |
| `WIFI ON/OFF` | hotspot di configurazione |
| `MEDIA` | monoscopi personalizzati in flash |

Chiavi di `SET`: `auto freq sr fec level dci dcq mono monosrc cam cammode pipbg ovl pause wait call loc appass lo xvtr led telem camh camv parrot preply pstab`.

## Esempio completo

Telecontrollo acceso, due nominativi, tre frequenze, ritorno alla base dopo 6 ore, Parrot con risposta di 30 s:

```
SET tele ON
SET tcall0 IZ7PDX
SET tcall1 IQ7GC
SET tqsy1 2350
SET tqsy2 2375
SET tqsy3 2440
SET tret 6
SET tpin -
SET parrot ON
SET preply 30
SET pstab 1
SET pause 40
TELESAFE
SAVE
TELE
```

`TELESAFE` va dato quando la configurazione del beacon è quella buona: è quella che il canale `safe` (CH17) richiama.

## Note

- Un comando vale solo se il **nominativo letto dalla SDT** (nome del servizio) è tra quelli autorizzati; altrimenti
  la risposta dice `CMD NOT AUTHORIZED`.
- La risposta dichiara sempre in aria il comando riconosciuto; il comando si esegue **dopo** la risposta completa.
- Il Parrot non si spegne mai da remoto.
- Con un nome di funzione sbagliato in `SET tch…` il messaggio d'errore non elenca `wifi`, ma `SET tch19 wifi` funziona.
