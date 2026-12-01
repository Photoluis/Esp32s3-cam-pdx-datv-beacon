"""ESP32-S3-CAM_PDX DATV Beacon parte 2 (IZ7PDX, GPL-3.0) - genera i toni di telecontrollo CH00..CH20.

  python make_subtone.py --table                                tabella dei canali
  python make_subtone.py --all -o out/subtones                  CH00.wav ... CH20.wav (10 s in loop, 48 kHz, -24 dBFS per tono)
  python make_subtone.py --ch 0 --seconds 120 -o out/subtones   un solo canale
  python make_subtone.py --ch 0 --mix musica.wav -o out/mix     audio proprio + toni (WAV 48 kHz)
  python make_subtone.py --ch 0 --video mio.mp4 -o out/mix      video con i toni aggiunti al suo audio (serve ffmpeg)

Uso in trasmissione: la coppia di toni deve essere presente per tutta la TX verso il beacon (il Parrot la cerca nei 2 s
della sua cattura). Con il Portsdown 4 o un altro trasmettitore DATV: WAV suonato sull'ingresso audio, oppure il video
preparato con --video. Verso un altro beacon: make_es.py --audio CHnn.wav (o un audio mixato con --mix).
"""
import argparse
import shutil
import subprocess
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).parent))
import subtone as st  # noqa: E402


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--table", action="store_true", help="stampa la tabella dei canali")
    ap.add_argument("--all", action="store_true", help="tutti i canali CH00..CH20")
    ap.add_argument("--ch", type=int, help="canale 0..20")
    ap.add_argument("--seconds", type=float, default=10.0,
                    help="durata dei WAV di soli toni (predefinito 10 s; con multipli di 10 s si ripetono in loop senza clic)")
    ap.add_argument("--level", type=float, default=-24.0, help="livello di ciascun tono in dBFS (predefinito -24)")
    ap.add_argument("--mix", help="WAV a cui sommare i toni (convertito a 48 kHz mono se serve, con ffmpeg)")
    ap.add_argument("--video", help="video a cui aggiungere i toni nell'audio (ffmpeg)")
    ap.add_argument("--no-clean", action="store_true",
                    help=f"non togliere al programma la banda sotto {st.CLEAN_HZ:.0f} Hz (sconsigliato: voce e musica coprono i toni)")
    ap.add_argument("-o", "--outdir", default="out/subtones")
    a = ap.parse_args()

    if a.table or not (a.all or a.ch is not None):
        print(st.channel_table())
        return
    out = Path(a.outdir)
    chans = range(len(st.CHANNELS)) if a.all else [a.ch]
    for ch in chans:
        if not 0 <= ch < len(st.CHANNELS):
            raise SystemExit("canale 0..20")
        f1, f2 = st.channel_tones(ch)
        if a.mix:
            prog = load_any(Path(a.mix))
            if not a.no_clean:
                prog = st.clean_program(prog)
            x = prog + st.make_pair(ch, len(prog) / st.FS, a.level)
            peak = np.max(np.abs(x))
            if peak > 0.99:
                x *= 0.99 / peak
                print(f"  attenzione: picco oltre 0 dBFS, abbassato di {20 * np.log10(peak / 0.99):.1f} dB")
            p = out / f"{Path(a.mix).stem}_CH{ch:02d}.wav"
            st.write_wav(p, x)
        elif a.video:
            p = out / f"{Path(a.video).stem}_CH{ch:02d}.mp4"
            add_to_video(Path(a.video), ch, a.level, p, clean=not a.no_clean)
        else:
            p = out / f"CH{ch:02d}.wav"
            st.write_wav(p, st.make_pair(ch, a.seconds, a.level))
        print(f"CH{ch:02d}  {f1:.1f} + {f2:.1f} Hz  ->  {p}")


def ffmpeg() -> str:
    exe = shutil.which("ffmpeg")
    if not exe:
        raise SystemExit("ffmpeg non trovato")
    return exe


def load_any(path: Path) -> np.ndarray:
    """qualsiasi audio -> float 48 kHz mono"""
    if path.suffix.lower() == ".wav":
        try:
            x, fs = st.read_wav(path)
            if fs == st.FS:
                return x
        except Exception:
            pass
    r = subprocess.run([ffmpeg(), "-v", "error", "-i", str(path), "-ac", "1", "-ar", str(st.FS), "-f", "s16le", "-"],
                       capture_output=True, check=True)
    return np.frombuffer(r.stdout, "<i2").astype(np.float64) / 32768


def add_to_video(src: Path, ch: int, level: float, dst: Path, clean: bool = True) -> None:
    """somma la coppia di toni all'audio del video (o la usa da sola se il video è muto); video copiato senza ricodifica.
    Con clean l'audio del video perde la banda sotto CLEAN_HZ (passa-alto di ffmpeg a 280 Hz, 8 poli)"""
    dst.parent.mkdir(parents=True, exist_ok=True)
    f1, f2 = st.channel_tones(ch)
    amp = 10 ** (level / 20)
    tones = (f"aevalsrc={amp:.6f}*sin(2*PI*{f1}*t)+{amp:.6f}*sin(2*PI*{f2}*t+1):s={st.FS}:c=mono")
    probe = subprocess.run([ffmpeg(), "-v", "error", "-i", str(src), "-map", "0:a:0", "-t", "0.1", "-f", "null", "-"],
                           capture_output=True)
    has_audio = probe.returncode == 0
    if has_audio:
        hp = ",".join([f"highpass=f={st.CLEAN_HZ:.0f}"] * 4) + "," if clean else ""
        fc = (f"[0:a:0]aresample={st.FS},aformat=sample_rates={st.FS}:channel_layouts=mono,{hp}anull[p];{tones}[t];"
              "[p][t]amix=inputs=2:duration=first:normalize=0[a]")
    else:
        fc = f"{tones}[a]"
    cmd = [ffmpeg(), "-y", "-v", "error", "-i", str(src), "-filter_complex", fc, "-map", "0:v:0", "-map", "[a]",
           "-c:v", "copy", "-c:a", "aac", "-b:a", "128k", "-ar", str(st.FS), "-shortest", str(dst)]
    subprocess.run(cmd, check=True)


if __name__ == "__main__":
    main()
