"""Holt den Abschnitt einer Version aus dem Änderungsverzeichnis, ohne Verweise auf nicht öffentliche Dateien.
  aenderungen.py CHANGELOG.md v1.2.3"""
import re
import sys

text = open(sys.argv[1], encoding="utf-8").read()
m = re.search(rf"^## {re.escape(sys.argv[2])}\s*$(.*?)(?=^## |\Z)", text, re.M | re.S)
if m:
    print(re.sub(r"\[([^\]]*)\]\((?!https://)[^)]*\)", r"\1", m.group(1)).strip() + "\n")
