"""T2b - collaudo del telecontrollo sulla scheda, senza RF (python t2b_board_test.py COM5).

Per ogni caso: cattura di make_t1_captures.py caricata con RXLOAD, impostazioni del telecontrollo con SET (solo RAM,
mai SAVE), PARROTDEC [QSY] -> riga TELE, PARROTDUMP -> TS della risposta -> fotogramma PNG (ffmpeg), TELEEXEC ->
passo seguente (eseguito solo in RAM). Nessuna scrittura in flash, nessuna TX.
Rapporto e immagini in tools/out/tele_t2b/.
"""
import argparse
import re
import subprocess
import sys
import time
from pathlib import Path

import serial

HERE = Path(__file__).resolve().parent
CAPS = HERE.parent / "out" / "subtone_t1"
OUT = HERE.parent / "out" / "tele_t2b"
RXLOAD = HERE.parent / "parrot" / "rx_load.py"
TSCAP = HERE.parent / "ts_capture.py"

BASE = ["tele on", "tcall0 IZ7PDX", "tcall1 -", "tpin -", "tqsy1 2389.5", "tqsy2 2390", "tqsy3 0", "tqsy4 0",
        "tqsy5 0", "tqsy6 0", "toff off", "tch0 help", "tch13 qsy4", "tch20 test"]
# nome, cattura, impostazioni in più, argomento di PARROTDEC, verdetto atteso nella riga TELE, passo atteso, immagine
CASES = [
    ("help", "ch00_aac32", [], "", "HELP da IZ7PDX: valido", "ascolto 30 s", True),
    ("status", "ch00_aac32", ["tch0 status"], "", "STATUS da IZ7PDX: valido", "ciclo", True),
    ("qsymenu", "ch00_aac32", ["tch0 qsy"], "", "QSY MENU da IZ7PDX: valido", "ascolto QSY", True),
    ("qsy1_nowin", "ch00_aac32", ["tch0 qsy1"], "", "QSY senza menu QSY", "ciclo", True),
    ("qsy1_win", "ch00_aac32", ["tch0 qsy1"], "QSY", "QSY F1 da IZ7PDX: valido", "ciclo", True),
    ("off", "ch00_aac32", ["tch0 off"], "", "BEACON OFF da IZ7PDX: valido", "BEACON OFF", True),
    ("lvlup", "ch00_aac32", ["tch0 lvlup"], "", "LEVEL +3dB da IZ7PDX: valido", "ciclo", False),
    ("unauth", "ch00_aac32", ["tcall0 -", "tcall1 IK7XYZ"], "", "non autorizzato", "ciclo", True),
    ("pin", "ch00_aac32", ["tpin ABCD"], "", "PIN assente", "ciclo", False),
    ("teleoff", "ch00_aac32", ["tele off"], "", "telecontrollo spento", "ciclo", False),
    ("unassigned", "ch00_aac32", ["tch0 none"], "", "canale senza funzione", "ciclo", False),
    ("test_ch20", "ch20_mp2", [], "", "TEST da IZ7PDX: valido", "ciclo", True),
    ("qsy4_unset", "ch13_prog_aac64", [], "QSY", "frequenza non impostata", "ciclo", False),
    ("none", "none_prog_aac32", [], "", "nessun canale", "ciclo", True),
    ("wifi", "ch00_aac32", ["tch0 wifi"], "", "WIFI SETUP da IZ7PDX: valido", "WIFI SETUP", True),
]


def open_port(port):
    p = serial.Serial()
    p.port, p.baudrate, p.timeout = port, 115200, 0.3
    p.dtr = p.rts = False
    p.open()
    time.sleep(0.3)
    p.reset_input_buffer()
    return p


def command(p, cmd, key, timeout):
    p.write((cmd + "\n").encode())
    buf, end, lines = b"", time.time() + timeout, []
    while time.time() < end:
        buf += p.read(512)
        while b"\n" in buf:
            line, buf = buf.split(b"\n", 1)
            s = line.decode("utf-8", "replace").strip()
            if s:
                lines.append(s)
                if any(k in s for k in ((key,) if isinstance(key, str) else key)):
                    return s, lines
    return None, lines


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("port")
    ap.add_argument("--only", default="")
    a = ap.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    rep, fails, loaded = [], 0, None
    for name, cap, extra, decarg, want_v, want_next, img in CASES:
        if a.only and name not in a.only.split(","):
            continue
        print(f"\n== {name}", flush=True)
        if cap != loaded:
            r = subprocess.run([sys.executable, str(RXLOAD), a.port, str(CAPS / f"cap_{cap}.cs8"), "--nodec"],
                               capture_output=True, text=True, encoding="utf-8", errors="replace")
            if "RXLOAD fine" not in r.stdout or "incompleto" in r.stdout:
                fails += 1
                rep.append(f"ERR {name}: caricamento fallito {r.stdout[-300:]}")
                print(rep[-1])
                loaded = None
                continue
            loaded = cap
        p = open_port(a.port)
        for kv in BASE + extra:
            s, _ = command(p, "SET " + kv, "OK", 5)
            if s is None:
                print("  SET non riuscito:", kv)
        time.sleep(0.8)
        p.reset_input_buffer()                       # righe di TELE stampate dai SET
        s, lines = command(p, ("PARROTDEC " + decarg).strip(), ("TELE CH", "TELE nessun"), 240)
        tele = s or "?"
        p.close()
        page = []
        if img:
            ts = OUT / f"{name}.ts"
            subprocess.run([sys.executable, str(TSCAP), a.port, "500", str(ts), "PARROTDUMP"], capture_output=True)
            png = OUT / f"{name}.png"
            subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", str(ts), "-frames:v", "1", str(png)], capture_output=True)
            page = [png.name if png.exists() else "IMMAGINE ASSENTE"]
        p = open_port(a.port)
        s2, lines2 = command(p, "TELEEXEC", "TELEEXEC passo", 10)
        cfgl = next((x for x in lines2 if x.startswith("CFG SR")), "")
        exe = next((x for x in lines2 if x.startswith("TELE eseguito")), "")
        p.close()
        nxt = re.search(r"passo seguente: (.*) \(non", s2 or "")
        ok = want_v in tele and nxt is not None and nxt.group(1) == want_next and (not img or page[0].endswith(".png"))
        fails += not ok
        rep.append(f"{'ok ' if ok else 'ERR'} {name}: {tele}\n    {exe}\n    passo: {nxt.group(1) if nxt else s2}"
                   f"{'  immagine ' + page[0] if page else ''}\n    {cfgl[:150]}")
        print(rep[-1], flush=True)
    rep.append(f"\n{'TUTTO OK' if not fails else f'{fails} ERRORI'}")
    (OUT / "report_board.txt").write_text("\n".join(rep) + "\n", encoding="utf-8")
    print(rep[-1])
    sys.exit(1 if fails else 0)


if __name__ == "__main__":
    main()
