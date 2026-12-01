/* ESP32-S3-CAM_PDX DATV Beacon parte 2 - IZ7PDX - GPL-3.0
 * Configurazione delle funzioni aggiunte il 30/11/2026 (NVS, spazio "beacon", chiave "ext", separata dalla
 * configurazione del beacon così le versioni precedenti non perdono nulla):
 *   - scaletta dei monoscopi sulla microSD (monosrc SD), un file per ciclo a rotazione;
 *   - Wi-Fi cliente: a TX ferma il beacon si collega a una rete fissa (ripiego sull'access point), ora da NTP;
 *   - Parrot Muto: nessun ciclo, solo ascolto; risposta con N QRK a chi trasmette sulla stessa frequenza e SR;
 *   - ora da GPS (NEO-6M, NMEA 9600 baud su un GPIO) e slot sincronizzati TX/RX (tipo FT8/WSPR);
 *   - QSO automatico tra beacon negli slot, con un massimo di ripetizioni per passo. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define PDX_EXT_VERSION 1
#define PDX_EXT_SD_N    8         /* file nella scaletta */
#define PDX_EXT_SD_NAME 48        /* nome di un file in /beacon (con .bin) */

enum { PDX_SLOT_PAR_EVEN, PDX_SLOT_PAR_ODD };          /* TX negli slot pari / dispari */
enum { PDX_QSO_ANSWER, PDX_QSO_CQ };                   /* QSO automatico: solo risposta / chiamata CQ */

typedef struct {
    uint16_t version;
    /* microSD */
    uint8_t sd_n;                                      /* file nella scaletta (0 = vuota) */
    uint8_t rsv0;
    char sd[PDX_EXT_SD_N][PDX_EXT_SD_NAME];
    /* Wi-Fi cliente */
    uint8_t sta_on;
    uint8_t rsv1[3];
    char sta_ssid[33];
    char sta_pass[64];
    /* Parrot Muto */
    uint8_t mute_on;
    uint8_t mute_n;                                    /* risposte QRK di fila (1..10), ognuna di parrot_reply s */
    uint8_t mute_hold_min;                             /* non si risponde allo stesso QRZ per N minuti (0..240) */
    uint8_t mute_sr_tol;                               /* tolleranza del symbol rate ricevuto, % (1..30) */
    /* ora e slot */
    uint8_t gps_on;                                    /* GPS NMEA collegato */
    uint8_t gps_pin;                                   /* GPIO del TX del GPS (ingresso dell'ESP) */
    uint8_t gps_loc;                                   /* locatore preso dal GPS */
    uint8_t slot_on;
    uint16_t slot_s;                                   /* durata di uno slot (30, 60, 120 s) */
    uint8_t slot_par;                                  /* PDX_SLOT_PAR_* */
    /* QSO automatico */
    uint8_t qso_on;
    uint8_t qso_mode;                                  /* PDX_QSO_* */
    uint8_t qso_cq_every;                              /* CQ ogni N slot di TX liberi (1..10) */
    uint8_t qso_tries;                                 /* ripetizioni massime di un passo (1..10) */
    uint8_t rsv2;
} pdx_ext_t;

extern pdx_ext_t pdx_ext;                              /* protetta da pdx_cfg_lock come la configurazione del beacon */

void pdx_ext_defaults(pdx_ext_t *x);
bool pdx_ext_load(void);
bool pdx_ext_save(void);
void pdx_ext_print(void);

/* chiavi: sdlist, wsta, wssid, wspass, mute, muten, muteh, mutetol, gps, gpspin, gpsloc, slot, slots, slotpar, qso,
 * qsomode, qsoevery, qsotries */
bool pdx_ext_key(const char *key);
const char *pdx_ext_set(const char *key, const char *value);
/* {"sd":[..],"sta":..,"ssid":"..","spass":0|1,"mute":..,...}: la password non esce mai */
int pdx_ext_json(char *b, unsigned n);

/* stringa JSON sicura (caratteri stampabili senza virgolette e barre inverse) */
void pdx_json_safe(char *s);
