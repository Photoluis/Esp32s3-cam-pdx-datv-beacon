/* ESP32-S3-CAM_PDX DATV Beacon parte 2 - IZ7PDX - GPL-3.0
 * Telecontrollo T2a: configurazione (NVS, spazio "beacon", chiave "tele", separata dalla configurazione del beacon
 * così il ritorno alla v1.2.0 non perde nulla): abbinamento canale -> funzione, nominativi autorizzati, frequenze
 * F1-F6 per il QSY, ritorno automatico alla frequenza base, PIN facoltativo, configurazione "sicura" (chiave "safe"). */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "beacon_cfg.h"

#define PDX_TELE_VERSION 1
#define PDX_TELE_WIFI_S 600          /* WIFI SETUP: access point acceso per 10 minuti (si allunga col telefono collegato) */
#define PDX_TELE_MIG_WIFI 0x01       /* reserved[0]: CH19 libero gia' passato a WIFI SETUP (configurazioni T2a/T2b) */
#define PDX_TELE_CH      21       /* CH00..CH20 */
#define PDX_TELE_CALLS   10
#define PDX_TELE_QSY     6        /* F1..F6 */
#define PDX_TELE_QSY_WINDOW_S 120 /* dopo un CH03 (menu QSY) i canali QSY F1-F6 valgono per 120 s */

/* funzioni dei canali (l'ordine è quello salvato in NVS: aggiungere solo in fondo) */
enum {
    PDX_TF_NONE, PDX_TF_HELP, PDX_TF_RESUME, PDX_TF_OFF, PDX_TF_QSY_MENU,
    PDX_TF_QSY1, PDX_TF_QSY2, PDX_TF_QSY3, PDX_TF_QSY4, PDX_TF_QSY5, PDX_TF_QSY6,
    PDX_TF_LVL_DOWN, PDX_TF_LVL_UP, PDX_TF_SR_NEXT, PDX_TF_STATUS, PDX_TF_MONO_STD, PDX_TF_MONO_USR,
    PDX_TF_CAM, PDX_TF_SAFE, PDX_TF_REBOOT, PDX_TF_TEST, PDX_TF_WIFI,
    PDX_TF_N
};

typedef struct {
    uint16_t version;
    uint8_t enabled;                          /* 0 = i toni si riconoscono ma nessun comando viene eseguito */
    uint8_t ret_h;                            /* ritorno alla frequenza base dopo N ore senza comandi (0 = mai) */
    uint8_t ch_fn[PDX_TELE_CH];               /* PDX_TF_* per ogni canale */
    uint8_t reserved[3];
    char calls[PDX_TELE_CALLS][12];           /* nominativi base autorizzati ("" = libero) */
    uint32_t qsy_khz[PDX_TELE_QSY];           /* frequenze IF F1-F6, kHz (0 = non impostata) */
    char pin[9];                              /* PIN nel fornitore SDT del corrispondente ("" = non richiesto) */
    uint8_t off;                              /* 1 = BEACON OFF dal telecontrollo: niente ciclo, solo ascolto */
    uint16_t cam_saved_s;                     /* durata della camera prima di un CAMERA OFF da remoto */
    uint32_t base_khz;                        /* frequenza prima del primo QSY (0 = nessun QSY attivo) */
} pdx_tele_t;

extern pdx_tele_t pdx_tele;                   /* configurazione in uso (protetta da pdx_cfg_lock come quella del beacon) */

void pdx_tele_defaults(pdx_tele_t *t);
bool pdx_tele_load(void);                     /* false = nessuna configurazione salvata (restano i predefiniti) */
bool pdx_tele_save(void);
void pdx_tele_print(void);
/* chiavi: tele, toff, tret, tpin, tch0..tch20, tcall0..tcall9, tqsy1..tqsy6; NULL se riuscito, altrimenti il motivo.
 * pdx_tele_key() dice se una chiave è del telecontrollo (per /api/set e SET) */
bool pdx_tele_key(const char *key);
const char *pdx_tele_set(const char *key, const char *value);
int pdx_tele_json(char *b, unsigned n);       /* {"on":..,"ret":..,"ch":[..],"calls":[..],"qsy":[..],"pin":0|1,"safe":..} */

const char *pdx_tele_fn_id(int fn);           /* "help", "qsy1"... */
const char *pdx_tele_fn_label(int fn);        /* testo corto per il monoscopio di aiuto: "HELP", "QSY F1"... */
/* nominativo base: il pezzo tra le "/" con lettere e cifre più lungo (IZ7PDX/P -> IZ7PDX, EA/IZ7PDX -> IZ7PDX) */
void pdx_tele_base_call(const char *call, char *out, unsigned n);
bool pdx_tele_authorized(const char *call);

/* configurazione "sicura" del beacon per il canale SAFE: la configurazione applicata salvata a parte */
bool pdx_tele_safe_store(const pdx_cfg_t *c);
bool pdx_tele_safe_load(pdx_cfg_t *c);
