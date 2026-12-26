# Copyright (c) 2026 Daniel (GitHub: dhartmann1979). Alle Rechte vorbehalten. Siehe LICENSE.
"""Liest und prüft config.json. Fehler beenden das Plugin nicht, sie erscheinen auf der Statusseite."""
import base64
import hashlib
import ipaddress
import json
import os
import re
from dataclasses import dataclass, field

KNOTEN = re.compile(r"[0-9a-f]{64}")


def code_lesen(code):
    """Kopplungscode „TP1-…“ -> (Modul-ID, Schlüssel). Aufbau: Base32 aus ID (4), Schlüssel (32) und Prüfsumme (4)"""
    roh = re.sub(r"[\s-]", "", code).upper()
    if not roh.startswith("TP1"):
        raise ValueError("Der Kopplungscode muss mit TP1 beginnen")
    try:
        b = base64.b32decode(roh[3:])
    except ValueError:
        b = b""
    if len(b) != 40 or hashlib.sha256(b[:36]).digest()[:4] != b[36:]:
        raise ValueError("Der Kopplungscode ist unvollständig oder vertippt")
    return int.from_bytes(b[:4], "big"), b[4:36]


def code_bauen(modul_id, schluessel):
    b = modul_id.to_bytes(4, "big") + schluessel
    roh = base64.b32encode(b + hashlib.sha256(b).digest()[:4]).decode()
    return "TP1-" + "-".join(roh[i:i + 8] for i in range(0, len(roh), 8))


@dataclass
class Einstellungen:
    companion_host: str = "127.0.0.1"
    companion_port: int = 5000
    basis: str = "tafflyns.local"
    zugang: tuple | None = None      # (Modul-ID, Schlüssel)
    freunde: dict = field(default_factory=dict)   # öffentlicher Schlüssel (Hex) -> Name
    senden: bool = True
    je_stunde: int = 60
    probe: str = ""
    fehler: list = field(default_factory=list)


def lesen(pfad):
    e = Einstellungen()
    try:
        roh = json.loads(pfad.read_text("utf-8")) if pfad.exists() else {}
        if not isinstance(roh, dict):
            raise ValueError("kein Objekt")
    except (OSError, ValueError) as x:
        e.senden = False
        e.fehler.append(f"config.json ist nicht lesbar: {x}")
        return e

    def zahl(name, von, bis):
        w = roh.get(name, getattr(e, name))
        if isinstance(w, bool) or not isinstance(w, int) or not von <= w <= bis:
            e.fehler.append(f"{name} muss eine ganze Zahl von {von} bis {bis} sein")
        else:
            setattr(e, name, w)

    zahl("companion_port", 1, 65535)
    zahl("je_stunde", 1, 200)
    for name in ("companion_host", "basis"):
        w = roh.get(name, getattr(e, name))
        if isinstance(w, str) and w.strip():
            setattr(e, name, w.strip())
        else:
            e.fehler.append(f"{name} fehlt")
    # Nur ein echtes true erlaubt das Senden
    e.senden = roh.get("senden", True) is True
    code = roh.get("code") or ""
    if code:
        try:
            e.zugang = code_lesen(str(code))
        except ValueError as x:
            e.fehler.append(str(x))
    liste = roh.get("freunde") or []
    for f in liste if isinstance(liste, list) else [None]:
        k = str(f.get("knoten", "")).strip().lower() if isinstance(f, dict) else ""
        if not KNOTEN.fullmatch(k):
            e.fehler.append("Ein Freund hat keinen gültigen Schlüssel (64 Zeichen, 0 bis 9 und a bis f)")
        elif any(k[:12] == a[:12] for a in e.freunde):
            e.fehler.append("Ein Freund ist doppelt eingetragen")
        else:
            e.freunde[k] = str(f.get("name") or k[:8])[:31]
    probe = str(roh.get("probe") or "").strip().lower()
    if probe and not KNOTEN.fullmatch(probe):
        e.fehler.append("Das Probepäckchen braucht den Schlüssel eines Freundes")
    else:
        e.probe = probe
    return e


def kopplung_uebernehmen(e, pfad):
    """Verschiebt einen neuen Code aus config.json in eine eigene Datei: So zeigt ihn das Dashboard nicht mehr an.
    Vor anderen Plugins schützt das nicht, sie laufen unter demselben Konto"""
    ablage = pfad.with_name("kopplung.json")
    if e.zugang:
        kopplung_merken(e.zugang, pfad)
        aendern(pfad, code="")
    elif ablage.exists():
        try:
            e.zugang = code_lesen(json.loads(ablage.read_text("utf-8"))["code"])
        except (OSError, ValueError, KeyError, TypeError):
            e.fehler.append("Die gespeicherte Kopplung ist beschädigt, bitte neu koppeln")


def kopplung_merken(zugang, pfad):
    schreiben(pfad.with_name("kopplung.json"), {"code": code_bauen(*zugang)})


def auftrag(pfad):
    """Was der Mensch auf der Seite des Plugins angetippt hat: {"nr": Zeit in ms, "tu": …, "basis": IPv4}, None = nichts"""
    try:
        a = json.loads(pfad.read_text("utf-8")).get("auftrag")
        if type(a["nr"]) is int and a["tu"] in ("suchen", "koppeln", "abbrechen"):
            return {"nr": a["nr"], "tu": a["tu"], "basis": str(ipaddress.IPv4Address(a["basis"])) if a["tu"] == "koppeln" else ""}
    except (OSError, ValueError, KeyError, TypeError, AttributeError):
        pass
    return None


def aendern(pfad, **neu):
    """Einzelne Werte in config.json ersetzen, alles andere bleibt"""
    roh = json.loads(pfad.read_text("utf-8")) if pfad.exists() else {}
    schreiben(pfad, roh | neu)


def schreiben(pfad, inhalt):
    neu = pfad.with_name(f".{pfad.name}.neu")
    fd = os.open(neu, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600)
    with os.fdopen(fd, "w", encoding="utf-8") as f:
        json.dump(inhalt, f, ensure_ascii=False, indent=2)
    os.replace(neu, pfad)
