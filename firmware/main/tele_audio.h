/* ESP32-S3-CAM_PDX DATV Beacon parte 2 - IZ7PDX - GPL-3.0
 * Telecontrollo T1: dall'audio del TS ricevuto dal Parrot al canale CH00-CH20.
 * PAT/PMT -> PID audio (AAC ADTS 0x0F, MPEG audio 0x03/0x04) -> PES integri -> esp_audio_codec -> PCM ->
 * decimatore e riconoscitore di subtone_det.c sul tratto continuo di audio più lungo. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#include "subtone_det.h"

typedef struct {
    uint16_t pmt_pid, audio_pid;
    uint8_t stream_type;                /* 0 = nessun audio nel TS */
    const char *codec;                  /* "AAC", "MPEG", "LATM (non gestito)", "-" */
    uint32_t pes_ok, pes_lost;          /* PES audio decodificati / scartati (pacchetti persi o errati) */
    uint32_t frames_ok, frames_bad;     /* frame audio decodificati / rifiutati dal decodificatore */
    uint32_t segments;                  /* tratti continui di audio */
    uint32_t fs, channels, bitrate;
    float best_s, total_s;              /* audio del tratto analizzato / di tutti i tratti */
    uint32_t ms;                        /* tempo dell'intera analisi */
    st_result_t res;                    /* esito del riconoscitore sul tratto più lungo */
    const char *error;                  /* NULL se l'analisi è arrivata al riconoscitore */
} tele_report_t;

/* ts: np pacchetti da 188 byte; ok: esito del CRC di ciascuno (0 = errato), può essere NULL */
bool tele_from_ts(const uint8_t *ts, const uint8_t *ok, uint32_t np, tele_report_t *rep);
/* una riga leggibile con l'esito (per la seriale e il registro) */
void tele_report_line(const tele_report_t *r, char *out, unsigned n);
