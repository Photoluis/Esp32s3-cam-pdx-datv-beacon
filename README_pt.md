# ESP32-S3-CAM_PDX DATV Beacon

*[English](README.md) · [Italiano](README_it.md) · [Deutsch](README_de.md) · [Español](README_es.md) · [Français](README_fr.md) · Português · [Nederlands](README_nl.md) · [Polski](README_pl.md) · [Ελληνικά](README_el.md) · [日本語](README_ja.md) · [العربية](README_ar.md) · [Русский](README_ru.md)*

Beacon autónomo de televisão de amador **DVB-S2** para a banda dos 13 cm (2300–2450 MHz) — e, com um misturador externo,
para qualquer outra banda — construído numa única **placa ESP32-S3 com câmara**. O transmissor Wi-Fi do chip funciona
como modulador I/Q; o vídeo, a multiplexagem MPEG-TS, a codificação DVB-S2 (BCH, LDPC, tramas PL) e a QPSK com filtro
RRC são calculados no próprio ESP32-S3. Não é preciso SDR, PC nem Raspberry Pi.

![Recebido com Portsdown 4 e Minitiouner, MER 26 dB](docs/img/test_mer_20261030/05_m9.6dB_MER26.0.jpg)

## Novidades da v1.3.0 — Full Release

- **Lista na microSD:** até 8 padrões de teste (`.bin`, até 4 MB cada) na microSD da placa, transmitidos à vez, um por
  ciclo. Carregam-se **por Wi-Fi** a partir do painel ou do [PDX Beacon Studio](https://github.com/Photoluis/PDX-Beacon-Studio),
  ou copiam-se para a pasta `beacon` com um leitor de cartões. Um ficheiro que não cabe no fluxo de transporte é saltado
  (com o motivo no registo série) e o ciclo continua.
- **Vídeo fluido em todos os recetores:** o multiplexador TS da placa foi refeito (PAT/PMT a cada 0,25 s, PCR a cada
  80 ms, até 8 tramas AAC por PES, controlo do orçamento real de pacotes). Antes, um padrão próximo da capacidade do TS
  chegava atrasado e os descodificadores em direto (DecSAT, Portsdown, MiniTiouner) paravam ~2 s; agora o tempo do fluxo
  continua também através dos reinícios entre ciclos (um recetor que ficou sincronizado já não vê o relógio recuar).
- **Wi-Fi cliente:** em configuração e nas pausas do ciclo o beacon liga-se à rede de casa (endereço dado pelo router,
  hora por NTP); se a rede não responder arranca o habitual ponto de acesso `<INDICATIVO>-BEACON`.
- **Painel em 12 idiomas** (IT EN DE ES FR PT NL PL EL JA AR RU, o russo é novo), quatro separadores: BEACON ·
  TELECOMANDO · ESTAÇÃO / PA · REDE / SLOTS; a página fica comprimida (gzip) no firmware.
- **Novo padrão de teste normal** pensado para 250 kS FEC 1/2 ou mais. Os padrões feitos com o PDX Beacon Studio trazem
  no nome o SR e o FEC mínimos, ex. `IZ7PDX_SR_Min_500kS_FEC1-2.bin`.
- **Experimental (incluído, ainda não testado no ar):** telecomando com pares de tons subáudio (21 canais, indicativos
  autorizados, QSY, [comandos](docs/TELECONTROLLO_COMANDI.md)), sequenciador PTT de 5 relés para um PA externo, correção
  do cristal com a temperatura, **Parrot mudo** (só escuta e responde a quem transmite na sua frequência e SR), **hora
  por GPS** (NEO-6M no GPIO14), **slots sincronizados de 60 s** como FT8/WSPR e um **QSO automático** entre dois
  beacons. Os relatos são bem-vindos.

| Recebido com DecSAT v1.17 — 500 kS QPSK 3/4, Es/N0 31 dB | Lista microSD e carregamento Wi-Fi no painel |
|---|---|
| ![Padrão Pd4Pdx da microSD, DecSAT](docs/img/v130_decsat_pd4pdx_500k34.jpg) | ![Secção microSD do painel](docs/img/v130_microsd_playlist.jpg) |
| ![Padrão de Halloween transmitido por IQ7GC/B](docs/img/v130_decsat_halloween.jpg) | ![Vídeo de drone IZ7PDX/B, SR mín. 500 kS FEC 1/2](docs/img/v130_decsat_iz7pdx_drone.jpg) |

![Padrão IQ7GC/B, QPSK 4/5, recebido com DecSAT](docs/img/v130_decsat_iq7gc.jpg)

## Características

- **DVB-S2 QPSK**, symbol rate **125 / 250 / 333 / 500 / 1000 kS/s** (1000 kS só com o padrão de teste), FEC 1/2 a 9/10,
  tramas normais com pilotos — recebido com **MER 23–27 dB** em Portsdown 4 e Minitiouner (MER 25 a 500 e 1000 kS,
  v1.1.0). Codificador DVB-S2 escrito a partir da ETSI EN 302 307-1 e verificado bit a bit (42/42 casos).
- **2300–2450 MHz** diretamente; **saída de FI para um misturador externo** (transverter): define-se o oscilador local e
  a frequência final aparece na sobreposição e no nome do serviço DVB; o espectro invertido é compensado.
- **Modo Parrot** (novo na v1.2.0): nas pausas do ciclo o beacon **escuta na sua própria frequência**, descodifica uma
  estação DVB-S2 (QPSK até 500 kS) no chip, lê o indicativo e **responde no ar** com QSO, MER, margem, nível RF, SR, FEC,
  desvio e a constelação recebida (ou a imagem) — ver o [guia do Parrot](docs/PARROT_GUIDE.md).
- **Câmara em direto** (H.264 320x180, 16:9; inversão horizontal / vertical), câmara em **imagem sobre imagem** no padrão,
  padrão normal H.265, padrão com **dados em direto**, **padrões personalizados** (uma foto do telemóvel ou um vídeo
  preparado no PC) — o de Halloween incluído.
- **Beacon autónomo**: ciclo padrão / câmara / pausa com **esquema do ciclo** na página web, arranque automático ao
  ligar, nível de saída em dB, **LED de estado tipo semáforo** (verde = receção, amarelo = espera, vermelho a piscar = TX,
  mais rápido com nível mais alto; normal, mínimo ou desligado para bateria/solar), **botão STOP no GPIO0** (BOOT ou um
  botão externo para GND).
- **Telemetria sobreposta** (opcional): temperatura do chip, tempo ligado e número do ciclo; temperatura também na página
  web e no registo série no fim de cada segmento. **Localizador QTH** na sobreposição e no nome do fornecedor DVB.
- **Configuração a partir do telemóvel** em 12 idiomas (IT, EN, DE, ES, FR, PT, NL, PL, EL, JA, AR, RU) sem transmitir,
  no ponto de acesso do beacon ou na rede de casa; conjunto completo de comandos série.
- **Padrões personalizados** com o [PDX Beacon Studio](https://github.com/Photoluis/PDX-Beacon-Studio) (Windows e Linux,
  12 idiomas): arrastar um vídeo ou uma imagem, escolher o SR e o FEC mínimos, carregar na microSD por Wi-Fi.
- Também para a **Seeed XIAO ESP32S3 Plus** (sem câmara, até 40 kS) — obrigado a OK1CDJ.

## Instalação

- **A partir do navegador, sem instalar nada:** https://photoluis.github.io/Esp32s3-cam-pdx-datv-beacon/ (Chrome / Edge)
- **Pacote Windows** com `esptool.exe` e scripts de duplo clique: `…_Windows.zip` na
  [página de releases](https://github.com/Photoluis/Esp32s3-cam-pdx-datv-beacon/releases)
- Guia passo a passo (navegador, Windows, Python, compilação): [docs/INSTALL.md](docs/INSTALL.md) (inglês) ·
  [italiano](docs/INSTALL_it.md)

O firmware é compilado com ESP-IDF, não com Arduino: para o instalar não é preciso o IDE do Arduino.

## Documentação

- [Guia de instalação](docs/INSTALL.md) (inglês)
- [Guia do modo Parrot](docs/PARROT_GUIDE.md) (inglês): esquema do ciclo, LED, a resposta, botão STOP no GPIO0
  ([italiano](docs/PARROT_GUIDE_it.md))
- [O projeto](docs/PROGETTO.md) (italiano; [PDF completo](docs/ESP32-S3-CAM_PDX_DATV_Beacon.pdf), também offline)
- [Apresentação em 11 idiomas](docs/presentazione/) com um convite a colaborar (Markdown + PDF)
- [Padrões personalizados](docs/MONOSCOPIO.md) (italiano) — mais fácil com o [PDX Beacon Studio](https://github.com/Photoluis/PDX-Beacon-Studio)
- [Telecomando](docs/TELECONTROLLO.md) e [os seus comandos série](docs/TELECONTROLLO_COMANDI.md) (italiano, experimental)
- [Novidades da v1.3.0](docs/RELEASE_v1.3.0.md) · [PDF de uma página](docs/ESP32-S3-CAM_PDX_DATV_Beacon_v1.3.0_news.pdf) (inglês)
- [Ensaio de MER / linearidade](docs/TEST_MER_20261030.md), 30/10/2026 (italiano)

## Hardware

- Placa ESP32-S3 N16R8 (16 MB de flash, 8 MB de PSRAM) com câmara OV3660, USB-C e série TTL, LED RGB no GPIO48
  (testada: diymore ESP32-S3-CAM, disposição Freenove).
- Antena de 13 cm. **Para transmitir é obrigatório um filtro passa-banda** na saída: o DAC gera imagens.
- **Saída RF de fábrica na antena impressa:** para usar o conector IPEX (necessário para o filtro e para medir potência)
  é preciso mudar de posição um minúsculo componente 0402 do módulo — ver [docs/ANTENNA_IPEX.md](docs/ANTENNA_IPEX.md).
- Um recetor DVB-S2 (ex. Minitiouner / Portsdown 4, ou uma PlutoSDR com DecSAT).
- Opcional: cartão microSD (FAT32) na ranhura da placa; módulo GPS NEO-6M (TX → GPIO14) para os slots experimentais.
- **Não recomendada:** uma placa tipo DevKitC-1 testada a 15/11/2026 tinha um erro de frequência de ≈ 28 ppm, chip muito
  quente e pouca potência — ver [docs/BOARD_NOT_RECOMMENDED.md](docs/BOARD_NOT_RECOMMENDED.md).

![Placa ESP32-S3-CAM N16R8 com câmara OV3660, portas USB-C COM (CH340) e OTG](docs/img/board_esp32s3_cam_n16r8.jpg)

**Porquê o S3 e não o C3?** O ESP32-C3 tem um núcleo RISC-V, sem PSRAM nem interface de câmara: não consegue fazer
funcionar ao mesmo tempo a câmara, o codificador H.264 e o codificador DVB-S2. O beacon precisa do S3 (dois núcleos,
8 MB de PSRAM, porta de câmara paralela); firmware e periféricos são diferentes, por isso o C3 não é um substituto direto.

![Comparação ESP32-C3 e ESP32-S3](docs/img/esp32_c3_vs_s3.png)

## Compilar e gravar

Firmware (ESP-IDF 6.1):
```
cd firmware
idf.py set-target esp32s3
idf.py -p COM3 flash
```
Padrão normal e fundo PiP (PC: Python 3 com numpy e Pillow, ffmpeg com libx265):
```
cd tools
python make_es.py -o out/mono_es.bin
python make_bg.py -o out/bg_std.bin
python -m esptool --port COM3 write-flash 0x810000 out/mono_es.bin 0xC10000 out/bg_std.bin
```
Principais comandos série (115200 baud): `INFO`, `CONFIG`, `SET <chave> <valor>`, `SAVE`, `BEACON`, `ESPLAY`, `MEDIA`,
`LEDTEST`, `PARROT`; a lista completa está no início de `firmware/main/main.c`. Página web: rede Wi-Fi
`<INDICATIVO>-BEACON`, http://192.168.4.1.

## Colaborar

Relatos de receção, de erros, pedidos de melhoria e revisões das traduções são muito bem-vindos: abra uma *Issue* ou uma
*Discussion*, ou escreva para **iz7pdx@gmail.com**.

## Aviso legal

A placa só transmite entre 2300 e 2450 MHz. **Use-a apenas com uma licença de radioamador válida, nas frequências e com
as potências permitidas pela sua licença e pelo plano de banda**, sempre com um filtro adequado na saída (e depois do
misturador quando usar um transverter).

## Créditos

- DVB-S2: ETSI EN 302 307-1 V1.4.1. Tabelas LDPC extraídas da norma e verificadas (`tools/dvbs2/etsi_tables.py`).
- Componentes Espressif: ESP-IDF, esp32-camera, esp_h264 (Apache 2.0; o esp_h264 contém OpenH264, BSD, e tinyh264).
- Receção do Parrot: o motor de captura «dump» do rádio do ESP32-S3 documentado por eSpDR / esp32-sdr-trx (0BSD); o
  recetor DVB-S2 (deteção, sincronismo, cabeçalho PL, LDPC, TS, SDT) é código próprio.

## Licença

GPL-3.0 — ver [LICENSE](LICENSE). © 2026 Luigi D'Arcangelo IZ7PDX — iz7pdx@gmail.com
