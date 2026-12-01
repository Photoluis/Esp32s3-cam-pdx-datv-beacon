/* ESP32-S3-CAM_PDX DATV Beacon parte 2 - IZ7PDX - GPL-3.0
 * Ora UTC per gli slot sincronizzati (30/11/2026): dal GPS (NEO-6M, frasi NMEA RMC/GGA a 9600 baud su un GPIO, UART1)
 * oppure da NTP con il Wi-Fi cliente. Il beacon si riavvia a ogni passaggio TX <-> RX: l'ora attraversa il riavvio in
 * RTC_NOINIT, e il tempo del riavvio si misura con i cicli grezzi del contatore RTC (che il riavvio software non azzera).
 * Precisione: GPS circa +-0,15 s (inizio della raffica NMEA), NTP qualche decina di ms; tra due sincronizzazioni conta
 * il quarzo da 40 MHz (pochi ppm). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* WEB = orologio del telefono o del PC che ha aperto la dashboard (quando mancano GPS e NTP) */
enum { PDX_TSRC_NONE, PDX_TSRC_GPS, PDX_TSRC_NTP, PDX_TSRC_CARRY, PDX_TSRC_WEB };

void pdx_time_init(void);                      /* all'avvio: ora portata attraverso il riavvio, se c'è */
int64_t pdx_time_us(void);                     /* UTC in microsecondi dal 1970, 0 = ora sconosciuta */
int pdx_time_src(void);                        /* PDX_TSRC_*: origine dell'ultima sincronizzazione */
const char *pdx_time_src_name(void);
int32_t pdx_time_age_s(void);                  /* secondi dall'ultima sincronizzazione vera (GPS o NTP), -1 = mai */
/* ora nota con l'istante del timer a cui si riferisce */
void pdx_time_set(int64_t unix_us, int64_t timer_us, int src);
void pdx_time_before_reboot(void);             /* da chiamare subito prima di esp_restart */
/* "2026-11-30 21:04:05" (UTC) o "--" */
void pdx_time_fmt(char *out, unsigned n);

/* GPS su UART1 (solo ricezione: TX del GPS -> pin dell'ESP); avviato una volta */
bool pdx_gps_start(int pin);
typedef struct {
    bool seen;                                 /* frasi NMEA valide ricevute */
    bool fix;                                  /* RMC con stato A */
    int sats;                                  /* satelliti in uso (GGA) */
    double lat, lon;
    char loc[7];                               /* locatore Maidenhead a 6 caratteri ("" senza posizione) */
    uint32_t sentences, bad;                   /* frasi buone e con checksum errato */
    int64_t last_us;                           /* timer dell'ultima frase */
} pdx_gps_t;
void pdx_gps_get(pdx_gps_t *g);
/* {"on":..,"seen":..,"fix":..,"sats":..,"loc":"..","lat":..,"lon":..,"n":..,"bad":..} */
int pdx_time_json(char *b, unsigned n);
/* locatore Maidenhead a 6 caratteri da latitudine e longitudine */
void pdx_maidenhead(double lat, double lon, char out[7]);
