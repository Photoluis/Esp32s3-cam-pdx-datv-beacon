# ESP32-S3-CAM_PDX DATV Beacon

*[English](README.md) · [Italiano](README_it.md) · [Deutsch](README_de.md) · [Español](README_es.md) · [Français](README_fr.md) · [Português](README_pt.md) · [Nederlands](README_nl.md) · [Polski](README_pl.md) · [Ελληνικά](README_el.md) · 日本語 · [العربية](README_ar.md) · [Русский](README_ru.md)*

13 cm バンド（2300–2450 MHz）用、外部ミキサーを使えば他のどのバンドにも使える自立型の **DVB-S2** アマチュア
テレビビーコンです。**カメラ付き ESP32-S3 ボード** 1 枚だけで動きます。チップの Wi-Fi 送信機を I/Q 変調器として
使い、映像、MPEG-TS 多重化、DVB-S2 符号化（BCH、LDPC、PL フレーム）、RRC フィルタ付き QPSK はすべて ESP32-S3 上で
計算します。SDR も PC も Raspberry Pi も要りません。

![Portsdown 4 と Minitiouner で受信、MER 26 dB](docs/img/test_mer_20261030/05_m9.6dB_MER26.0.jpg)

## v1.3.0 の新機能 — Full Release

- **microSD プレイリスト:** ボードの microSD に最大 8 個のテストパターン（`.bin`、1 個 4 MB まで）を置き、サイクル
  ごとに 1 個ずつ順番に送信します。ダッシュボードまたは [PDX Beacon Studio](https://github.com/Photoluis/PDX-Beacon-Studio)
  から **Wi-Fi で転送**するか、カードリーダーで `beacon` フォルダーにコピーします。トランスポートストリームに収まら
  ないファイルは飛ばされ（理由はシリアルログに出ます）、サイクルは続きます。
- **どの受信機でも滑らかな映像:** ボードの TS マルチプレクサを作り直しました（PAT/PMT は 0.25 秒ごと、PCR は 80 ms
  ごと、PES あたり AAC フレーム最大 8 個、実際のパケット量のチェック）。以前は TS の容量に近いテストパターンが遅れて
  届き、ライブデコーダー（DecSAT、Portsdown、MiniTiouner）が約 2 秒止まっていました。ストリームの時刻はサイクル間の
  再起動を越えて続くようになりました（ロックしたままの受信機で時計が戻ることはありません）。
- **Wi-Fi クライアント:** 設定中とサイクルの休止中は自宅のネットワークに接続します（アドレスはルーター、時刻は
  NTP）。ネットワークが応答しなければ、いつもの `<コールサイン>-BEACON` ホットスポットが起動します。
- **ダッシュボードは 12 言語**（IT EN DE ES FR PT NL PL EL JA AR RU、ロシア語を追加）、4 つのタブ: ビーコン ·
  リモート制御 · 局 / PA · ネットワーク / スロット。ページはファームウェアに圧縮（gzip）して格納されます。
- **新しい標準テストパターン** は 250 kS FEC 1/2 以上向けです。PDX Beacon Studio で作ったテストパターンは名前に最小
  SR と FEC が入ります（例 `IZ7PDX_SR_Min_500kS_FEC1-2.bin`）。
- **実験的機能（組み込み済み、まだ実際の電波では未試験）:** サブオーディオトーンの組によるリモート制御（21 チャン
  ネル、許可コールサイン、QSY、[コマンド](docs/TELECONTROLLO_COMANDI.md)）、外部 PA 用 5 リレー PTT シーケンサー、
  温度による水晶補正、**サイレント Parrot**（受信のみで、自局の周波数と SR で送信する局に応答）、**GPS 時刻**
  （GPIO14 に NEO-6M）、FT8/WSPR のような **60 秒の同期スロット**、2 台のビーコン間の **自動 QSO**。レポートを
  お待ちしています。

| DecSAT v1.17 で受信 — 500 kS QPSK 3/4、Es/N0 31 dB | ダッシュボードの microSD プレイリストと Wi-Fi 転送 |
|---|---|
| ![microSD の Pd4Pdx テストパターン、DecSAT](docs/img/v130_decsat_pd4pdx_500k34.jpg) | ![ダッシュボードの microSD 欄](docs/img/v130_microsd_playlist.jpg) |
| ![IQ7GC/B が送信したハロウィーンのテストパターン](docs/img/v130_decsat_halloween.jpg) | ![IZ7PDX/B のドローン映像、SR 最小 500 kS FEC 1/2](docs/img/v130_decsat_iz7pdx_drone.jpg) |

![IQ7GC/B のテストパターン、QPSK 4/5、DecSAT で受信](docs/img/v130_decsat_iq7gc.jpg)

## 特長

- **DVB-S2 QPSK**、シンボルレート **125 / 250 / 333 / 500 / 1000 kS/s**（1000 kS はテストパターンのみ）、FEC 1/2 〜
  9/10、パイロット付きノーマルフレーム — Portsdown 4 と Minitiouner で **MER 23–27 dB** で受信（500 と 1000 kS で
  MER 25、v1.1.0）。DVB-S2 エンコーダーは ETSI EN 302 307-1 から書き起こし、ビット単位で検証済み（42/42 ケース）。
- **2300–2450 MHz** を直接送信。**外部ミキサー用 IF 出力**（トランスバーター）: 局部発振器を設定すると、最終周波数が
  重ね合わせと DVB サービス名に表示されます。反転したスペクトルは補正されます。
- **Parrot モード**（v1.2.0 で追加）: サイクルの休止中にビーコンが **自局の周波数を受信** し、チップ上で DVB-S2 局
  （QPSK、500 kS まで）を復号してコールサインを読み取り、QSO、MER、マージン、RF レベル、SR、FEC、ずれ、受信した
  コンスタレーション（または画像）で **電波で応答** します — [Parrot ガイド](docs/PARROT_GUIDE.md) を参照。
- **ライブカメラ**（H.264 320x180、16:9、左右・上下反転）、テストパターン上のカメラ **ピクチャー・イン・ピクチャー**、
  標準 H.265 テストパターン、**ライブデータ** 入りテストパターン、**カスタムテストパターン**（スマートフォンの写真や
  PC で作った動画）— ハロウィーン版付き。
- **自立型ビーコン**: テストパターン / カメラ / 休止のサイクル、Web ページに **サイクル図**、電源投入時の自動開始、
  dB 単位の出力レベル、**信号機式ステータス LED**（緑 = 受信、黄 = 待機、赤点滅 = 送信、レベルが高いほど速く点滅。
  電池・太陽光運用向けに通常・最小・消灯）、**GPIO0 の STOP ボタン**（BOOT または GND への外部押しボタン）。
- **テレメトリーの重ね合わせ**（任意）: チップ温度、稼働時間、サイクル番号。温度は Web ページと各セグメント終了時の
  シリアルログにも表示。**QTH ロケーター** を重ね合わせと DVB プロバイダー名に表示。
- **スマートフォンから設定**（12 言語: IT、EN、DE、ES、FR、PT、NL、PL、EL、JA、AR、RU）。送信していないときに、
  ビーコンのホットスポットまたは自宅ネットワーク経由で。シリアルコマンドも一式そろっています。
- [PDX Beacon Studio](https://github.com/Photoluis/PDX-Beacon-Studio)（Windows・Linux、12 言語）で **カスタム
  テストパターン**: 動画か画像をドラッグし、最小 SR と FEC を選んで、Wi-Fi で microSD に転送。
- **Seeed XIAO ESP32S3 Plus**（カメラなし、40 kS まで）向けにもビルドできます — OK1CDJ に感謝。

## インストール

- **ブラウザーから、インストール不要:** https://photoluis.github.io/Esp32s3-cam-pdx-datv-beacon/ （Chrome / Edge）
- `esptool.exe` とダブルクリック用スクリプト入りの **Windows パッケージ**: [リリースページ](https://github.com/Photoluis/Esp32s3-cam-pdx-datv-beacon/releases)
  の `…_Windows.zip`
- 手順ガイド（ブラウザー、Windows、Python、ソースからのビルド）: [docs/INSTALL.md](docs/INSTALL.md)（英語） ·
  [italiano](docs/INSTALL_it.md)

ファームウェアは Arduino ではなく ESP-IDF でビルドしています。インストールに Arduino IDE は不要です。

## ドキュメント

- [インストールガイド](docs/INSTALL.md)（英語）
- [Parrot モードのガイド](docs/PARROT_GUIDE.md)（英語）: サイクル図、LED、応答、GPIO0 の STOP ボタン
  （[italiano](docs/PARROT_GUIDE_it.md)）
- [プロジェクトについて](docs/PROGETTO.md)（イタリア語、[完全版 PDF](docs/ESP32-S3-CAM_PDX_DATV_Beacon.pdf)、オフラインでも可）
- [11 言語のプレゼンテーション](docs/presentazione/)（協力のお願い付き、Markdown + PDF）
- [カスタムテストパターン](docs/MONOSCOPIO.md)（イタリア語）— [PDX Beacon Studio](https://github.com/Photoluis/PDX-Beacon-Studio) を使えば簡単
- [リモート制御](docs/TELECONTROLLO.md) と [そのシリアルコマンド](docs/TELECONTROLLO_COMANDI.md)（イタリア語、実験的）
- [v1.3.0 の新機能](docs/RELEASE_v1.3.0.md) · [1 ページの PDF](docs/ESP32-S3-CAM_PDX_DATV_Beacon_v1.3.0_news.pdf)（英語）
- [MER / 直線性の試験](docs/TEST_MER_20261030.md)、2026/10/30（イタリア語）

## ハードウェア

- ESP32-S3 N16R8 ボード（フラッシュ 16 MB、PSRAM 8 MB）、OV3660 カメラ、USB-C と TTL シリアル、GPIO48 に RGB LED
  （試験済み: diymore ESP32-S3-CAM、Freenove 配置）。
- 13 cm 用アンテナ。**電波を出すには出力にバンドパスフィルターが必須** です: DAC がイメージを発生します。
- **出荷時の RF 出力は基板アンテナ:** IPEX コネクター（フィルターと電力測定に必要）を使うには、モジュール上の小さな
  0402 部品を付け替える必要があります — [docs/ANTENNA_IPEX.md](docs/ANTENNA_IPEX.md) を参照。
- DVB-S2 受信機（例: Minitiouner / Portsdown 4、または DecSAT を使う PlutoSDR）。
- 任意: ボードのスロットに microSD カード（FAT32）、実験的スロット用に GPS モジュール NEO-6M（TX → GPIO14）。
- **非推奨:** 2026/11/15 に試した DevKitC-1 タイプのボードは周波数誤差が約 28 ppm、チップが高温、出力が低め —
  [docs/BOARD_NOT_RECOMMENDED.md](docs/BOARD_NOT_RECOMMENDED.md) を参照。

![OV3660 カメラ、USB-C の COM（CH340）と OTG ポートを備えた ESP32-S3-CAM N16R8 ボード](docs/img/board_esp32s3_cam_n16r8.jpg)

**なぜ C3 ではなく S3 なのか?** ESP32-C3 は RISC-V コアが 1 つで、PSRAM もカメラインターフェースもありません。
カメラ、H.264 エンコーダー、DVB-S2 符号化器を同時に動かせません。ビーコンには S3（2 コア、8 MB PSRAM、パラレル
カメラポート）が必要です。ファームウェアも周辺機能も違うため、C3 はそのまま置き換えられません。

![ESP32-C3 と ESP32-S3 の比較](docs/img/esp32_c3_vs_s3.png)

## ビルドと書き込み

ファームウェア（ESP-IDF 6.1）:
```
cd firmware
idf.py set-target esp32s3
idf.py -p COM3 flash
```
標準テストパターンと PiP 背景（PC: numpy と Pillow 入りの Python 3、libx265 入りの ffmpeg）:
```
cd tools
python make_es.py -o out/mono_es.bin
python make_bg.py -o out/bg_std.bin
python -m esptool --port COM3 write-flash 0x810000 out/mono_es.bin 0xC10000 out/bg_std.bin
```
主なシリアルコマンド（115200 baud）: `INFO`、`CONFIG`、`SET <キー> <値>`、`SAVE`、`BEACON`、`ESPLAY`、`MEDIA`、
`LEDTEST`、`PARROT`。全一覧は `firmware/main/main.c` の冒頭にあります。Web ページ: Wi-Fi ネットワーク
`<コールサイン>-BEACON`、http://192.168.4.1。

## 協力のお願い

受信レポート、不具合報告、改善の要望、翻訳の見直しを歓迎します: *Issue* か *Discussion* を開くか、
**iz7pdx@gmail.com** までご連絡ください。

## 法的注意

ボードは 2300〜2450 MHz の間でのみ送信します。**有効なアマチュア無線の免許をお持ちの方だけが、免許とバンドプランで
許された周波数と電力で使用してください**。出力には必ず適切なフィルターを入れてください（トランスバーター使用時は
ミキサーの後にも）。

## クレジット

- DVB-S2: ETSI EN 302 307-1 V1.4.1。LDPC テーブルは規格から抽出して検証（`tools/dvbs2/etsi_tables.py`）。
- Espressif のコンポーネント: ESP-IDF、esp32-camera、esp_h264（Apache 2.0。esp_h264 は OpenH264（BSD）と tinyh264 を含む）。
- Parrot の受信経路: eSpDR / esp32-sdr-trx（0BSD）が記述した ESP32-S3 無線部の「dump」キャプチャー機構。DVB-S2
  受信機（検出、タイミング、PL ヘッダー、LDPC、TS、SDT）は独自のコードです。

## ライセンス

GPL-3.0 — [LICENSE](LICENSE) を参照。© 2026 Luigi D'Arcangelo IZ7PDX — iz7pdx@gmail.com
