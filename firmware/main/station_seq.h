/* ESP32-S3-CAM_PDX DATV Beacon parte 2 - IZ7PDX - GPL-3.0
 * Sequencer della stazione: 5 uscite per relè esterni (interfaccia optoisolata) che seguono TX e RX.
 *   K1 PTT IN    GPIO1   uscita dell'ESP verso l'ingresso del PA (TX) / verso la ricezione (RX)
 *   K2 PTT OUT   GPIO42  antenna verso l'uscita del PA (TX) / verso i preamplificatori (RX)
 *   K3 PREAMP 1  GPIO41  acceso solo in RX
 *   K4 PREAMP 2  GPIO47  acceso solo in RX
 *   K5 EXTRA     GPIO21  modo TX (es. alimentazione del PA: ultimo ad accendersi, primo a spegnersi) o RX
 * Uscite attive ALTE. A riposo (pin bassi, scheda spenta o in riavvio con il pull-down esterno) la stazione deve essere
 * in RX con il PA spento: per questo il livello attivo basso non è previsto.
 * RX -> TX: preamplificatori spenti, d1, K2, d2, K1, d3, K5 (modo TX), d4, poi la RF.
 * TX -> RX: (RF già spenta) K5, d3, K1, d2, K2, d1, preamplificatori accesi. Il ritorno in RX avviene "hang" ms dopo la
 * fine della TX (le TX a pezzi non fanno battere i relè); subito con pdx_seq_rx_now() (ricezione, riavvio).
 * Configurazione in NVS (spazio "beacon", chiave "seq"), separata da quella del beacon. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define PDX_SEQ_VERSION 1
#define PDX_SEQ_N       5
#define PDX_SEQ_D_MAX   1000u     /* ms per ogni ritardo */
#define PDX_SEQ_HANG_MAX 3000u

enum { PDX_SEQ_K5_TX, PDX_SEQ_K5_RX };

typedef struct {
    uint16_t version;
    uint8_t on;                   /* 0 = sequencer spento: uscite sempre basse */
    uint8_t en;                   /* bit 0..4 = K1..K5 usati */
    uint8_t k5_mode;              /* PDX_SEQ_K5_TX / PDX_SEQ_K5_RX */
    uint8_t reserved[3];
    uint16_t d_ms[4];             /* d1..d4 */
    uint16_t hang_ms;             /* attesa dopo la fine della TX prima del ritorno in RX */
    uint16_t reserved2;
} pdx_seq_t;

extern pdx_seq_t pdx_seq;

void pdx_seq_early_init(void);    /* subito all'avvio: pin in uscita, tutti bassi (RX, preamplificatori spenti) */
bool pdx_seq_load(void);          /* poi: configurazione da NVS e stato RX (preamplificatori accesi se usati) */
bool pdx_seq_save(void);
void pdx_seq_defaults(pdx_seq_t *s);
void pdx_seq_print(void);

void pdx_seq_tx(void);            /* bloccante: sequenza RX -> TX completa (da chiamare prima della RF) */
void pdx_seq_tx_end(void);        /* non bloccante: RX dopo l'attesa "hang" (da chiamare dopo la RF) */
void pdx_seq_rx_now(void);        /* bloccante: RX subito (ricezione, prove) */
uint8_t pdx_seq_outputs(void);    /* bit 0..4 = livello attuale di K1..K5 */
bool pdx_seq_is_tx(void);

/* chiavi: seq, seqen1..seqen5 (on/off), seqk5 (tx/rx), seqd1..seqd4 (ms), seqhang (ms) */
bool pdx_seq_key(const char *key);
const char *pdx_seq_set(const char *key, const char *value);
int pdx_seq_json(char *b, unsigned n);  /* {"on":..,"en":[..],"k5":"tx","d":[..],"hang":..,"out":[..],"gpio":[..]} */
