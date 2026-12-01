"""ESP32-S3-CAM_PDX DATV Beacon parte 2 (IZ7PDX, GPL-3.0) - riconosce il canale di telecontrollo in un audio o in un TS.

  python subtone_detect.py file.ts                  scorre il file a finestre di 1,9 s (come la cattura del Parrot)
  python subtone_detect.py file.wav --start 10      una sola finestra da 10 s
  python subtone_detect.py file.mp4 --win 1.0       finestre più corte (prova dei margini)

Accetta tutto ciò che ffmpeg legge (TS ricevuto, MP4, WAV, MP3): usa la prima traccia audio, a 48 kHz mono.
"""
import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import subtone as st  # noqa: E402
from make_subtone import load_any  # noqa: E402


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("file")
    ap.add_argument("--start", type=float, help="inizio della finestra (s); senza: tutto il file")
    ap.add_argument("--win", type=float, default=1.9, help="durata della finestra (s), predefinito 1,9")
    a = ap.parse_args()
    x = load_any(Path(a.file))
    n = int(a.win * st.FS)
    starts = [int(a.start * st.FS)] if a.start is not None else range(0, max(1, len(x) - n + 1), n)
    for s in starts:
        r = st.detect(x[s:s + n])
        print(f"{s / st.FS:7.1f} s  {r}")


if __name__ == "__main__":
    main()
