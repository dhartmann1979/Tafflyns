#!/usr/bin/env bash
# Prüfsummen und Unterschriften für alle Dateien in release/. Braucht SCHLUESSEL und den Quellcode in quelle/.
# Die Funkmodems bekommen eigene Listen: Basen, Funkbrücken und Modems lesen höchstens 8192 Byte samt Unterschrift.
set -euo pipefail
cd release
rm -f SHA256SUMS*
shopt -s nullglob
modems=(tafflynmesh-modem-*-update.bin) usb=() rest=()
for f in *; do case "$f" in tafflynmesh-modem-*-update.bin) ;; tafflynmesh-modem-*) usb+=("$f") ;; *) rest+=("$f") ;; esac; done
[ ${#modems[@]} -gt 0 ] && [ ${#modems[@]} -eq ${#usb[@]} ] || { echo "::error::Die Firmware der Funkmodems ist unvollständig"; exit 1; }
sha256sum -- "${rest[@]}" > SHA256SUMS.txt
sha256sum -- "${modems[@]}" > SHA256SUMS-modems.txt
sha256sum -- "${usb[@]}" > SHA256SUMS-modems-usb.txt
for l in SHA256SUMS SHA256SUMS-modems SHA256SUMS-modems-usb; do
  [ "$(stat -c %s "$l.txt")" -le 8000 ] || { echo "::error::$l.txt ist zu groß für die Geräte"; exit 1; }
  python3 ../quelle/tools/update_signatur.py unterschreiben "$l.txt"
  test -s "$l.sig"
done
