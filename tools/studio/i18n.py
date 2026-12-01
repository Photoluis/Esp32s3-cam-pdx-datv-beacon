"""PDX Beacon Studio (IZ7PDX, GPL-3.0) - lingue dell'interfaccia.

I testi stanno in lang/<codice>.py (dizionario D: chiave -> testo, segnaposto {nome} come str.format).
L'italiano (lang/it.py) è il riferimento: una chiave che manca in una lingua usa l'inglese, poi l'italiano.
Stesse 12 lingue dei README.
"""
from __future__ import annotations

import importlib

LANGS = (("en", "English"), ("it", "Italiano"), ("de", "Deutsch"), ("fr", "Français"), ("es", "Español"),
         ("pt", "Português"), ("nl", "Nederlands"), ("pl", "Polski"), ("cs", "Čeština"), ("ru", "Русский"),
         ("ja", "日本語"), ("zh", "中文"))
CODES = tuple(c for c, _ in LANGS)

_lang = "en"
_cache: dict[str, dict[str, str]] = {}


def table(code: str) -> dict[str, str]:
    if code not in _cache:
        _cache[code] = importlib.import_module(f"lang.{code}").D
    return _cache[code]


def set_lang(code: str) -> str:
    global _lang
    _lang = code if code in CODES else "en"
    return _lang


def lang() -> str:
    return _lang


def guess(system_name: str) -> str:
    """codice dalla lingua del sistema (es. 'it_IT'); inglese se non è tra le 12"""
    c = (system_name or "").replace("-", "_").split("_")[0].lower()
    return c if c in CODES else "en"


def T(key: str, **kw) -> str:
    for code in (_lang, "en", "it"):
        s = table(code).get(key)
        if s is not None:
            return s.format(**kw) if kw else s
    return key


def num(x: float, fmt: str) -> str:
    """numero con la virgola decimale nelle lingue che la usano"""
    s = format(x, fmt)
    return s if _lang in ("en", "ja", "zh") else s.replace(".", ",")
