"""Legt die einzeln gebauten Boards zusammen: boards.py <teile> <ziel>. Bricht ab, wenn eins fehlt (Liste in BOARDS)."""
import json
import os
import pathlib
import shutil
import sys

teile, ziel = map(pathlib.Path, sys.argv[1:])
ziel.mkdir(parents=True, exist_ok=True)
katalog = None
fehlt = []
for board in json.loads(os.environ["BOARDS"]):
    ordner = teile / f"board-{board}"
    if not list(ordner.glob("*-update.bin")) or not (ordner / "firmware-katalog.json").exists():
        fehlt.append(board)
        continue
    for f in sorted(ordner.iterdir()):
        if f.name != "firmware-katalog.json":
            shutil.copy(f, ziel / f.name)
            continue
        teil = json.loads(f.read_text(encoding="utf-8"))
        if katalog is None:
            katalog = teil
        else:
            katalog["boards"] += teil["boards"]
if fehlt or katalog is None:
    sys.exit(f"::error::Es fehlen Boards: {', '.join(fehlt)}")
(ziel / "firmware-katalog.json").write_text(json.dumps(katalog, ensure_ascii=False, indent=1), encoding="utf-8")
print(len(katalog["boards"]), "Boards")
