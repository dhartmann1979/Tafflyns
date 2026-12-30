#!/bin/bash
# Startet das fertige AppImage auf einem neuen Ubuntu und prüft, ob wirklich etwas im Fenster steht. Gebaut wird auf einem
# alten System: Bringt das Paket von dort Bibliotheken mit, die nicht zum Grafiktreiber neuer Systeme passen, stürzt es dort
# mit EGL_BAD_ALLOC oder EGL_BAD_PARAMETER ab oder bleibt leer.
# Aufruf: flasher_start.sh <AppImage>
set -euo pipefail
ordner=$(mktemp -d); cp "$1" "$ordner/flasher.AppImage"; chmod +x "$ordner/flasher.AppImage"
if (cd "$ordner" && ./flasher.AppImage --appimage-extract >/dev/null && ls squashfs-root/usr/lib | grep '^libwayland-client'); then
  echo "::error::Das AppImage bringt libwayland-client mit"; exit 1
fi
cat > "$ordner/start.sh" <<'I'
cd /ai; XDG_RUNTIME_DIR=$(mktemp -d); export XDG_RUNTIME_DIR GTK_MODULES=appmenu-gtk-module
timeout 40 squashfs-root/AppRun > log.txt 2>&1 & sleep 25; import -window root bild.png; wait || true
I
docker run --rm -v "$ordner:/ai" ${DOCKER_DAZU:-} ubuntu:26.04 bash -c '
  { apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends xvfb xauth dbus-daemon imagemagick \
    libegl1 libegl-mesa0 libgl1-mesa-dri libgles2 libgbm1 libfontconfig1 libfribidi0 libharfbuzz0b libfreetype6 libexpat1 \
    libgpg-error0 libx11-6 libx11-xcb1 libxcb1 libwayland-client0 fonts-dejavu-core ca-certificates; } > /ai/apt.txt 2>&1 || { tail -5 /ai/apt.txt; exit 1; }
  xvfb-run -a -s "-screen 0 1180x820x24" dbus-run-session bash /ai/start.sh 2>/dev/null || true
  convert /ai/bild.png -format %k info: > /ai/farben.txt'
cat "$ordner/log.txt"; farben=$(cat "$ordner/farben.txt"); echo "Farben im Fenster: $farben"
if grep -q "EGL_BAD\|Aborting\|appmenu" "$ordner/log.txt" || [ "$farben" -lt 500 ]; then echo "::error::Das AppImage startet auf neuem Linux nicht richtig"; exit 1; fi
