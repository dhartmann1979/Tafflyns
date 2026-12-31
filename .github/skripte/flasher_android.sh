#!/bin/bash
# Startet die fertige APK in einem Android-Emulator, tippt sich durch alle Bereiche und prüft, dass nichts abstürzt und
# etwas zu sehen ist. Die Bilder stehen klein im Protokoll (Base64), darauf ist nur die Oberfläche.
# Aufruf: flasher_android.sh <APK>
set -euo pipefail
apk=$1; paket=de.tafflyns.flasher
sdk=$ANDROID_HOME; export PATH="$sdk/cmdline-tools/latest/bin:$sdk/platform-tools:$sdk/emulator:$PATH"
bild_id="system-images;android-35;google_apis;x86_64"
# avdmanager und emulator suchen das Gerät sonst an verschiedenen Orten (XDG_CONFIG_HOME)
export ANDROID_AVD_HOME="$HOME/.android/avd"; mkdir -p "$ANDROID_AVD_HOME"
sudo chmod 666 /dev/kvm
command -v convert >/dev/null || { sudo apt-get update -qq; sudo apt-get install -y -qq imagemagick; } >/dev/null 2>&1
(yes || true) | sdkmanager --install emulator platform-tools "$bild_id" >werkzeug.txt 2>&1 || { tail -5 werkzeug.txt; exit 1; }
echo no | avdmanager create avd -n probe -k "$bild_id" -d pixel_6 --force >werkzeug.txt 2>&1 || { tail -5 werkzeug.txt; exit 1; }
emulator -avd probe -no-window -no-audio -no-boot-anim -no-snapshot -gpu swiftshader_indirect -memory 3072 >emulator.txt 2>&1 &
trap 'adb emu kill >/dev/null 2>&1 || true' EXIT
timeout 300 adb wait-for-device || { echo "::error::Der Emulator startet nicht"; tail -20 emulator.txt; exit 1; }
timeout 300 adb shell 'while [ "$(getprop sys.boot_completed)" != 1 ]; do sleep 2; done'
adb shell settings put global window_animation_scale 0; adb shell input keyevent 82
adb install -r "$apk"; adb logcat -c
adb shell am start -W -n "$paket/.MainActivity"
sleep 25
gut=1; adb shell wm size
read -r b h < <(adb shell wm size | tr -d '\r' | sed -n 's/.*: \([0-9]*\)x\([0-9]*\)/\1 \2/p' | tail -1)
# Die fünf Knöpfe unten: Start, Boards, SD-Karte, Anleitung, Info
i=0
for name in start boards sdkarte anleitung info; do
  adb shell input tap $((b * (2 * i + 1) / 10)) $((h * 945 / 1000)); sleep 5; i=$((i + 1))
  adb exec-out screencap -p > "$name.png"
  farben=$(convert "$name.png" -format %k info:); echo "$name: $farben Farben"
  [ "$farben" -gt 300 ] || gut=0
  convert "$name.png" -resize 360x -colors 64 -strip "PNG8:$name-klein.png"
  echo "BILD $name $(base64 -w0 "$name-klein.png")"
done
adb shell pidof "$paket" || { echo "::error::Die App läuft nicht mehr"; gut=0; }
adb logcat -d | grep -E "FATAL EXCEPTION|Fatal signal|UnsatisfiedLink|NoSuchMethod|ClassNotFound.*tafflyns|$paket.*(Exception|panic)|RustStdoutStderr" | cut -c1-220 | head -20 || true
if adb logcat -d | grep -qE "FATAL EXCEPTION|Fatal signal"; then gut=0; fi
[ "$gut" = 1 ] || { echo "::error::Die Android-App startet nicht richtig"; exit 1; }
