/* ESP32-S3-CAM_PDX DATV Beacon parte 2 - IZ7PDX - GPL-3.0
 * Correzione del quarzo da 40 MHz (15/11/2026, prova sulla DevKitC-1 a +28 ppm): l'S3 ricava dal quarzo sia il LO di
 * trasmissione sia quello di ricezione, quindi lo stesso errore sposta la TX e l'ascolto del Parrot.
 * Errore stimato del quarzo in ppm (positivo = la scheda trasmette più in alto del dovuto):
 *     e(T) = p0 + c1 (T - Tref) + c2 (T - Tref)^2       T = temperatura del chip (sensore interno)
 * La frequenza programmata nel PLL è f_vera / (1 + e/1e6): si corregge a ogni sintonia (inizio di ogni segmento del
 * beacon, ogni occhiata del Parrot). Dentro un segmento la deriva non si segue (cambiare il PLL in TX = salto di fase).
 * Configurazione in NVS (spazio "beacon", chiave "xtal"), separata da quella del beacon; di fabbrica tutto a 0. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define PDX_XTAL_VERSION 1
#define PDX_XTAL_PPM_MAX 100.0f

typedef struct {
    uint16_t version;
    uint8_t on;                   /* 0 = nessuna correzione */
    uint8_t reserved;
    float p0;                     /* ppm a Tref */
    float c1;                     /* ppm/°C */
    float c2;                     /* ppm/°C^2 */
    float tref;                   /* °C */
} pdx_xtal_t;

extern pdx_xtal_t pdx_xtal;

bool pdx_xtal_load(void);
bool pdx_xtal_save(void);
void pdx_xtal_print(void);

float pdx_xtal_temp(void);        /* temperatura del chip (letta al massimo una volta al secondo), NAN se assente */
float pdx_xtal_ppm(void);         /* errore stimato adesso (0 se spenta) */
/* correzione in Hz da sommare alla frequenza vera per ottenere quella da programmare (negativa se il quarzo è veloce) */
int32_t pdx_xtal_corr_hz(uint64_t f_hz);

/* chiavi: xtal (on/off), xtalp0, xtalc1, xtalc2, xtaltref */
bool pdx_xtal_key(const char *key);
const char *pdx_xtal_set(const char *key, const char *value);
int pdx_xtal_json(char *b, unsigned n);   /* {"on":..,"p0":..,"c1":..,"c2":..,"tref":..,"t":..,"ppm":..,"hz":..} */
