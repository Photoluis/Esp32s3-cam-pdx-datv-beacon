/* ESP32-S3-CAM_PDX DATV Beacon parte 2 - IZ7PDX - GPL-3.0
 * Telecontrollo: riconoscitore delle coppie di toni sub-audio (porting in C di tools/subtone/subtone.py, regole T1).
 * C portabile, senza allocazioni: l'audio entra a qualsiasi frequenza di campionamento (48 kHz per l'AAC DATV),
 * passa nel FIR a 300 Hz calcolato solo nei punti d'uscita e viene decimato a circa 1 kHz; poi Goertzel sui 7 toni. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define ST_NTONES   7
#define ST_NCH      21                  /* CH00..CH20 = coppie (0,1),(0,2)..(5,6) */
#define ST_NTAPS    481
#define ST_LOW_MAX  4096                /* campioni a ~1 kHz conservati: fino a ~4 s */
#define ST_MIN_S    0.9f                /* audio minimo per decidere (T1: 1,0 s regge come 1,9 s; il FIR ne consuma 10 ms) */

extern const float st_tones_hz[ST_NTONES];

typedef struct {
    float taps[ST_NTAPS];               /* FIR già ribaltato */
    float ring[ST_NTAPS];
    uint32_t fs, decim, filled, pos, since;
    float fs_low;
    float low[ST_LOW_MAX];
    uint32_t nlow;
} st_decim_t;

typedef struct {
    int channel;                        /* 0..20, -1 = nessuno */
    float snr_db[ST_NTONES], level_dbfs[ST_NTONES];
    float half_db[2];                   /* S/N minimo dei due toni in ciascuna metà (se valutato) */
    float seconds;                      /* audio analizzato */
    const char *reason;
} st_result_t;

/* prepara il decimatore per fs Hz (8000..96000); false se fs non è gestibile */
bool st_decim_init(st_decim_t *d, uint32_t fs);
/* aggiunge n campioni (float in -1..1); i campioni a ~1 kHz si accumulano in d->low (oltre ST_LOW_MAX si scartano) */
void st_decim_push(st_decim_t *d, const float *x, uint32_t n);
void st_decim_push_s16(st_decim_t *d, const int16_t *x, uint32_t n, uint32_t channels);
/* riconoscimento su y (n campioni a fs_low Hz) */
void st_detect(const float *y, uint32_t n, float fs_low, st_result_t *r);
void st_channel_tones(int ch, int *a, int *b);
