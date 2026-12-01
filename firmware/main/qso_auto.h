/* ESP32-S3-CAM_PDX DATV Beacon parte 2 - IZ7PDX - GPL-3.0
 * QSO automatico tra beacon negli slot sincronizzati (30/11/2026), sequenza come FT8. Il messaggio viaggia nel nome
 * del fornitore della SDT (il ricevitore del Parrot lo legge senza decodificare il video), il mittente è il nome del
 * servizio (QRZ):
 *     QSO CQ <loc>            chiamata generale
 *     QSO <dx> <rpt> <loc>    risposta al CQ con il rapporto (MER in dB, es. +12)
 *     QSO <dx> R<rpt>         rapporto ricevuto, il mio per te
 *     QSO <dx> RR73           tutto ricevuto: QSO valido
 *     QSO <dx> 73             saluti finali
 * Ogni passo si ripete al massimo N volte se dall'altra parte non arriva la risposta attesa, poi si abbandona.
 * Stato in RTC_NOINIT (il beacon si riavvia tra TX e RX), registro degli ultimi 16 QSO in NVS (chiave "qsolog"). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

enum { QM_NONE, QM_CQ, QM_RPT, QM_R, QM_RR73, QM_73 };

typedef struct {
    int type;                         /* QM_* */
    char to[16];                      /* destinatario (vuoto per CQ) */
    int rpt;                          /* rapporto (QM_RPT, QM_R) */
    char loc[7];                      /* locatore (QM_CQ, QM_RPT) */
} qso_msg_t;

/* testo del fornitore SDT -> messaggio; false se non è un messaggio di QSO */
bool qso_parse(const char *provider, qso_msg_t *m);
/* messaggio -> testo per il fornitore SDT (al massimo 39 caratteri) */
void qso_format(const qso_msg_t *m, char *out, unsigned n);

void qso_boot(void);                  /* all'avvio: stato portato dal riavvio (altrimenti a riposo) */
void qso_before_reboot(void);
void qso_reset(void);                 /* a riposo, nessun corrispondente */

/* slot di TX: messaggio da trasmettere (false = nessun QSO in corso: si trasmette il beacon normale, o niente se
 * Parrot Muto). my_call/my_loc del beacon, cq/cq_every dalla configurazione */
bool qso_tx(const char *my_loc, bool cq, unsigned cq_every, qso_msg_t *out);
/* slot di RX finito: from = QRZ letto (NULL se nessun segnale decodificato), provider = fornitore SDT, mer = MER
 * misurato (dB). max_tries dalla configurazione. Restituisce true se è cambiato qualcosa da dire nel registro. */
void qso_rx(const char *my_call, const char *from, const char *provider, float mer, unsigned max_tries);
/* riga di stato ("QSO con IK7XXX: invio R+12 (tentativo 2/4)" o "a riposo") */
void qso_state_text(char *out, unsigned n);
const char *qso_dx(void);             /* corrispondente attuale ("" se nessuno) */

/* registro */
typedef struct {
    uint32_t unix_s;
    char call[12];
    char loc[7];
    int8_t sent, rcvd;                /* rapporti dati e ricevuti */
} qso_log_t;
#define QSO_LOG_N 16
int qso_log_json(char *b, unsigned n);  /* [{"t":..,"call":"..","loc":"..","s":..,"r":..},...] dal più recente */
void qso_log_print(void);
bool qso_log_clear(void);
