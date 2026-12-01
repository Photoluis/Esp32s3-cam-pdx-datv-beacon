/* ESP32-S3-CAM_PDX DATV Beacon parte 2 - IZ7PDX - GPL-3.0
 * microSD della scheda (fasi 2a/2b/2c, 30/11/2026): montaggio FAT, informazioni ed elenco dei monoscopi
 * PDXES001 nella cartella /beacon. Bus SDMMC a 1 bit: CMD 38, CLK 39, D0 40 (schede ESP32-S3 CAM tipo Freenove). */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define PDX_SD_MOUNT "/sd"
#define PDX_SD_DIR   "/sd/beacon"
#define PDX_SD_MAX_FILES 32
#define PDX_SD_FILE_MAX  (4u * 1024u * 1024u)   /* un monoscopio dalla SD sta tutto in PSRAM durante la TX */

typedef struct {
    char name[64];          /* nome del file nella cartella /beacon */
    uint32_t size;          /* byte */
    bool valid;             /* intestazione PDXES001 coerente */
    char desc[80];          /* "etichetta, H.265, loop 19.2 s" oppure il motivo dello scarto */
} pdx_sd_file_t;

/* formatta la microSD in FAT32 (cancella tutto) e crea /beacon; NULL se va bene. Solo dal comando SDFORMAT CONFERMO */
const char *pdx_sd_format(void);
/* monta la scheda se non è già montata (mai formattare); NULL se va bene, altrimenti il motivo */
const char *pdx_sd_mount(void);
bool pdx_sd_mounted(void);
/* capacità e spazio libero in MB (dopo un montaggio riuscito) */
void pdx_sd_space(uint32_t *total_mb, uint32_t *free_mb, char *card, size_t card_n);
/* elenco dei .bin di /beacon (al massimo max); restituisce quanti ne ha scritti, -1 se la scheda non è montabile */
int pdx_sd_list(pdx_sd_file_t *out, int max);
/* stampa sulla seriale scheda, spazio e elenco (comando SDINFO) */
void pdx_sd_print(void);

/* fase 2b: il monoscopio name di /beacon letto in un buffer in PSRAM e verificato; NULL se non va (desc = motivo,
 * altrimenti la descrizione). Il buffer resta valido fino al caricamento seguente o a pdx_sd_release() */
const uint8_t *pdx_sd_load(const char *name, uint32_t *size, char *desc, size_t dn);
void pdx_sd_release(void);
/* fase 2c: caricamento dalla dashboard (file temporaneo, verificato, poi rinominato) e cancellazione */
const char *pdx_sd_write_begin(const char *name, uint32_t total);
const char *pdx_sd_write(const uint8_t *d, uint32_t n);
const char *pdx_sd_write_end(bool ok, char *desc, size_t dn);
const char *pdx_sd_delete(const char *name);
/* {"ok":true,"card":"SP64G","mb":..,"free":..,"max":..,"files":[{"name":..,"size":..,"ok":..,"desc":..}]} */
int pdx_sd_json(char *b, unsigned n);
