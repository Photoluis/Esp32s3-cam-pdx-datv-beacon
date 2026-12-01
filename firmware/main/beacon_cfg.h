/* ESP32-S3-CAM_PDX DATV Beacon - IZ7PDX - GPL-3.0
 * Configurazione del beacon salvata in NVS e ciclo autonomo (monoscopio / camera / pausa). */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "rf_s3.h"

#define PDX_CFG_VERSION 6

typedef struct {
    uint16_t version;
    uint8_t auto_tx;        /* 1 = all'accensione parte da solo dopo boot_wait_s */
    uint8_t reserved;
    uint32_t freq_khz;      /* 2300000..2450000 */
    int16_t amp;            /* 1..PDX_RF_AMP_MAX */
    int16_t dci, dcq;       /* correzione DC del modulatore */
    uint16_t mono_s;        /* durata del monoscopio in ogni ciclo, s (0 = saltato) */
    uint16_t cam_s;         /* durata della diretta camera in ogni ciclo, s (0 = saltata) */
    uint16_t pause_s;       /* TX spenta tra un ciclo e l'altro, s */
    uint16_t boot_wait_s;   /* attesa prima della partenza automatica, s (minimo 10) */
    char callsign[16];
    char ap_pass[24];       /* password WPA2 dell'access point di configurazione (8..23 caratteri) */
    /* dalla versione 3 */
    uint8_t mono_src;       /* PDX_MONO_*: monoscopio standard, video personalizzato, immagine personalizzata */
    uint8_t cam_mode;       /* PDX_CAMMODE_*: camera a pieno schermo o in PiP sul monoscopio */
    uint8_t pip_bg;         /* sfondo del PiP: 0 standard, 1 immagine personalizzata */
    uint8_t ovl;            /* sovrimpressione con QRZ e frequenza sui video dal vivo */
    char fec[6];            /* "1/2" ... "9/10" (DVB-S2 QPSK, frame normali con pilot) */
    /* dalla versione 4: uscita usata come IF verso un mixer esterno (transverter) */
    uint32_t lo_khz;        /* oscillatore locale esterno, kHz (0 = nessun mixer: si trasmette sulla IF) */
    uint8_t xvtr;           /* PDX_XVTR_*: frequenza finale = OL + IF oppure |OL - IF| */
    uint8_t led;            /* PDX_LED_*: 0 normale, 1 minimo, 2 spento (era riservato: 0 nelle configurazioni salvate) */
    uint8_t telem;          /* riga di telemetria in sovrimpressione: temperatura del chip, accensione, ciclo */
    uint8_t sr_sel;         /* PDX_SR_*: symbol rate (era riservato: 0 = 333 kS anche nelle configurazioni salvate prima) */
    /* dalla versione 5 */
    char locator[8];        /* QTH locator Maidenhead (4 o 6 caratteri, "" = non mostrato) */
    /* dalla versione 6 (v1.2.0) */
    uint8_t cam_flip;       /* bit 0: camera ribaltata in orizzontale, bit 1: in verticale */
    uint8_t parrot_on;      /* Parrot: ascolto durante le pause del ciclo, risposta con QRZ e QRK */
    uint8_t parrot_reply;   /* durata della risposta, s (10..250) */
    uint8_t parrot_stab;    /* attesa tra il segnale trovato e la cattura, s (0..30) */
} pdx_cfg_t;

#define PDX_PARROT_PAUSE_MIN 30u   /* pausa minima consigliata con il Parrot: occhiate + cattura + decodifica ~25 s */

#define PDX_CAMFLIP_H 1u
#define PDX_CAMFLIP_V 2u

/* PDX_MONO_SD (30/11): scaletta di monoscopi .bin sulla microSD, un file per ciclo a rotazione (ext_cfg.h) */
enum { PDX_MONO_STD, PDX_MONO_USR_VIDEO, PDX_MONO_USR_IMAGE, PDX_MONO_LIVE, PDX_MONO_SD, PDX_MONO_N };
enum { PDX_XVTR_SUM, PDX_XVTR_DIFF };
/* in fondo le velocità basse (aggiunte dopo: gli indici salvati in NVS restano validi) */
enum { PDX_SR_333, PDX_SR_125, PDX_SR_250, PDX_SR_500, PDX_SR_1000, PDX_SR_40, PDX_SR_50, PDX_SR_66, PDX_SR_100, PDX_SR_N };
#define PDX_SR_SHORTF 100000u   /* sotto questo SR frame corti (16200 bit): il primo frame arriva prima (ESP32-ATV) */
uint32_t pdx_cfg_sr(const pdx_cfg_t *c);   /* symbol rate in S/s */

#define PDX_LO_MAX_KHZ 100000000u   /* 100 GHz */
/* frequenza finale in aria per una IF; *inverted = spettro invertito dal mixer (OL sopra la IF, prodotto differenza) */
uint64_t pdx_cfg_final_khz(const pdx_cfg_t *c, uint32_t if_khz, bool *inverted);
/* nome del fornitore nella SDT, con la frequenza finale ("BEACON 10368.250 MHz"): il ricevitore lo mostra */
const char *pdx_cfg_provider(const pdx_cfg_t *c, uint32_t if_khz);
/* riga di telemetria per la sovrimpressione ("TEMP 41C  UP 3h12m  CYCLE 5"); NULL se disattivata */
const char *pdx_cfg_telemetry(const pdx_cfg_t *c, uint32_t cycle);
enum { PDX_CAMMODE_FULL, PDX_CAMMODE_PIP };

/* livello di uscita in dB TEORICI rispetto al massimo (ampiezza PDX_RF_AMP_MAX = 0 dB, -6 dB = metà ampiezza):
 * il valore 1..480 è l'ampiezza digitale del DAC; i dBm reali sul connettore richiedono una taratura misurata */
#define PDX_LEVEL_MIN_DB (-40.0)
#define PDX_LEVEL_CFG_MAX_DB (-5.0)   /* massimo per il beacon: oltre comincia la compressione (prova del 30/10) */
int pdx_level_to_amp(double db);
double pdx_amp_to_level(int amp);
/* "-7.6", "-7.6dB" o "0dB" = livello in dB; un numero positivo senza "dB" = ampiezza 1..480; -1 se non valido */
int pdx_parse_amp(const char *s);

void pdx_cfg_defaults(pdx_cfg_t *c);
bool pdx_cfg_load(pdx_cfg_t *c);          /* false = nessuna configurazione salvata (restano i valori predefiniti) */
bool pdx_cfg_save(const pdx_cfg_t *c);
void pdx_cfg_print(const pdx_cfg_t *c);
/* SET <chiave> <valore>: restituisce NULL se riuscito, altrimenti il motivo */
const char *pdx_cfg_set(pdx_cfg_t *c, const char *key, const char *value);

/* ciclo del beacon fino allo stop: tx_abort è chiamata dentro i cicli di modulazione (deve leggere solo registri),
 * idle_abort nelle pause; restituisce il numero di cicli completati */
/* pausa tra un ciclo e l'altro (s secondi, TX spenta): false se fermata. Con il Parrot acceso ascolta e può riavviare */
typedef bool (*pdx_pause_fn)(const pdx_cfg_t *c, uint32_t s);
uint32_t pdx_beacon_run(const pdx_cfg_t *c, pdx_rf_abort_fn tx_abort, pdx_pause_fn pause_fn);
/* un segmento del ciclo (monoscopio o camera) di secs secondi, usato anche dagli slot sincronizzati; false se la TX
 * è stata fermata. qso1..qso3 (facoltativi): righe del QSO automatico in sovrimpressione, qso_prov = fornitore SDT */
bool pdx_beacon_segment(const pdx_cfg_t *c, uint32_t cycle, bool mono, uint32_t secs, pdx_rf_abort_fn tx_abort,
                        bool *sent, const char *qso1, const char *qso2, const char *qso_prov);
/* nome del file SD che il prossimo segmento userà (per la seriale e la dashboard), "" se nessuno */
const char *pdx_sd_next_name(void);

/* ultimo errore della camera nel ciclo (NULL = nessuno; count = segmenti camera falliti di fila); vale anche dopo il
 * riavvio software di fine TX */
const char *pdx_cam_last_error(uint32_t *count);

/* numero decimale con la virgola o con il punto (come strtod) */
double pdx_strtod_dec(const char *s, char **end);
