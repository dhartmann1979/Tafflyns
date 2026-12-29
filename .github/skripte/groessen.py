"""Vergleicht die Programmgröße je Board mit dem letzten Release und zeigt den freien Platz: groessen.py <release-ordner>
Braucht GH_TOKEN und GITHUB_REPOSITORY. Gibt Hinweise und hält nichts an: Neue Funktionen dürfen Platz kosten, es soll nur auffallen.
Passt ein Programm gar nicht mehr auf sein Board, scheitert schon der Bau."""
import json
import os
import pathlib
import re
import struct
import subprocess
import sys

MEHR_KB, FREI_KB = 10, 100
MUSTER = re.compile(r"tafflyns-(.+)-v[\d.]+-update\.bin")


def platz(komplett):
    """Kleinster Programmplatz laut Partitionstabelle im Komplett-Image"""
    d = komplett.read_bytes()[0x8000:0x8C00]
    groessen = []
    for i in range(0, len(d), 32):
        if d[i:i + 2] != b"\xaa\x50":
            break
        art, _, _, groesse = struct.unpack("<BBII", d[i + 2:i + 12])
        if art == 0:
            groessen.append(groesse)
    return min(groessen, default=0)


r = subprocess.run(["gh", "api", f"repos/{os.environ['GITHUB_REPOSITORY']}/releases/latest"], capture_output=True, text=True)
alt = json.loads(r.stdout) if r.returncode == 0 else {"tag_name": "", "assets": []}
vorher = {m[1]: a["size"] for a in alt["assets"] if (m := MUSTER.fullmatch(a["name"]))}
zeilen = [f"| Board | Programm | frei | seit {alt['tag_name'] or 'dem letzten Release'} |", "| --- | ---: | ---: | ---: |"]
for p in sorted(pathlib.Path(sys.argv[1]).glob("*-update.bin")):
    m = MUSTER.fullmatch(p.name)
    if not m or m[1].startswith("matrixuhr-"):  # ESP8266, ohne Partitionstabelle
        continue
    n = p.stat().st_size
    frei = (platz(p.with_name(p.name.replace("-update.bin", ".bin"))) - n) / 1024
    mehr = (n - vorher[m[1]]) / 1024 if m[1] in vorher else None
    zeilen.append(f"| {m[1]} | {n / 1024:.0f} KB | {frei:.0f} KB | {'neu' if mehr is None else f'{mehr:+.1f} KB'} |")
    if mehr is not None and mehr > MEHR_KB:
        print(f"::warning::{m[1]} ist um {mehr:.1f} KB gewachsen")
    if frei < FREI_KB:
        print(f"::warning::{m[1]} hat nur noch {frei:.0f} KB Programmplatz frei")
print("\n".join(zeilen))
if ziel := os.environ.get("GITHUB_STEP_SUMMARY"):
    with open(ziel, "a", encoding="utf-8") as f:
        f.write("### Programmgröße\n\n" + "\n".join(zeilen) + "\n")
