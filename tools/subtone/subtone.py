"""ESP32-S3-CAM_PDX DATV Beacon parte 2 (IZ7PDX, GPL-3.0) - telecontrollo con coppie di toni sub-audio.

Piano dei toni (fase T0):
- 7 toni della serie CTCSS, scelti in modo che: distino almeno 7 Hz dalle armoniche della rete (50/60 Hz); doppi, tripli,
  somme e differenze di due toni cadano ad almeno 8 Hz da un terzo tono; due toni vicini distino almeno 14 Hz.
- 7 toni -> 21 coppie = 21 canali, CH00 (prova) ... CH20. Ogni canale = due toni insieme, continui per tutta la TX.

Riconoscimento (lo stesso algoritmo andrà in C sull'ESP32-S3, dopo la decodifica dell'AAC ricevuto):
1. PCM 48 kHz -> filtro passa-basso FIR (300 Hz) calcolato solo sui campioni d'uscita -> 1 kHz;
2. finestra di Hann sulla cattura (~1,9 s di audio nei 2 s del Parrot) e, a parte, sulle sue due metà;
3. Goertzel sui 7 toni; rumore = mediana della potenza a +-4..9 Hz da ogni tono (lontano dagli altri toni);
4. canale valido se: esattamente due toni con S/N >= SNR_MIN, il terzo almeno GAP_DB sotto il più debole dei due,
   i due toni entro TWIST_DB tra loro e sopra ABS_MIN_DBFS, e gli stessi due toni con S/N >= HALF_SNR_DB in ognuna delle due metà.
"""
from __future__ import annotations

import itertools
import wave
from dataclasses import dataclass, field
from pathlib import Path

import numpy as np

TONES_HZ = (91.5, 110.9, 127.3, 141.3, 162.2, 192.8, 210.7)
CHANNELS = tuple(itertools.combinations(range(len(TONES_HZ)), 2))   # CH00 = (0, 1) ... CH20 = (5, 6)
FS = 48000
FS_LOW = 1000
DECIM = FS // FS_LOW

SNR_MIN_DB = 12.0       # S/N minimo di ciascuno dei due toni
GAP_DB = 8.0            # il terzo tono deve stare almeno così sotto il più debole dei due
TWIST_DB = 15.0         # differenza massima di livello tra i due toni (l'AAC a 32k può attenuarne uno sotto la voce)
ABS_MIN_DBFS = -60.0    # livello minimo assoluto di ciascun tono (sotto c'è solo il rumore di arrotondamento del codec)
HALF_SNR_DB = 8.0       # S/N minimo di ciascuno dei due toni in ognuna delle due metà della cattura
NOISE_OFFSETS_HZ = (4, 5, 6, 7, 8, 9)


def channel_tones(ch: int) -> tuple[float, float]:
    a, b = CHANNELS[ch]
    return TONES_HZ[a], TONES_HZ[b]


def channel_table() -> str:
    rows = [f"CH{ch:02d}  {f1:6.1f} + {f2:6.1f} Hz" for ch, (f1, f2) in ((c, channel_tones(c)) for c in range(len(CHANNELS)))]
    return "\n".join(rows)


# ------------------------------------------------------------------------------------------------- generazione

def loopable(seconds: float) -> bool:
    """True se in 'seconds' tutti i toni fanno un numero intero di cicli (es. 10 s): il WAV ripetuto non fa clic"""
    return all(abs(f * seconds - round(f * seconds)) < 1e-6 for f in TONES_HZ) and abs(seconds * FS - round(seconds * FS)) < 1e-6


def make_pair(ch: int, seconds: float, level_dbfs: float = -24.0, fs: int = FS, fade_s: float | None = None) -> np.ndarray:
    """coppia di toni del canale, ciascuno a level_dbfs (ampiezza di picco). Rampe dolci all'inizio e alla fine, tranne
    quando la durata è "da loop" (multiplo di 10 s): allora il file si ripete senza clic e le rampe non servono"""
    if fade_s is None:
        fade_s = 0.0 if loopable(seconds) else 0.05
    n = int(round(seconds * fs))
    t = np.arange(n) / fs
    amp = 10 ** (level_dbfs / 20)
    f1, f2 = channel_tones(ch)
    x = amp * (np.sin(2 * np.pi * f1 * t) + np.sin(2 * np.pi * f2 * t + 1.0))
    k = int(fade_s * fs)
    if k and n > 2 * k:
        r = 0.5 - 0.5 * np.cos(np.linspace(0, np.pi, k))
        x[:k] *= r
        x[-k:] *= r[::-1]
    return x


CLEAN_HZ = 280.0        # sotto questa frequenza il programma viene tolto quando si mixano i toni


def clean_program(x: np.ndarray, fs: int = FS, edge_hz: float = CLEAN_HZ) -> np.ndarray:
    """toglie al programma la banda dei toni (passa-alto ripido: 0 sotto 240 Hz, rampa fino a edge_hz), così voce e
    musica non coprono i toni; su altoparlanti piccoli la differenza quasi non si sente"""
    n = len(x)
    if n == 0:
        return x
    spec = np.fft.rfft(x)
    f = np.fft.rfftfreq(n, 1 / fs)
    g = np.clip((f - 240.0) / (edge_hz - 240.0), 0, 1)
    spec *= 0.5 - 0.5 * np.cos(np.pi * g)
    return np.fft.irfft(spec, n)


def write_wav(path: Path, x: np.ndarray, fs: int = FS) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    pcm = np.clip(np.round(x * 32767), -32768, 32767).astype("<i2")
    with wave.open(str(path), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(fs)
        w.writeframes(pcm.tobytes())


def read_wav(path: Path) -> tuple[np.ndarray, int]:
    with wave.open(str(path), "rb") as w:
        fs, ch, sw, n = w.getframerate(), w.getnchannels(), w.getsampwidth(), w.getnframes()
        raw = w.readframes(n)
    if sw != 2:
        raise ValueError("solo WAV a 16 bit")
    x = np.frombuffer(raw, "<i2").astype(np.float64) / 32768
    if ch > 1:
        x = x.reshape(-1, ch).mean(axis=1)
    return x, fs


# ------------------------------------------------------------------------------------------------- riconoscimento

def _lowpass_taps(fs: int = FS, cutoff: float = 300.0, ntaps: int = 481) -> np.ndarray:
    m = np.arange(ntaps) - (ntaps - 1) / 2
    h = np.sinc(2 * cutoff / fs * m) * np.blackman(ntaps)
    return h / h.sum()


_TAPS = _lowpass_taps()


def to_1khz(x: np.ndarray, fs: int = FS) -> np.ndarray:
    """passa-basso + decimazione a 1 kHz, calcolando il FIR solo nei punti d'uscita (come farà l'ESP)"""
    if fs != FS:
        raise ValueError("serve audio a 48 kHz (quello dell'AAC DATV)")
    n = len(_TAPS)
    starts = np.arange(0, len(x) - n + 1, DECIM)
    if len(starts) == 0:
        return np.zeros(0)
    idx = starts[:, None] + np.arange(n)[None, :]
    return x[idx] @ _TAPS[::-1]


def goertzel_power(y: np.ndarray, f: float, fs: int = FS_LOW) -> float:
    w = 2 * np.pi * f / fs
    c = 2 * np.cos(w)
    s1 = s2 = 0.0
    for v in y:
        s0 = v + c * s1 - s2
        s2, s1 = s1, s0
    return (s1 * s1 + s2 * s2 - c * s1 * s2) / (len(y) ** 2)


def _power(y: np.ndarray, f: float) -> float:
    """come goertzel_power (stesso valore), ma vettoriale per il PC"""
    t = np.arange(len(y)) / FS_LOW
    z = np.dot(y, np.exp(-2j * np.pi * f * t))
    return float(abs(z) ** 2) / (len(y) ** 2)


@dataclass
class Result:
    channel: int | None
    snr_db: list[float] = field(default_factory=list)
    level_dbfs: list[float] = field(default_factory=list)
    halves: tuple = (None, None)
    reason: str = ""

    def __str__(self) -> str:
        s = " ".join(f"{f:.1f}:{v:5.1f}" for f, v in zip(TONES_HZ, self.snr_db))
        ch = f"CH{self.channel:02d}" if self.channel is not None else "nessun canale"
        lv = ""
        if self.channel is not None:
            a, b = CHANNELS[self.channel]
            lv = f"  livelli {self.level_dbfs[a]:.1f}/{self.level_dbfs[b]:.1f} dBFS"
        return f"{ch}  ({self.reason}){lv}  S/N dB  {s}"


def _snr_db(y: np.ndarray, levels: list | None = None) -> list[float]:
    """S/N di ogni tono; se levels è una lista, ci aggiunge il livello di picco di ogni tono in dBFS
    (finestra di Hann: guadagno 0,5, quindi ampiezza A -> |Z|/N = A/4)"""
    yw = (y - y.mean()) * np.hanning(len(y))
    out = []
    for f in TONES_HZ:
        refs = [f + s * d for d in NOISE_OFFSETS_HZ for s in (-1, 1)]
        refs = [r for r in refs if min(abs(r - g) for g in TONES_HZ) >= 3.5]
        noise = float(np.median([_power(yw, r) for r in refs])) + 1e-20
        p = _power(yw, f)
        out.append(10 * np.log10(p / noise + 1e-20))
        if levels is not None:
            levels.append(10 * np.log10(p + 1e-30) + 20 * np.log10(4))
    return out


def _decide(snr: list[float], lev: list[float]) -> tuple[int | None, str]:
    order = np.argsort(snr)[::-1]
    a, b, c = (int(i) for i in order[:3])
    if snr[b] < SNR_MIN_DB:
        return None, "meno di due toni"
    if snr[c] > snr[b] - GAP_DB:
        return None, "più di due toni"
    if abs(lev[a] - lev[b]) > TWIST_DB:       # T1: sui livelli, non sugli S/N (il rumore sotto i due toni può differire)
        return None, "toni troppo diversi"
    return CHANNELS.index(tuple(sorted((a, b)))), "ok"


def detect(x: np.ndarray, fs: int = FS) -> Result:
    y = to_1khz(x, fs)
    if len(y) < 800:
        return Result(None, [0.0] * len(TONES_HZ), [-200.0] * len(TONES_HZ), reason="audio troppo corto")
    lev: list[float] = []
    snr = _snr_db(y, lev)
    ch, why = _decide(snr, lev)
    if ch is None:
        return Result(None, snr, lev, reason=why)
    a, b = CHANNELS[ch]
    if min(lev[a], lev[b]) < ABS_MIN_DBFS:
        return Result(None, snr, lev, reason="toni sotto il livello minimo")
    # i due toni devono esserci in tutte e due le metà (S/N >= HALF_SNR_DB): un suono di passaggio (nota, voce) che per
    # caso cade su due toni non dura tutta la cattura. Nelle metà non si guarda il terzo tono (risoluzione più bassa).
    h = len(y) // 2
    s1, s2 = _snr_db(y[:h]), _snr_db(y[h:])
    halves = (round(min(s1[a], s1[b]), 1), round(min(s2[a], s2[b]), 1))
    if min(halves) < HALF_SNR_DB:
        return Result(None, snr, lev, halves, "toni non presenti per tutta la cattura")
    return Result(ch, snr, lev, halves, why)
