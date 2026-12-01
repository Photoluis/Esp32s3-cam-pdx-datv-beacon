# ESP32-S3-CAM_PDX DATV Beacon

*[English](README.md) · [Italiano](README_it.md) · [Deutsch](README_de.md) · [Español](README_es.md) · Français · [Português](README_pt.md) · [Nederlands](README_nl.md) · [Polski](README_pl.md) · [Ελληνικά](README_el.md) · [日本語](README_ja.md) · [العربية](README_ar.md) · [Русский](README_ru.md)*

Balise autonome de télévision d'amateur **DVB-S2** pour la bande des 13 cm (2300–2450 MHz) — et, avec un mélangeur
externe, pour toute autre bande — construite sur une seule **carte ESP32-S3 avec caméra**. L'émetteur Wi-Fi de la puce
sert de modulateur I/Q ; la vidéo, le multiplexage MPEG-TS, le codage DVB-S2 (BCH, LDPC, trames PL) et la QPSK filtrée
RRC sont entièrement calculés sur l'ESP32-S3. Ni SDR, ni PC, ni Raspberry Pi.

![Reçue avec Portsdown 4 et Minitiouner, MER 26 dB](docs/img/test_mer_20261030/05_m9.6dB_MER26.0.jpg)

## Nouveautés de la v1.3.0 — Full Release

- **Liste sur la microSD :** jusqu'à 8 mires (`.bin`, jusqu'à 4 Mo chacune) sur la microSD de la carte, émises à tour de
  rôle, une par cycle. On les charge **par Wi-Fi** depuis le tableau de bord ou depuis
  [PDX Beacon Studio](https://github.com/Photoluis/PDX-Beacon-Studio), ou on les copie dans le dossier `beacon` avec un
  lecteur de cartes. Un fichier qui ne tient pas dans le flux de transport est sauté (avec la raison dans le journal
  série) et le cycle continue.
- **Vidéo fluide sur tous les récepteurs :** le multiplexeur TS de la carte a été refait (PAT/PMT toutes les 0,25 s, PCR
  toutes les 80 ms, jusqu'à 8 trames AAC par PES, contrôle du vrai budget de paquets). Avant, une mire proche de la
  capacité du TS arrivait en retard et les décodeurs en direct (DecSAT, Portsdown, MiniTiouner) se figeaient ~2 s ; le
  temps du flux continue désormais aussi à travers les redémarrages entre les cycles (un récepteur resté accroché ne voit
  plus l'horloge reculer).
- **Wi-Fi client :** en configuration et pendant les pauses du cycle, la balise rejoint votre réseau domestique
  (adresse donnée par le routeur, heure par NTP) ; si le réseau ne répond pas, le point d'accès habituel
  `<INDICATIF>-BEACON` démarre.
- **Tableau de bord en 12 langues** (IT EN DE ES FR PT NL PL EL JA AR RU, le russe est nouveau), quatre onglets :
  BALISE · TÉLÉCOMMANDE · STATION / PA · RÉSEAU / SLOTS ; la page est stockée compressée (gzip) dans le firmware.
- **Nouvelle mire standard** prévue pour 250 kS FEC 1/2 et plus. Les mires faites avec PDX Beacon Studio portent le SR
  et le FEC minimaux dans leur nom, p. ex. `IZ7PDX_SR_Min_500kS_FEC1-2.bin`.
- **Expérimental (intégré, pas encore essayé à l'antenne) :** télécommande par paires de tonalités sub-audio (21 canaux,
  indicatifs autorisés, QSY, [commandes](docs/TELECONTROLLO_COMANDI.md)), séquenceur PTT à 5 relais pour un PA externe,
  correction du quartz avec la température, **Parrot muet** (écoute seulement et répond aux stations sur sa fréquence et
  son SR), **heure GPS** (NEO-6M sur GPIO14), **slots synchronisés de 60 s** comme FT8/WSPR et un **QSO automatique**
  entre deux balises. Les comptes rendus sont bienvenus.

| Reçue avec DecSAT v1.17 — 500 kS QPSK 3/4, Es/N0 31 dB | Liste microSD et chargement Wi-Fi dans le tableau de bord |
|---|---|
| ![Mire Pd4Pdx depuis la microSD, DecSAT](docs/img/v130_decsat_pd4pdx_500k34.jpg) | ![Section microSD du tableau de bord](docs/img/v130_microsd_playlist.jpg) |
| ![Mire d'Halloween relayée par IQ7GC/B](docs/img/v130_decsat_halloween.jpg) | ![Vidéo de drone IZ7PDX/B, SR min 500 kS FEC 1/2](docs/img/v130_decsat_iz7pdx_drone.jpg) |

![Mire IQ7GC/B, QPSK 4/5, reçue avec DecSAT](docs/img/v130_decsat_iq7gc.jpg)

## Caractéristiques

- **DVB-S2 QPSK**, symbol rate **125 / 250 / 333 / 500 / 1000 kS/s** (1000 kS avec la mire seulement), FEC 1/2 à 9/10,
  trames normales avec pilotes — reçue avec un **MER de 23–27 dB** sur Portsdown 4 et Minitiouner (MER 25 à 500 et
  1000 kS, v1.1.0). Codeur DVB-S2 écrit d'après ETSI EN 302 307-1 et vérifié bit à bit (42/42 cas).
- **2300–2450 MHz** en direct ; **sortie FI pour un mélangeur externe** (transverter) : on règle l'oscillateur local et
  la fréquence finale s'affiche dans l'incrustation et dans le nom du service DVB ; le spectre inversé est compensé.
- **Mode Parrot** (nouveau en v1.2.0) : pendant les pauses du cycle la balise **écoute sur sa propre fréquence**, décode
  une station DVB-S2 (QPSK jusqu'à 500 kS) sur la puce, lit son indicatif et **répond à l'antenne** avec QSO, MER, marge,
  niveau RF, SR, FEC, décalage et la constellation reçue (ou l'image) — voir le [guide du Parrot](docs/PARROT_GUIDE.md).
- **Caméra en direct** (H.264 320x180, 16:9 ; retournement horizontal / vertical), caméra en **incrustation** sur la mire,
  mire standard H.265, mire avec **données en direct**, **mires personnalisées** (une photo du téléphone ou une vidéo
  préparée sur le PC) — celle d'Halloween incluse.
- **Balise autonome** : cycle mire / caméra / pause avec **schéma du cycle** sur la page web, démarrage automatique à la
  mise sous tension, niveau de sortie en dB, **LED d'état en feu tricolore** (vert = réception, jaune = attente, rouge
  clignotant = TX, plus rapide à niveau plus élevé ; normal, minimal ou éteint pour batterie/solaire), **bouton STOP sur
  GPIO0** (BOOT ou un poussoir externe vers GND).
- **Télémétrie incrustée** (option) : température de la puce, durée de fonctionnement et numéro de cycle ; température
  aussi sur la page web et dans le journal série à la fin de chaque segment. **Locator QTH** dans l'incrustation et dans le
  nom du fournisseur DVB.
- **Réglages depuis le téléphone** en 12 langues (IT, EN, DE, ES, FR, PT, NL, PL, EL, JA, AR, RU) hors émission, sur le
  point d'accès de la balise ou sur le réseau domestique ; jeu complet de commandes série.
- **Mires personnalisées** avec [PDX Beacon Studio](https://github.com/Photoluis/PDX-Beacon-Studio) (Windows et Linux,
  12 langues) : déposer une vidéo ou une image, choisir le SR et le FEC minimaux, charger sur la microSD par Wi-Fi.
- Aussi pour la **Seeed XIAO ESP32S3 Plus** (sans caméra, jusqu'à 40 kS) — merci à OK1CDJ.

## Installation

- **Depuis le navigateur, sans rien installer :** https://photoluis.github.io/Esp32s3-cam-pdx-datv-beacon/ (Chrome / Edge)
- **Paquet Windows** avec `esptool.exe` et scripts à double-clic : `…_Windows.zip` sur la
  [page des releases](https://github.com/Photoluis/Esp32s3-cam-pdx-datv-beacon/releases)
- Guide pas à pas (navigateur, Windows, Python, compilation) : [docs/INSTALL.md](docs/INSTALL.md) (anglais) ·
  [italiano](docs/INSTALL_it.md)

Le firmware est construit avec ESP-IDF, pas avec Arduino : l'IDE Arduino n'est pas nécessaire pour l'installer.

## Documentation

- [Guide d'installation](docs/INSTALL.md) (anglais)
- [Guide du mode Parrot](docs/PARROT_GUIDE.md) (anglais) : schéma du cycle, LED, la réponse, bouton STOP sur GPIO0
  ([italiano](docs/PARROT_GUIDE_it.md))
- [Le projet](docs/PROGETTO.md) (italien ; [PDF complet](docs/ESP32-S3-CAM_PDX_DATV_Beacon.pdf), aussi hors ligne)
- [Présentation en 11 langues](docs/presentazione/) avec une invitation à collaborer (Markdown + PDF)
- [Mires personnalisées](docs/MONOSCOPIO.md) (italien) — plus simple avec [PDX Beacon Studio](https://github.com/Photoluis/PDX-Beacon-Studio)
- [Télécommande](docs/TELECONTROLLO.md) et [ses commandes série](docs/TELECONTROLLO_COMANDI.md) (italien, expérimental)
- [Nouveautés de la v1.3.0](docs/RELEASE_v1.3.0.md) · [PDF d'une page](docs/ESP32-S3-CAM_PDX_DATV_Beacon_v1.3.0_news.pdf) (anglais)
- [Essai de MER / linéarité](docs/TEST_MER_20261030.md), 30/10/2026 (italien)

## Matériel

- Carte ESP32-S3 N16R8 (16 Mo de flash, 8 Mo de PSRAM) avec caméra OV3660, USB-C et série TTL, LED RGB sur GPIO48
  (testée : diymore ESP32-S3-CAM, disposition Freenove).
- Antenne 13 cm. **Un filtre passe-bande en sortie est obligatoire pour émettre** : le DAC produit des images.
- **Sortie RF d'usine sur l'antenne imprimée :** pour utiliser le connecteur IPEX (nécessaire pour le filtre et les
  mesures de puissance), il faut déplacer un minuscule composant 0402 du module — voir [docs/ANTENNA_IPEX.md](docs/ANTENNA_IPEX.md).
- Un récepteur DVB-S2 (p. ex. Minitiouner / Portsdown 4, ou une PlutoSDR avec DecSAT).
- En option : carte microSD (FAT32) dans le logement de la carte ; module GPS NEO-6M (TX → GPIO14) pour les slots
  expérimentaux.
- **Déconseillée :** une carte de type DevKitC-1 essayée le 15/11/2026 avait une erreur de fréquence d'environ 28 ppm, une
  puce très chaude et peu de puissance — voir [docs/BOARD_NOT_RECOMMENDED.md](docs/BOARD_NOT_RECOMMENDED.md).

![Carte ESP32-S3-CAM N16R8 avec caméra OV3660, ports USB-C COM (CH340) et OTG](docs/img/board_esp32s3_cam_n16r8.jpg)

**Pourquoi le S3 et pas le C3 ?** L'ESP32-C3 a un seul cœur RISC-V, ni PSRAM ni interface caméra : il ne peut pas faire
tourner en même temps la caméra, l'encodeur H.264 et le codeur DVB-S2. La balise a besoin du S3 (deux cœurs, 8 Mo de
PSRAM, port caméra parallèle) ; firmware et périphériques diffèrent, le C3 n'est donc pas un remplaçant direct.

![Comparaison ESP32-C3 et ESP32-S3](docs/img/esp32_c3_vs_s3.png)

## Compiler et programmer

Firmware (ESP-IDF 6.1) :
```
cd firmware
idf.py set-target esp32s3
idf.py -p COM3 flash
```
Mire standard et fond PiP (PC : Python 3 avec numpy et Pillow, ffmpeg avec libx265) :
```
cd tools
python make_es.py -o out/mono_es.bin
python make_bg.py -o out/bg_std.bin
python -m esptool --port COM3 write-flash 0x810000 out/mono_es.bin 0xC10000 out/bg_std.bin
```
Principales commandes série (115200 bauds) : `INFO`, `CONFIG`, `SET <clé> <valeur>`, `SAVE`, `BEACON`, `ESPLAY`, `MEDIA`,
`LEDTEST`, `PARROT` ; la liste complète est au début de `firmware/main/main.c`. Page web : réseau Wi-Fi
`<INDICATIF>-BEACON`, http://192.168.4.1.

## Contribuer

Les comptes rendus de réception, rapports de bogues, demandes d'amélioration et relectures des traductions sont les
bienvenus : ouvrez une *Issue* ou une *Discussion*, ou écrivez à **iz7pdx@gmail.com**.

## Avertissement légal

La carte n'émet qu'entre 2300 et 2450 MHz. **Utilisez-la uniquement avec une licence de radioamateur valide, sur les
fréquences et aux puissances permises par votre licence et le plan de bande**, toujours avec un filtre adapté en sortie
(et après le mélangeur avec un transverter).

## Remerciements

- DVB-S2 : ETSI EN 302 307-1 V1.4.1. Tables LDPC extraites de la norme et vérifiées (`tools/dvbs2/etsi_tables.py`).
- Composants Espressif : ESP-IDF, esp32-camera, esp_h264 (Apache 2.0 ; esp_h264 contient OpenH264, BSD, et tinyh264).
- Réception du Parrot : le moteur de capture « dump » de la radio de l'ESP32-S3 documenté par eSpDR / esp32-sdr-trx
  (0BSD) ; le récepteur DVB-S2 (détection, synchronisation, en-tête PL, LDPC, TS, SDT) est notre propre code.

## Licence

GPL-3.0 — voir [LICENSE](LICENSE). © 2026 Luigi D'Arcangelo IZ7PDX — iz7pdx@gmail.com
