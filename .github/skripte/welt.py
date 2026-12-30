"""Legt Tafflyns Welt für TafflynOS Mini unter mini/ auf main ab, bevor die Firmware erscheint.

Die Basis holt die Welt im Browser von dort, und zwar genau die Fassung, deren Name in ihrer Oberfläche steht. Fehlt die
Datei, bleibt die Seite leer (so war es von 1.27.0 bis 1.30.0). Alte Dateien bleiben liegen, ältere Basen brauchen sie.
    python3 -I welt.py [--nur-pruefen]        Umgebung: GH_TOKEN, GITHUB_REPOSITORY
"""
import base64
import gzip
import hashlib
import json
import os
import re
import subprocess
import sys
from pathlib import Path


def ladeseite(d):
    """welt/lade.js aus der gepackten Oberfläche (Format: basis-paket.mjs im Quellcode)"""
    if d[:6] != b"ALFUI1":
        sys.exit("::error::Die Oberfläche von TafflynOS Mini hat ein unbekanntes Format")
    p = 8
    for _ in range(int.from_bytes(d[6:8], "little")):
        pfad = d[p + 1:p + 1 + d[p]].decode()
        p += 1 + d[p]
        p += 1 + d[p] + 4
        n = int.from_bytes(d[p:p + 4], "little")
        p += 4
        if pfad == "/welt/lade.js":
            return gzip.decompress(d[p:p + n]).decode()
        p += n
    sys.exit("::error::In der Oberfläche fehlt welt/lade.js")


quelle = Path("quelle")
js = ladeseite((quelle / "firmware/components/tafflyn_web/oberflaeche.bin").read_bytes())
name, summe = re.search(r"mini/(welt-[0-9a-f]{12}\.bin)", js), re.search(r"sha256-([A-Za-z0-9+/=]{44})", js)
if not name or not summe:
    sys.exit("::error::welt/lade.js nennt keine Datei oder keine Prüfsumme")
name = name[1]
datei = quelle / "companion/app/welt/mini" / name
if not datei.is_file():
    sys.exit(f"::error::Die Oberfläche verlangt {name}, im Quellcode liegt eine andere. Fehlt „npm run basis“ nach „npm run welt“?")
inhalt = datei.read_bytes()
if base64.b64encode(hashlib.sha256(inhalt).digest()).decode() != summe[1]:
    sys.exit(f"::error::{name} passt nicht zur Prüfsumme in der Oberfläche")
if "--nur-pruefen" in sys.argv:
    print(f"{name} passt zur Oberfläche")
    sys.exit()

ort = f"repos/{os.environ['GITHUB_REPOSITORY']}/contents/mini/{name}"
sha = hashlib.sha1(b"blob %d\0" % len(inhalt) + inhalt).hexdigest()


def liegt_da():
    r = subprocess.run(["gh", "api", f"{ort}?ref=main", "--jq", ".sha"], capture_output=True, text=True)
    return r.returncode == 0 and r.stdout.strip() == sha


if liegt_da():
    print(f"{name} liegt schon bereit")
    sys.exit()
subprocess.run(["gh", "api", "-X", "PUT", ort, "--input", "-", "--silent"], check=True, text=True, input=json.dumps(
    {"message": f"Tafflyns Welt für TafflynOS Mini: {name}", "branch": "main", "content": base64.b64encode(inhalt).decode()}))
if not liegt_da():
    sys.exit(f"::error::{name} ist nicht auf main angekommen")
print(f"{name} abgelegt")
