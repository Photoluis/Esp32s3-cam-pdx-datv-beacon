/* ESP32-S3-CAM_PDX DATV Beacon parte 2 - IZ7PDX - GPL-3.0
 * microSD: vedi sd_store.h. Scritture: SDFORMAT CONFERMO (FAT32 + /beacon), caricamento e cancellazione dei .bin di
 * /beacon dalla dashboard (sempre con un file temporaneo verificato prima di prendere il nome definitivo). */
#include "sd_store.h"

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include "driver/sdmmc_host.h"
#include "esp_heap_caps.h"
#include "esp_vfs_fat.h"
#include "ff.h"
#include "sdmmc_cmd.h"
#include "ts_mux.h"

#define SD_PIN_CMD 38
#define SD_PIN_CLK 39
#define SD_PIN_D0  40

static sdmmc_card_t *card;

bool pdx_sd_mounted(void) { return card != NULL; }

/* scheda tolta e rimessa (30/11: SDINFO dava "sdmmc_read_sectors failed 0x107"): se la scheda montata non risponde più
 * si smonta, così il montaggio seguente riparte da capo */
static void check_alive(void)
{
    if (!card) return;
    if (sdmmc_get_status(card) == ESP_OK) return;
    printf("SD la scheda non risponde (tolta o sostituita?): smontata, nuovo montaggio\n");
    esp_vfs_fat_sdcard_unmount(PDX_SD_MOUNT, card);
    card = NULL;
}

/* fmt = true solo da pdx_sd_format(): se il montaggio fallisce (exFAT, NTFS, scheda vergine) la scheda viene formattata */
static const char *mount_with(bool fmt)
{
    if (card) return NULL;
    sdmmc_host_t host = SDMMC_HOST_DEFAULT();
    host.max_freq_khz = SDMMC_FREQ_DEFAULT;              /* 20 MHz: basta e regge cablaggi corti non perfetti */
    sdmmc_slot_config_t slot = SDMMC_SLOT_CONFIG_DEFAULT();
    slot.width = 1;
    slot.clk = SD_PIN_CLK;
    slot.cmd = SD_PIN_CMD;
    slot.d0 = SD_PIN_D0;
    slot.flags |= SDMMC_SLOT_FLAG_INTERNAL_PULLUP;
    const esp_vfs_fat_sdmmc_mount_config_t mc = {
        .format_if_mount_failed = fmt,                    /* di norma mai: sulla scheda ci sono i file dell'utente */
        .max_files = 2,
        .allocation_unit_size = 32 * 1024,                /* cluster da 32 KB, come Windows per FAT32 sopra 32 GB */
    };
    const esp_err_t e = esp_vfs_fat_sdmmc_mount(PDX_SD_MOUNT, &host, &slot, &mc, &card);
    if (e == ESP_OK) return NULL;
    card = NULL;
    if (e == ESP_FAIL) return "file system non FAT32 (exFAT o NTFS?): formattare la microSD in FAT32";
    if (e == ESP_ERR_TIMEOUT || e == ESP_ERR_INVALID_RESPONSE) return "nessuna scheda (o pin diversi)";
    static char m[48];
    snprintf(m, sizeof(m), "errore 0x%x", (unsigned)e);
    return m;
}

const char *pdx_sd_mount(void)
{
    check_alive();
    return mount_with(false);
}

const char *pdx_sd_format(void)
{
    if (card) {                                           /* già FAT: formattazione esplicita */
        if (esp_vfs_fat_sdcard_format(PDX_SD_MOUNT, card) != ESP_OK) return "formattazione fallita";
    } else {
        const char *why = mount_with(true);               /* il montaggio fallito formatta in FAT32 (exFAT spento) */
        if (why) return why;
    }
    if (mkdir(PDX_SD_DIR, 0775) && errno != EEXIST) return "cartella /beacon non creata";
    return NULL;
}

void pdx_sd_space(uint32_t *total_mb, uint32_t *free_mb, char *name, size_t name_n)
{
    *total_mb = *free_mb = 0;
    if (name_n) name[0] = 0;
    if (!card) return;
    *total_mb = (uint32_t)((uint64_t)card->csd.capacity * card->csd.sector_size / (1024u * 1024u));
    if (name_n) snprintf(name, name_n, "%.8s", card->cid.name);
    FATFS *fs;
    DWORD clusters;
    if (f_getfree("0:", &clusters, &fs) == FR_OK)
        *free_mb = (uint32_t)((uint64_t)clusters * fs->csize * 512u / (1024u * 1024u));
}

static void describe(const pdx_es_header_t *h, char *desc, size_t n)
{
    char label[37];
    snprintf(label, sizeof(label), "%.36s", h->label);
    snprintf(desc, n, "%s, %s, loop %.1f s", label, h->vtype == 0x24 ? "H.265" : "H.264", h->loop_ticks / 90000.0);
    for (char *p = desc; *p; p++) if (*p < 32 || *p > 126 || *p == '"' || *p == '\\') *p = '_';   /* sicuro nel JSON */
}

/* lo stesso controllo su un file già in memoria (prima della TX) */
static bool check_mem(const uint8_t *d, uint32_t size, char *desc, size_t n)
{
    if (size < sizeof(pdx_es_header_t)) { snprintf(desc, n, "file troppo corto"); return false; }
    pdx_es_header_t h;
    memcpy(&h, d, sizeof(h));
    if (memcmp(h.magic, "PDXES001", 8)) { snprintf(desc, n, "non è un monoscopio PDXES001"); return false; }
    if (!h.nunits || h.data_off < 64u + 16u * h.nunits || h.data_off > size) { snprintf(desc, n, "intestazione non valida"); return false; }
    if (h.vtype != 0x24 && h.vtype != 0x1B) { snprintf(desc, n, "video né H.265 né H.264"); return false; }
    for (uint32_t i = 0; i < h.nunits; i++) {
        pdx_es_unit_t u;
        memcpy(&u, d + 64 + 16u * i, sizeof(u));
        if (h.data_off + u.off + u.len > size || u.pts >= h.loop_ticks) { snprintf(desc, n, "tabella non valida (file troncato?)"); return false; }
    }
    describe(&h, desc, n);
    return true;
}

/* intestazione e tabella delle unità lette dal file: stesse regole di media_store.c */
static bool check_file(const char *path, uint32_t size, char *desc, size_t n)
{
    FILE *f = fopen(path, "rb");
    if (!f) { snprintf(desc, n, "non leggibile"); return false; }
    pdx_es_header_t h;
    bool ok = fread(&h, 1, sizeof(h), f) == sizeof(h);
    if (!ok || memcmp(h.magic, "PDXES001", 8)) { fclose(f); snprintf(desc, n, "non è un monoscopio PDXES001"); return false; }
    if (!h.nunits || h.data_off < 64u + 16u * h.nunits || h.data_off > size) {
        fclose(f); snprintf(desc, n, "intestazione non valida"); return false;
    }
    if (h.vtype != 0x24 && h.vtype != 0x1B) { fclose(f); snprintf(desc, n, "video né H.265 né H.264"); return false; }
    ok = fseek(f, 64, SEEK_SET) == 0;
    for (uint32_t i = 0; ok && i < h.nunits; i++) {
        pdx_es_unit_t u;
        if (fread(&u, 1, sizeof(u), f) != sizeof(u) || h.data_off + u.off + u.len > size || u.pts >= h.loop_ticks) ok = false;
    }
    fclose(f);
    if (!ok) { snprintf(desc, n, "tabella non valida (file troncato?)"); return false; }
    describe(&h, desc, n);
    return true;
}

int pdx_sd_list(pdx_sd_file_t *out, int max)
{
    if (pdx_sd_mount()) return -1;
    DIR *d = opendir(PDX_SD_DIR);
    if (!d) return 0;                                       /* cartella assente: nessun file */
    int n = 0;
    struct dirent *e;
    char path[sizeof(PDX_SD_DIR) + 2 + 255];
    while (n < max && (e = readdir(d))) {
        const size_t len = strlen(e->d_name);
        if (len < 5 || len >= sizeof(out[n].name) || strcasecmp(e->d_name + len - 4, ".bin")) continue;
        snprintf(path, sizeof(path), "%s/%s", PDX_SD_DIR, e->d_name);
        struct stat st;
        if (stat(path, &st) || !S_ISREG(st.st_mode)) continue;
        pdx_sd_file_t *f = &out[n++];
        snprintf(f->name, sizeof(f->name), "%s", e->d_name);
        for (char *p = f->name; *p; p++) if (*p < 32 || *p > 126 || *p == '"' || *p == '\\') *p = '_';
        f->size = (uint32_t)st.st_size;
        f->valid = check_file(path, f->size, f->desc, sizeof(f->desc));
    }
    closedir(d);
    return n;
}

void pdx_sd_print(void)
{
    const char *why = pdx_sd_mount();
    if (why) { printf("SD ERR %s\n", why); return; }
    uint32_t tot, fr;
    char name[12];
    pdx_sd_space(&tot, &fr, name, sizeof(name));
    printf("SD scheda %s, %u MB, liberi %u MB, %s\n", name, (unsigned)tot, (unsigned)fr,
           card->ocr & (1u << 30) ? "SDHC/SDXC" : "SDSC");
    pdx_sd_file_t *files = heap_caps_malloc(PDX_SD_MAX_FILES * sizeof(*files), MALLOC_CAP_SPIRAM);   /* non in RAM interna */
    if (!files) { printf("SD ERR memoria\n"); return; }
    const int n = pdx_sd_list(files, PDX_SD_MAX_FILES);
    if (n <= 0) printf("SD nessun .bin in %s\n", PDX_SD_DIR);
    for (int i = 0; i < n; i++)
        printf("SD %2d %s %s  %.2f MB  %s\n", i + 1, files[i].valid ? "OK " : "NO ", files[i].name,
               files[i].size / 1048576.0, files[i].desc);
    heap_caps_free(files);
}

/* ------------------------------------------------------------------------------------------------ fasi 2b/2c */

static bool name_ok(const char *s)
{
    const size_t n = strlen(s);
    if (n < 5 || n > 47 || strcasecmp(s + n - 4, ".bin")) return false;
    for (size_t i = 0; i < n; i++)
        if (s[i] < 32 || s[i] > 126 || s[i] == '"' || s[i] == '\\' || s[i] == '/' || s[i] == '|' || s[i] == ':' ||
            s[i] == '*' || s[i] == '?' || s[i] == '<' || s[i] == '>') return false;
    return true;
}

static uint8_t *load_buf;
static uint32_t load_cap;

const uint8_t *pdx_sd_load(const char *name, uint32_t *size, char *desc, size_t dn)
{
    *size = 0;
    if (dn) desc[0] = 0;
    if (!name_ok(name)) { snprintf(desc, dn, "nome non valido"); return NULL; }
    const char *why = pdx_sd_mount();
    if (why) { snprintf(desc, dn, "%s", why); return NULL; }
    char path[sizeof(PDX_SD_DIR) + 2 + 48];
    snprintf(path, sizeof(path), "%s/%s", PDX_SD_DIR, name);
    struct stat st;
    if (stat(path, &st) || !S_ISREG(st.st_mode)) { snprintf(desc, dn, "file assente"); return NULL; }
    if (st.st_size > PDX_SD_FILE_MAX) { snprintf(desc, dn, "file oltre %u MB", (unsigned)(PDX_SD_FILE_MAX >> 20)); return NULL; }
    /* un solo buffer in PSRAM, tenuto per i file seguenti (allocarlo e liberarlo ogni volta frammenta la PSRAM) */
    if (!load_buf || load_cap < (uint32_t)st.st_size) {
        heap_caps_free(load_buf);
        load_cap = ((uint32_t)st.st_size + 0xFFFFu) & ~0xFFFFu;
        load_buf = heap_caps_malloc(load_cap, MALLOC_CAP_SPIRAM);
        if (!load_buf) { load_cap = 0; snprintf(desc, dn, "memoria PSRAM insufficiente"); return NULL; }
    }
    FILE *f = fopen(path, "rb");
    if (!f) { snprintf(desc, dn, "non leggibile"); return NULL; }
    const size_t got = fread(load_buf, 1, (size_t)st.st_size, f);
    fclose(f);
    if (got != (size_t)st.st_size) { snprintf(desc, dn, "lettura incompleta"); return NULL; }
    if (!check_mem(load_buf, (uint32_t)got, desc, dn)) return NULL;
    *size = (uint32_t)got;
    return load_buf;
}

void pdx_sd_release(void)
{
    heap_caps_free(load_buf);
    load_buf = NULL;
    load_cap = 0;
}

static FILE *up_f;
static char up_tmp[sizeof(PDX_SD_DIR) + 16], up_name[48];
static uint32_t up_total, up_done;

const char *pdx_sd_write_begin(const char *name, uint32_t total)
{
    if (up_f) { fclose(up_f); up_f = NULL; remove(up_tmp); }
    if (!name_ok(name)) return "nome non valido: .bin, al massimo 47 caratteri, senza caratteri speciali";
    if (total < 64 || total > PDX_SD_FILE_MAX) return "dimensione non valida (massimo 4 MB)";
    const char *why = pdx_sd_mount();
    if (why) return why;
    uint32_t tot, fr;
    pdx_sd_space(&tot, &fr, NULL, 0);
    if ((uint64_t)fr * 1048576u < (uint64_t)total + 1048576u) return "microSD piena";
    mkdir(PDX_SD_DIR, 0775);
    snprintf(up_tmp, sizeof(up_tmp), "%s/upload.tmp", PDX_SD_DIR);
    snprintf(up_name, sizeof(up_name), "%s", name);
    up_f = fopen(up_tmp, "wb");
    if (!up_f) return "file temporaneo non creato";
    up_total = total;
    up_done = 0;
    return NULL;
}

const char *pdx_sd_write(const uint8_t *d, uint32_t n)
{
    if (!up_f) return "nessun caricamento in corso";
    if (up_done + n > up_total) return "dati oltre la dimensione annunciata";
    if (fwrite(d, 1, n, up_f) != n) return "scrittura sulla microSD fallita";
    up_done += n;
    return NULL;
}

const char *pdx_sd_write_end(bool ok, char *desc, size_t dn)
{
    if (!up_f) return "nessun caricamento in corso";
    const bool closed = fclose(up_f) == 0;
    up_f = NULL;
    if (!ok || !closed || up_done != up_total) { remove(up_tmp); return closed ? "caricamento incompleto" : "chiusura del file fallita"; }
    if (!check_file(up_tmp, up_total, desc, dn)) { remove(up_tmp); return "il file non è un monoscopio .bin valido"; }
    char path[sizeof(PDX_SD_DIR) + 2 + 48];
    snprintf(path, sizeof(path), "%s/%s", PDX_SD_DIR, up_name);
    remove(path);                                          /* stesso nome: il nuovo sostituisce il vecchio */
    if (rename(up_tmp, path)) { remove(up_tmp); return "rinomina fallita"; }
    return NULL;
}

const char *pdx_sd_delete(const char *name)
{
    if (!name_ok(name)) return "nome non valido";
    const char *why = pdx_sd_mount();
    if (why) return why;
    char path[sizeof(PDX_SD_DIR) + 2 + 48];
    snprintf(path, sizeof(path), "%s/%s", PDX_SD_DIR, name);
    return remove(path) ? "file non trovato" : NULL;
}

int pdx_sd_json(char *b, unsigned n)
{
    const char *why = pdx_sd_mount();
    if (why) return snprintf(b, n, "{\"ok\":false,\"why\":\"%s\",\"files\":[]}", why);
    uint32_t tot, fr;
    char cn[12];
    pdx_sd_space(&tot, &fr, cn, sizeof(cn));
    pdx_sd_file_t *files = heap_caps_malloc(PDX_SD_MAX_FILES * sizeof(*files), MALLOC_CAP_SPIRAM);
    if (!files) return snprintf(b, n, "{\"ok\":false,\"why\":\"memoria\",\"files\":[]}");
    const int cnt = pdx_sd_list(files, PDX_SD_MAX_FILES);
    for (char *p = cn; *p; p++) if (*p < 32 || *p > 126 || *p == '"' || *p == '\\') *p = '_';
    int k = snprintf(b, n, "{\"ok\":true,\"card\":\"%s\",\"mb\":%u,\"free\":%u,\"max\":%u,\"files\":[", cn,
                     (unsigned)tot, (unsigned)fr, (unsigned)PDX_SD_FILE_MAX);
    for (int i = 0; i < cnt && (unsigned)k + 200 < n; i++)
        k += snprintf(b + k, n - k, "%s{\"name\":\"%s\",\"size\":%u,\"ok\":%s,\"desc\":\"%s\"}", i ? "," : "",
                      files[i].name, (unsigned)files[i].size, files[i].valid ? "true" : "false", files[i].desc);
    k += snprintf(b + k, n - k, "]}");
    heap_caps_free(files);
    return k;
}
