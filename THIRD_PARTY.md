# Fremde Bestandteile

Die [Nutzungsbedingungen](LICENSE) von Tafflyns gelten nicht für die folgenden Bestandteile. Sie behalten ihre eigenen Lizenzen.

| Datei | Enthält | Lizenztexte |
|---|---|---|
| Firmware (`tafflyns-….bin`) | ESP-IDF 5.5.1 (Espressif) mit FreeRTOS, lwIP, Mbed TLS, wpa_supplicant und Newlib; Schrift DejaVu Sans; Stimmerkennung trainiert mit Speech Commands v0.02 (CC BY 4.0); Stimme der Tafflyns gelernt aus Thorsten-Voice (CC0) und Multilingual LibriSpeech (CC BY 4.0) | [firmware.txt](lizenzen/firmware.txt) |
| Tafflyns-App | Tauri und weitere Rust-Pakete, Lucide-Symbole, Schriften Fredoka und Figtree, Emscripten-Laufzeit; außerdem die Firmware | [companion-app.txt](lizenzen/companion-app.txt), [firmware.txt](lizenzen/firmware.txt) |
| Handy-App | ZXing core, LLVM libc++, Schriften Fredoka, Figtree und DejaVu Sans | [handy-app.txt](lizenzen/handy-app.txt), [firmware.txt](lizenzen/firmware.txt) |

## Zusätzlich im AppImage für Linux

Das AppImage bringt unveränderte Bibliotheken aus **Ubuntu 22.04** mit, vor allem WebKitGTK, GTK 3, GLib und GStreamer. Sie stehen überwiegend unter der **LGPL 2.1 oder neuer** ([Text](https://www.gnu.org/licenses/old-licenses/lgpl-2.1.html)) und sind dynamisch eingebunden.

- Quellcode: bei Ubuntu unter [packages.ubuntu.com/jammy](https://packages.ubuntu.com/jammy/), Paketname der Bibliothek suchen, rechts „Source Package“.
- Austauschen: `./Tafflyns_….AppImage --appimage-extract` entpackt alles nach `squashfs-root`. Dort kannst du Dateien in `usr/lib` ersetzen und mit `squashfs-root/AppRun` starten.

`.deb` und `.rpm` enthalten diese Bibliotheken nicht, sie nutzen die deines Systems.
