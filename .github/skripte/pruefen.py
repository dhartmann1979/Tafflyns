"""Letzte Kontrolle vor dem Release: In den fertigen Dateien darf nichts stehen, was nicht nach außen gehört.
Zeigt nur Datei und Art des Fundes, nie den Inhalt."""
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile
import zipfile

INHALT = {
    "privater Schlüssel": rb"-----BEGIN (OPENSSH |RSA |EC |ENCRYPTED )?PRIVATE KEY-----\r?\n[A-Za-z0-9+/]{40}",
    "GitHub-Zugang": rb"(github_pat_[A-Za-z0-9_]{40}|gh[pousr]_[A-Za-z0-9]{36})",
    "Quellkarte": rb"sourceMappingURL=(data:|[\w.-]+\.map)",
    "Pfad eines privaten Rechners": rb"/home/(?!runner/|circleci/|user/|web_user)[a-z][a-z0-9_-]+/(Downloads|Dokumente|Documents|Projekte|git|src)/",
}
NAMEN = re.compile(r"\.(cpp|hpp|cc|hh|ino|ts|tsx|rs|java|kt|py|map|jks|keystore|pem|env)$|(^|/)\.git", re.I)
funde = []


def datei(p, name):
    if NAMEN.search(name):
        funde.append(f"{name}: gehört nicht in ein Paket")
    d = p.read_bytes()
    for art, muster in INHALT.items():
        # GnuTLS bringt eigene Testschlüssel mit
        if art == "privater Schlüssel" and "/libgnutls.so" in name:
            continue
        if re.search(muster, d):
            funde.append(f"{name}: {art}")


def ordner(w, name):
    for p in sorted(w.rglob("*")):
        if p.is_file() and not p.is_symlink():
            datei(p, f"{name}/{p.relative_to(w).as_posix()}")


pakete = sorted(p for p in pathlib.Path(sys.argv[1]).iterdir() if p.is_file())
if not pakete:
    sys.exit("Nichts zu prüfen")
for p in pakete:
    datei(p, p.name)
    with tempfile.TemporaryDirectory() as t:
        aus = pathlib.Path(t) / "aus"
        aus.mkdir()
        if p.suffix in (".apk", ".rpk"):
            zipfile.ZipFile(p).extractall(aus)
        elif p.suffix == ".deb":
            subprocess.run(["dpkg-deb", "-x", str(p.resolve()), str(aus)], check=True)
        elif p.suffix == ".AppImage":
            kopie = pathlib.Path(t) / "app"
            shutil.copy(p, kopie)
            kopie.chmod(0o755)
            subprocess.run([str(kopie), "--appimage-extract"], cwd=aus, check=True, stdout=subprocess.DEVNULL)
        ordner(aus, p.name)
if funde:
    print("\n".join(f"::error::{f}" for f in funde))
    sys.exit(1)
print(f"{len(pakete)} Dateien geprüft, nichts gefunden.")
