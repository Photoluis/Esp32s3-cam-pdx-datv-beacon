"""ESP32-S3-CAM_PDX DATV Beacon parte 2 (IZ7PDX, GPL-3.0) - fase T0: toni e riconoscitore sul PC, senza hardware.

I programmi con energia nella banda dei toni (rumore rosa, voce, musica) sono puliti sotto 280 Hz come fa make_subtone
quando mixa; i falsi allarmi si provano invece sui programmi grezzi. La prova 5 misura, solo come informazione, il caso
del microfono dal vivo senza pulizia.

Ogni prova passa da un vero encoder audio dentro un TS (ffmpeg: AAC 32 kbit/s mono come il beacon, AAC 128 kbit/s
stereo, MP2 192 kbit/s come molti trasmettitori DATV), poi si decodifica e si prende una finestra di 1,9 s in un punto
qualsiasi, come farà il Parrot con la sua cattura di 2 s.

  python test_t0.py            tutte le prove (alcuni minuti)
  python test_t0.py --quick    solo AAC 32k e meno finestre
"""
import argparse
import subprocess
import sys
import tempfile
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).parent))
import subtone as st  # noqa: E402
from make_subtone import ffmpeg, load_any  # noqa: E402

OUT = Path(__file__).resolve().parent.parent / "out" / "subtone_t0"
FS = st.FS
RNG = np.random.default_rng(20261107)
CODECS = {"aac32": ["-c:a", "aac", "-b:a", "32k", "-ac", "1"],
          "aac128": ["-c:a", "aac", "-b:a", "128k", "-ac", "2"],
          "mp2_192": ["-c:a", "mp2", "-b:a", "192k", "-ac", "2"]}


# ------------------------------------------------------------------------------------------------- programmi

def silence(sec):
    return np.zeros(int(sec * FS))


def beacon_tone(sec):
    t = np.arange(int(sec * FS)) / FS
    return 10 ** (-12 / 20) * np.sin(2 * np.pi * 1000 * t)


def pink(sec, rms_db=-20.0):
    n = int(sec * FS)
    spec = np.fft.rfft(RNG.standard_normal(n))
    f = np.fft.rfftfreq(n, 1 / FS)
    spec[1:] /= np.sqrt(f[1:])
    spec[0] = 0
    x = np.fft.irfft(spec, n)
    return x / np.sqrt(np.mean(x ** 2)) * 10 ** (rms_db / 20)


def speech(sec, rms_db=-20.0):
    """voce sintetica: impulsi glottali con fondamentale che scivola tra 100 e 180 Hz (le armoniche attraversano tutti
    i toni) + fruscio, modulati a sillabe di ~4 Hz"""
    n = int(sec * FS)
    t = np.arange(n) / FS
    f0 = 140 + 40 * np.sin(2 * np.pi * 0.31 * t) + 10 * np.sin(2 * np.pi * 1.7 * t)
    ph = 2 * np.pi * np.cumsum(f0) / FS
    voiced = sum(np.sin(k * ph) / k for k in range(1, 25))
    env = np.clip(np.sin(2 * np.pi * 4.1 * t + 2 * np.sin(2 * np.pi * 0.7 * t)), 0, None) ** 1.5
    x = env * (voiced + 0.3 * pink(sec, 0))
    return x / np.sqrt(np.mean(x ** 2)) * 10 ** (rms_db / 20)


def halloween(sec):
    """musica vera del progetto (organo, theremin, campane): make_halloween.py, ripetuta fino alla durata"""
    wav = OUT / "halloween.wav"
    if not wav.exists():
        mk = Path(__file__).resolve().parent.parent / "make_halloween.py"
        subprocess.run([sys.executable, str(mk), "-o", str(OUT / "halloween.mp4")], check=True, capture_output=True)
    x = load_any(wav)
    x = np.tile(x, int(np.ceil(sec * FS / len(x))))[:int(sec * FS)]
    return x / np.max(np.abs(x)) * 10 ** (-3 / 20)


PROGRAMS = {"silenzio": silence, "tono1k": beacon_tone, "rosa": pink, "voce": speech, "halloween": halloween}


# ------------------------------------------------------------------------------------------------- catena

def through_codec(x, codec):
    with tempfile.TemporaryDirectory() as td:
        wav, ts = Path(td) / "a.wav", Path(td) / "a.ts"
        st.write_wav(wav, np.clip(x, -1, 1))
        subprocess.run([ffmpeg(), "-y", "-v", "error", "-i", str(wav), *CODECS[codec], "-ar", str(FS), "-f", "mpegts",
                        str(ts)], check=True)
        return load_any(ts)


def windows(y, k, win=1.9):
    n = int(win * FS)
    lo, hi = int(1.0 * FS), len(y) - n - int(0.5 * FS)
    return [y[s:s + n] for s in RNG.integers(lo, hi, k)]


def run(quick):
    OUT.mkdir(parents=True, exist_ok=True)
    codecs = ["aac32"] if quick else list(CODECS)
    sec = 20.0
    fails, lines = 0, []

    def check(name, got, want):
        nonlocal fails
        ok = got == want
        fails += not ok
        lines.append(f"{'ok  ' if ok else 'ERR '} {name}: atteso {want}, trovato {got}")
        return ok

    raw = {k: f(sec) for k, f in PROGRAMS.items()}
    # come make_subtone --mix / --video: al programma si toglie la banda dei toni (silenzio e tono da 1 kHz invariati)
    progs = {k: (st.clean_program(v) if k in ("rosa", "voce", "halloween") else v) for k, v in raw.items()}

    # 1) tutti i canali, -24 dBFS per tono, su rumore rosa e su voce, AAC 32k
    print("1) 21 canali a -24 dBFS su rumore rosa e voce (AAC 32k)")
    for pname in ("rosa", "voce"):
        for ch in range(len(st.CHANNELS)):
            y = through_codec(progs[pname] + st.make_pair(ch, sec, -24), "aac32")
            for i, w in enumerate(windows(y, 1 if quick else 2)):
                check(f"CH{ch:02d} {pname} #{i}", st.detect(w).channel, ch)

    # 2) livello minimo riconosciuto, CH00 e CH20, per programma e codec
    print("2) livello minimo per programma e codec")
    levels = [-24, -30, -36, -42, -48]
    table = {}
    for codec in codecs:
        for pname, prog in progs.items():
            for ch in (0, 20):
                best = None
                for lv in levels:
                    y = through_codec(prog + st.make_pair(ch, sec, lv), codec)
                    if all(st.detect(w).channel == ch for w in windows(y, 3 if quick else 5)):
                        best = lv
                    else:
                        break
                table[(codec, pname, ch)] = best
                if pname != "silenzio":
                    check(f"livello CH{ch:02d} {pname} {codec} (minimo {best} dBFS) regge -30 dBFS",
                          best is not None and best <= -30, True)

    # 3) falsi allarmi: programmi senza toni, tutte le finestre da 1,9 s
    print("3) falsi allarmi senza toni")
    fa_total = 0
    for codec in codecs:
        for pname in PROGRAMS:
            y = through_codec(PROGRAMS[pname](60.0), codec)
            n = int(1.9 * FS)
            for s in range(0, len(y) - n, n // 2):
                r = st.detect(y[s:s + n])
                fa_total += 1
                check(f"falso allarme {pname} {codec} {s / FS:.1f}s", r.channel, None) or lines.append(f"     {r}")
    # 4) un tono solo e tre toni: nessun canale
    print("4) un tono solo / tre toni")
    for pname in ("rosa", "voce"):
        t = np.arange(int(sec * FS)) / FS
        one = 10 ** (-24 / 20) * np.sin(2 * np.pi * st.TONES_HZ[3] * t)
        three = one + st.make_pair(0, sec, -24)
        for name, extra in (("un tono", one), ("tre toni", three)):
            y = through_codec(progs[pname] + extra, "aac32")
            for i, w in enumerate(windows(y, 3)):
                check(f"{name} {pname} #{i}", st.detect(w).channel, None)

    # 5) informativo: microfono dal vivo SENZA pulizia del programma (voce e musica grezze), livello minimo
    print("5) informativo: programma grezzo (microfono dal vivo), AAC 32k")
    live = {}
    for pname in ("voce", "halloween"):
        for ch in (0, 20):
            best = None
            for lv in (-12, -18, -24, -30):
                y = through_codec(raw[pname] + st.make_pair(ch, sec, lv), "aac32")
                if all(st.detect(w).channel == ch for w in windows(y, 5)):
                    best = lv
                else:
                    break
            live[(pname, ch)] = best

    rep = OUT / "report_t0.txt"
    head = ["Livello minimo riconosciuto (dBFS per tono, in tutte le finestre):",
            f"{'codec':8} {'programma':10} {'CH00':>6} {'CH20':>6}"]
    for codec in codecs:
        for pname in PROGRAMS:
            head.append(f"{codec:8} {pname:10} {str(table[(codec, pname, 0)]):>6} {str(table[(codec, pname, 20)]):>6}")
    head.append(f"Finestre senza toni provate: {fa_total} (programmi grezzi, non puliti)")
    head.append("Informativo, programma grezzo (microfono dal vivo), AAC 32k, livello minimo:")
    for (pname, ch), lv in live.items():
        head.append(f"  {pname:10} CH{ch:02d} {lv}")
    rep.write_text("\n".join(head + [""] + lines) + "\n", encoding="utf-8")
    print("\n".join(head))
    print(f"\n{sum(l.startswith('ok') for l in lines)} ok, {fails} errori  ->  {rep}")
    for l in lines:
        if l.startswith("ERR"):
            print(l)
    return fails


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--quick", action="store_true")
    sys.exit(1 if run(ap.parse_args().quick) else 0)
