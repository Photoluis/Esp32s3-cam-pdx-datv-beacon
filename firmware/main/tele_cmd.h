/* ESP32-S3-CAM_PDX DATV Beacon parte 2 - IZ7PDX - GPL-3.0
 * Telecontrollo T2b: dal canale riconosciuto nell'audio del QSO alla risposta e all'esecuzione del comando.
 * Sequenza: decodifica del QSO (Parrot) -> tele_decide() -> riavvio -> risposta con i testi di tele_reply_texts()
 * -> a risposta completa tele_execute() -> passo seguente (ciclo, ascolto, BEACON OFF, riavvio).
 * Lo stato tra i riavvii software sta in RTC (decisione, ultimi toni, tempo dall'accensione); i cambi di configurazione
 * vengono salvati in NVS (beacon e telecontrollo) per restare anche dopo una mancanza di alimentazione. */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "beacon_cfg.h"
#include "tele_audio.h"
#include "tele_cfg.h"

/* esito della decisione */
enum {
    TV_NONE,            /* nessun canale nei toni: QSO normale */
    TV_TELE_OFF,        /* canale riconosciuto ma telecontrollo spento */
    TV_UNASSIGNED,      /* canale senza funzione */
    TV_UNAUTH,          /* nominativo non autorizzato */
    TV_PIN,             /* PIN richiesto e assente nel fornitore SDT */
    TV_QSY_NOT_ARMED,   /* QSY F1-F6 fuori dall'ascolto che segue il menu QSY */
    TV_QSY_UNSET,       /* frequenza F1-F6 non impostata */
    TV_OK               /* comando valido: si risponde e poi si esegue */
};

/* passo dopo la risposta */
enum { TN_CYCLE, TN_LISTEN30, TN_LISTEN_QSY, TN_OFF, TN_RESTART, TN_WIFI };
#define TN_NAMES {"ciclo", "ascolto 30 s", "ascolto QSY", "BEACON OFF", "riavvio", "WIFI SETUP"}

#define TELE_PAGE_LINES 10
typedef struct {
    char cmd1[41], cmd2[41];                  /* righe del comando nella risposta normale ("" = nessuna) */
    char page[TELE_PAGE_LINES][41];           /* monoscopio a pagina (HELP, QSY, STATUS, TEST); '!' = riga evidenziata */
    int page_n;                               /* 0 = risposta normale con il QRK */
} tele_texts_t;

/* all'avvio: azzera lo stato RTC se non è un riavvio software o se non è valido */
void tele_rt_boot(bool sw_reset);
/* prima di ogni riavvio software: accumula il tempo trascorso */
void tele_rt_before_reboot(void);
uint32_t tele_now_s(void);                    /* secondi dall'accensione (sommando i riavvii software) */

/* dopo la decodifica di un QSO: canale, nominativo, autorizzazione; qsy_window = ascolto che segue un menu QSY */
void tele_decide(const char *call, const char *provider, const tele_report_t *tr, bool qsy_window);
int tele_verdict(void);                       /* TV_* dell'ultima decisione (TV_NONE se nessuna) */
bool tele_pending(void);                      /* c'è una decisione da mostrare/eseguire */
void tele_clear(void);
/* testi della risposta: calcolati su copie (nulla cambia finché non si esegue) */
void tele_reply_texts(const pdx_cfg_t *cfg, const char *service, const char *qrk, tele_texts_t *t);
/* esegue il comando (persist = salva in NVS; false per le prove) e cancella la decisione; restituisce TN_* */
int tele_execute(pdx_cfg_t *cfg, bool persist);
/* ritorno automatico alla frequenza base dopo ret_h ore senza comandi; true se la frequenza è cambiata */
bool tele_check_return(pdx_cfg_t *cfg, bool persist);
/* una riga per la seriale */
void tele_decision_line(char *out, unsigned n);
