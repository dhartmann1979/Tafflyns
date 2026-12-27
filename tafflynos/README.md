# TafflynOS

Firmware für den **Raspberry Pi Zero W, Zero 2 W, 3, 4 und 5**, ohne Linux darunter. Sie startet in Sekunden und wird die Basis der [Tafflyns](https://github.com/dhartmann1979/Tafflyns).

> **Vorschau.** Im Emulator geprüft, auf echten Geräten erst in Teilen.

## Was geht

- **Einrichten ohne Bildschirm:** TafflynOS öffnet ein eigenes WLAN, ein Assistent fragt nach Land, Heimnetz und Adresse (automatisch oder fest)
- **Webinterface** unter `http://tafflyns-pi.local`, mit Passwort
- **Funkbrücke** (ESP32, mit oder ohne Display) finden und koppeln
- **Module zum An- und Ausschalten:** Wetter, Radio, Sprache, Home Assistant, Google Home, Ansagen auf Sonos, TafflynMesh und mehr. Ab Werk ist alles aus
- **TafflynMesh:** ein Repeater für [MeshCore](https://github.com/meshcore-dev/MeshCore). Der Funk kommt von einem Modem im Heimnetz mit dem Protokoll von [openHop Modem](https://github.com/openhop-dev/openhop_modem)

## Updates

TafflynOS und die Funkbrücke sehen zu jeder vollen Stunde hier nach, ob es etwas Neues gibt, und spielen es selbst ein. Sie nehmen nur, was richtig unterschrieben ist. Eine neue Fassung läuft erst zur Probe: Kommt sie drei Minuten lang nicht ins Heimnetz oder bleibt sie hängen, startet wieder die alte.

## Bauen

Unter Linux mit `git`, `make`, `mtools`, `g++-aarch64-linux-gnu`, `gcc-arm-none-eabi` und `libstdc++-arm-none-eabi-newlib`:

```
python3 tafflynos/bauen.py
```

Ergebnis: `build-pi/TafflynOS-v….img.xz`, aufspielen mit dem Raspberry Pi Imager („Eigenes Image“). Bluetooth kann TafflynOS nicht.

## Lizenz

Der Quelltext in diesem Ordner steht unter der **GNU GPL, Version 3 oder später** ([LICENSE](LICENSE)). Er baut auf [Circle](https://github.com/rsta2/circle) von R. Stange auf.

**Nicht dabei und nicht frei:** die Tafflyns selbst, also ihre Figuren, Zeichnungen, Animationen und ihr Verhalten. Sie sind eigene Werke, alle Rechte vorbehalten. Ohne sie zeigt TafflynOS ein Funksymbol.
