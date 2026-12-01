"""PDX Beacon Studio (IZ7PDX, GPL-3.0) - telecontrollo con coppie di toni sub-audio, senza interfaccia grafica.

Produce i toni di un canale CH00-CH20 (tools/subtone/subtone.py) come:
- WAV solo toni, in loop senza clic (da suonare nell'ingresso audio del trasmettitore DATV);
- MP4 per il trasmettitore (cartello di prova generato oppure un video dell'utente, con i toni sommati all'audio);
- audio da mettere in un monoscopio .bin (usato da studio_core.build_bin con BinOptions.tele_ch).
Ogni file prodotto si può verificare con lo stesso riconoscitore che userà il beacon (verify_file).

Per i loop: ogni tono viene spostato di pochi centesimi di Hz (round(f*L)/L) in modo da fare un numero intero di
periodi nella durata L del file: il giro del loop è continuo, senza salti di fase. Lo spostamento (< 0,03 Hz per L
>= 19,2 s) è molto più piccolo della risoluzione del riconoscitore (~0,5 Hz).
"""
from __future__ import annotations

import subprocess
import tempfile
from dataclasses import dataclass
from pathlib import Path
from typing import Callable

import numpy as np

import studio_core as core
import subtone as st

LogFn = Callable[[str], None]

N_CH = len(st.CHANNELS)                 # 21: CH00..CH20
WIN_S = 1.9                             # finestra del riconoscitore (come sul beacon)
LEVEL_DEFAULT = -24.0                   # dBFS per tono
LEVEL_RANGE = (-40.0, -12.0)
PROGRAM_TONE_DBFS = -18.0               # il tono da 1 kHz del monoscopio (sine di ffmpeg)
from make_symbols import drawtext_font  # noqa: E402
FONT = drawtext_font()


def ch_name(ch: int) -> str:
    return f"CH{ch:02d}"


def ch_label(ch: int) -> str:
    f1, f2 = st.channel_tones(ch)
    return f"{ch_name(ch)}  {f1:.1f} + {f2:.1f} Hz"


def loop_freqs(ch: int, seconds: float) -> tuple[float, float]:
    """frequenze dei due toni corrette per un numero intero di periodi in 'seconds'"""
    return tuple(round(f * seconds) / seconds for f in st.channel_tones(ch))  # type: ignore[return-value]


def tones(ch: int, seconds: float, level_dbfs: float = LEVEL_DEFAULT, fs: int = st.FS) -> np.ndarray:
    """coppia di toni del canale, in loop perfetto sulla durata, ciascun tono a level_dbfs (picco)"""
    n = int(round(seconds * fs))
    t = np.arange(n) / fs
    amp = 10 ** (level_dbfs / 20)
    f1, f2 = loop_freqs(ch, n / fs)
    return amp * (np.sin(2 * np.pi * f1 * t) + np.sin(2 * np.pi * f2 * t + 1.0))


def _check(ch: int, level: float) -> None:
    if not 0 <= ch < N_CH:
        raise ValueError(f"canale fuori intervallo: {ch}")
    if not LEVEL_RANGE[0] <= level <= LEVEL_RANGE[1]:
        raise ValueError(f"livello fuori intervallo {LEVEL_RANGE[0]:.0f}..{LEVEL_RANGE[1]:.0f} dBFS: {level}")


# ------------------------------------------------------------------------------------------------- uscite

def make_wav(ch: int, out: Path, seconds: float = 20.0, level: float = LEVEL_DEFAULT) -> Path:
    _check(ch, level)
    out.parent.mkdir(parents=True, exist_ok=True)
    st.write_wav(out, tones(ch, seconds, level))
    return out


def load_audio(path: Path, start: float = 0.0, seconds: float | None = None) -> np.ndarray:
    """qualsiasi file con audio -> float 48 kHz mono (vuoto se il file non ha audio)"""
    cmd = [core.ffmpeg(), "-v", "error", "-ss", f"{start:.3f}", "-i", str(path)]
    if seconds:
        cmd += ["-t", f"{seconds:.3f}"]
    cmd += ["-map", "0:a:0?", "-ac", "1", "-ar", str(st.FS), "-f", "s16le", "-"]
    r = subprocess.run(cmd, capture_output=True, check=True, creationflags=core.NOWIN)
    return np.frombuffer(r.stdout, "<i2").astype(np.float64) / 32768


def _fit_len(x: np.ndarray, n: int) -> np.ndarray:
    if len(x) == 0:
        return np.zeros(n)
    if len(x) >= n:
        return x[:n]
    return np.tile(x, -(-n // len(x)))[:n]


def mix(program: np.ndarray | None, ch: int, seconds: float, level: float, clean: bool = True) -> np.ndarray:
    """programma (ripetuto o tagliato alla durata, ripulito sotto 280 Hz) + toni del canale, limitato a ±1"""
    n = int(round(seconds * st.FS))
    t = tones(ch, n / st.FS, level)
    if program is None:
        return t
    p = _fit_len(program, n)
    if clean:
        p = st.clean_program(p)
    y = p + t
    peak = float(np.max(np.abs(y))) if len(y) else 0.0
    if peak > 0.999:                    # niente tosatura: si abbassa solo il programma
        room = 0.999 - float(np.max(np.abs(t)))
        y = p * (room / float(np.max(np.abs(p)))) + t
    return y


def bin_audio(o: "core.BinOptions", source_media: Path | None, workdir: Path) -> Path:
    """WAV per make_es: audio scelto nel monoscopio (tono 1 kHz / sorgente / file) + toni, lungo esattamente il loop"""
    seconds = core.LOOP_UNIT_S * o.loops
    n = int(round(seconds * st.FS))
    if o.audio == "tone":
        t = np.arange(n) / st.FS
        program = 10 ** (PROGRAM_TONE_DBFS / 20) * np.sin(2 * np.pi * 1000.0 * t)
    elif o.audio == "source":
        if source_media is None:
            raise ValueError("la sorgente non ha audio: scegliere il tono o un file")
        program = load_audio(source_media, 0.0, seconds)
    else:
        if not o.audio_file:
            raise ValueError("scegliere il file audio")
        program = load_audio(Path(o.audio_file), 0.0, seconds)
    wav = workdir / "audio_tele.wav"
    st.write_wav(wav, mix(program, o.tele_ch, seconds, o.tele_level, clean=o.audio != "tone"))
    return wav


def make_card_mp4(ch: int, out: Path, seconds: float = 20.0, level: float = LEVEL_DEFAULT, callsign: str = "",
                  size: str = "1280x720") -> Path:
    """cartello di prova (barre + scritte) con i soli toni, H.264 + AAC: da trasmettere dal Pd4 come file MEDIA"""
    _check(ch, level)
    out.parent.mkdir(parents=True, exist_ok=True)
    f1, f2 = st.channel_tones(ch)
    lines = [("PDX TELECONTROLLO", 72, "h*0.22"), (ch_name(ch), 150, "h*0.40"),
             (f"{f1:.1f} Hz + {f2:.1f} Hz", 48, "h*0.64")]
    if callsign:
        lines.append((callsign.upper().replace(":", "\\:"), 48, "h*0.76"))
    dt = ",".join(f"drawtext=fontfile='{FONT}':text='{t}':fontsize={s}:fontcolor=white:box=1:boxcolor=black@0.65:"
                  f"boxborderw=14:x=(w-text_w)/2:y={y}" for t, s, y in lines)
    with tempfile.TemporaryDirectory(prefix="pdxtele_") as td:
        wav = Path(td) / "t.wav"
        st.write_wav(wav, tones(ch, seconds, level))
        core._run([core.ffmpeg(), "-v", "error", "-y", "-f", "lavfi", "-i", f"smptehdbars=size={size}:rate=25",
                   "-i", str(wav), "-t", f"{seconds:.3f}", "-vf", dt + ",format=yuv420p", "-c:v", "libx264",
                   "-preset", "veryfast", "-crf", "20", "-g", "50", "-c:a", "aac", "-b:a", "128k", "-ar", str(st.FS),
                   "-ac", "1", str(out)])
    return out


def make_video_mp4(src: Path, ch: int, out: Path, level: float = LEVEL_DEFAULT, clean: bool = True) -> Path:
    """video dell'utente con i toni sommati all'audio (o da soli se il video è muto); video copiato senza ricodifica"""
    _check(ch, level)
    info = core.probe(src)
    if info.is_image:
        raise ValueError("serve un video: per un'immagine usare il cartello di prova o la scheda Monoscopio")
    out.parent.mkdir(parents=True, exist_ok=True)
    seconds = info.duration
    program = load_audio(src) if info.has_audio else None
    with tempfile.TemporaryDirectory(prefix="pdxtele_") as td:
        wav = Path(td) / "a.wav"
        st.write_wav(wav, mix(program, ch, seconds, level, clean))
        core._run([core.ffmpeg(), "-v", "error", "-y", "-i", str(src), "-i", str(wav), "-map", "0:v:0", "-map", "1:a:0",
                   "-c:v", "copy", "-c:a", "aac", "-b:a", "128k", "-ar", str(st.FS), "-ac", "1", "-shortest", str(out)])
    return out


# ------------------------------------------------------------------------------------------- 21 canali Pd4Pdx

# I .ts per la sorgente MEDIA del Pd4Pdx (pd4pdx_exp_tx_file.sh): trasmessi in copia senza ricodifica, in loop
# (-stream_loop -1), accettati solo se H.264/H.265 e sotto il 95% del TS del canale. Il canale più stretto
# (DVB-S2 QPSK, SR 125 kS, FEC 1/2) porta circa 120 kb/s: il file deve stare sotto PD4PDX_MAX_KBPS.
# Cartello fisso -> H.264 Baseline (decodificabile anche dal riquadro del Parrot) a 12,5 fps, GOP 4 s.
# 16 s = 200 fotogrammi a 12,5 fps = 750 trame AAC da 1024 campioni a 48 kHz: il loop chiude esatto.
PD4PDX_SECONDS = 16.0
PD4PDX_FPS = 12.5
PD4PDX_SIZE = "640x360"
PD4PDX_MAX_KBPS = 110


def pd4pdx_ts_name(ch: int) -> str:
    f1, f2 = st.channel_tones(ch)
    return f"PDX_TELE_{ch_name(ch)}_{f1:.1f}+{f2:.1f}Hz.ts"


def file_kbps(path: Path, seconds: float) -> float:
    return Path(path).stat().st_size * 8 / seconds / 1000


# funzione di ogni canale sul beacon (firmware T2a, 09/11/2026): scritta nel monoscopio e usata come descrizione
# breve di fabbrica nella pagina BEACON REMOTE CONTROL del Pd4Pdx (config/pd4pdx_exp_beacon_rc.conf)
PD4PDX_FUNCS = ["HELP", "RESUME", "BEACON OFF", "QSY MENU", "LIVELLO -3 dB", "LIVELLO +3 dB", "SR SUCC.", "STATO",
                "MONO STD", "MONO PERS.", "QSY F1", "QSY F2", "QSY F3", "QSY F4", "QSY F5", "QSY F6", "CAMERA",
                "CONFIG SICURA", "RIAVVIO", "LIBERO", "TEST"]


def _dt_escape(t: str) -> str:
    return t.replace("\\", "\\\\").replace(":", "\\:").replace("'", "’").replace("%", "\\%")


def make_pd4pdx_ts(ch: int, out: Path, level: float = LEVEL_DEFAULT, callsign: str = "",
                   seconds: float = PD4PDX_SECONDS, func: str | None = None) -> Path:
    """cartello CHnn + funzione con i toni del canale, MPEG-TS H.264 Baseline + AAC mono, per la sorgente MEDIA del
    Pd4Pdx. func=None -> funzione di fabbrica (PD4PDX_FUNCS), "" -> nessuna funzione"""
    _check(ch, level)
    out.parent.mkdir(parents=True, exist_ok=True)
    f1, f2 = st.channel_tones(ch)
    func = PD4PDX_FUNCS[ch] if func is None else func.strip()
    lines = [("PDX TELECONTROLLO", 24, "h*0.05", "white"), (ch_name(ch), 96, "h*0.17", "white")]
    if func:
        lines.append((_dt_escape(func), 50, "h*0.47", "yellow"))
    lines.append((f"{f1:.1f} Hz + {f2:.1f} Hz", 26, "h*0.68", "white"))
    if callsign:
        lines.append((_dt_escape(callsign.upper()), 28, "h*0.81", "white"))
    dt = ",".join(f"drawtext=fontfile='{FONT}':text='{t}':fontsize={s}:fontcolor={c}:box=1:boxcolor=black@0.70:"
                  f"boxborderw=8:x=(w-text_w)/2:y={y}" for t, s, y, c in lines)
    gop = str(int(PD4PDX_FPS * 4))
    with tempfile.TemporaryDirectory(prefix="pdxtele_") as td:
        wav = Path(td) / "t.wav"
        st.write_wav(wav, tones(ch, seconds, level))
        core._run([core.ffmpeg(), "-v", "error", "-y", "-f", "lavfi",
                   "-i", f"smptehdbars=size={PD4PDX_SIZE}:rate={PD4PDX_FPS}", "-i", str(wav), "-t", f"{seconds:.3f}",
                   "-vf", dt + ",format=yuv420p", "-c:v", "libx264", "-profile:v", "baseline", "-preset", "veryslow",
                   "-crf", "30", "-g", gop, "-x264-params", f"keyint_min={gop}:scenecut=0",
                   "-c:a", "aac", "-b:a", "32k", "-ar", str(st.FS), "-ac", "1",
                   "-metadata", f"service_name=PDX TELE {ch_name(ch)}",
                   "-f", "mpegts", "-mpegts_service_id", "1", str(out)])
    return out


def verify_loop(path: Path, expected: int, loops: int = 2) -> Verify:
    """come lo trasmette il Pd4Pdx: il file ripetuto (-stream_loop, -c copy) e poi il riconoscitore"""
    with tempfile.TemporaryDirectory(prefix="pdxtele_") as td:
        rep = Path(td) / "loop.ts"
        core._run([core.ffmpeg(), "-v", "error", "-y", "-stream_loop", str(loops - 1), "-i", str(path),
                   "-map", "0:v:0", "-map", "0:a:0", "-c", "copy", "-f", "mpegts", str(rep)])
        return verify_file(rep, expected)


@dataclass
class Pd4pdxItem:
    ch: int
    path: Path
    kbps: float
    single: "Verify"
    loop: "Verify"

    @property
    def ok(self) -> bool:
        return self.single.ok and self.loop.ok and self.kbps <= PD4PDX_MAX_KBPS


def make_pd4pdx_set(outdir: Path, callsign: str = "", level: float = LEVEL_DEFAULT,
                    channels: list[int] | None = None, log: LogFn | None = None,
                    funcs: list[str] | None = None) -> list[Pd4pdxItem]:
    """i 21 .ts CH00-CH20 per il Pd4Pdx, ognuno verificato (file singolo e in loop) e sotto PD4PDX_MAX_KBPS;
    funcs = funzione scritta nel monoscopio per ogni canale (None = PD4PDX_FUNCS)"""
    outdir = Path(outdir)
    outdir.mkdir(parents=True, exist_ok=True)
    items = []
    for ch in (range(N_CH) if channels is None else channels):
        p = make_pd4pdx_ts(ch, outdir / pd4pdx_ts_name(ch), level, callsign,
                           func=None if funcs is None else funcs[ch])
        it = Pd4pdxItem(ch, p, file_kbps(p, PD4PDX_SECONDS), verify_file(p, ch), verify_loop(p, ch))
        items.append(it)
        if log:
            log(f"{p.name}: {it.kbps:.0f} kb/s, {it.single.summary()}; loop: "
                f"{'OK' if it.loop.ok else it.loop.summary()} -> {'OK' if it.ok else 'ERRORE'}")
    return items


# ------------------------------------------------------------------------------------------------- verifica

@dataclass
class Verify:
    path: Path
    seconds: float
    windows: list[tuple[float, st.Result]]
    expected: int | None = None

    @property
    def counts(self) -> dict[int | None, int]:
        c: dict[int | None, int] = {}
        for _, r in self.windows:
            c[r.channel] = c.get(r.channel, 0) + 1
        return c

    @property
    def main_channel(self) -> int | None:
        found = {k: v for k, v in self.counts.items() if k is not None}
        return max(found, key=found.get) if found else None

    @property
    def ok(self) -> bool:
        """il canale atteso (o quello principale) in tutte le finestre, nessun altro canale"""
        ch = self.expected if self.expected is not None else self.main_channel
        return ch is not None and bool(self.windows) and all(r.channel == ch for _, r in self.windows)

    def min_snr(self, ch: int) -> float:
        i, j = st.CHANNELS[ch]
        vals = [min(r.snr_db[i], r.snr_db[j]) for _, r in self.windows if r.channel == ch]
        return min(vals) if vals else float("nan")

    def summary(self) -> str:
        n = len(self.windows)
        if not n:
            return "file troppo corto per il riconoscitore (servono almeno 1,9 s di audio)"
        ch = self.expected if self.expected is not None else self.main_channel
        if ch is None:
            return f"nessun canale riconosciuto in {n} finestre da {WIN_S} s"
        hit = self.counts.get(ch, 0)
        others = {k: v for k, v in self.counts.items() if k not in (ch, None)}
        s = f"{ch_name(ch)} riconosciuto in {hit}/{n} finestre da {WIN_S} s"
        if hit:
            s += f", S/N minimo {self.min_snr(ch):.0f} dB"
        if others:
            s += "; ATTENZIONE altri canali: " + ", ".join(f"{ch_name(k)}×{v}" for k, v in sorted(others.items()))
        return s


def verify_audio(x: np.ndarray, path: Path, expected: int | None = None) -> Verify:
    n = int(WIN_S * st.FS)
    wins = [(s / st.FS, st.detect(x[s:s + n])) for s in range(0, max(0, len(x) - n + 1), n)]
    return Verify(path, len(x) / st.FS, wins, expected)


def verify_file(path: Path, expected: int | None = None) -> Verify:
    """riconoscitore del beacon su qualsiasi file: WAV, MP4/TS/MKV (traccia audio) o monoscopio .bin"""
    path = Path(path)
    if path.suffix.lower() == ".bin":
        with tempfile.TemporaryDirectory(prefix="pdxtele_") as td:
            mp4 = core.bin_to_mp4(path, Path(td) / "v.mp4")
            x = load_audio(mp4)
    elif path.suffix.lower() == ".wav":
        x, fs = st.read_wav(path)
        if fs != st.FS:
            x = load_audio(path)
    else:
        x = load_audio(path)
    if len(x) == 0:
        raise ValueError("il file non ha una traccia audio")
    return verify_audio(x, path, expected)
