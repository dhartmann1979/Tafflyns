# TafflynOS

Firmware für den **Raspberry Pi Zero 2 W**, ohne Linux darunter. Sie startet in Sekunden und wird die Basis der [Tafflyns](https://github.com/dhartmann1979/Tafflyns).

> **Vorschau 0.1.2.** Im Emulator geprüft, auf einem echten Pi noch nicht. Ein fertiges Abbild gibt es erst nach dieser Prüfung.

## Was geht

- Einrichten ohne Bildschirm: TafflynOS öffnet ein eigenes WLAN, ein Assistent fragt nach deinem Heimnetz
- Webinterface unter `http://tafflyns-pi.local`
- Funkbrücke (ESP32) im Heimnetz finden und mit einer Zahl koppeln, die auf beiden Seiten steht

## Was kommt: TafflynMesh

Ein MeshCore-Repeater und das Postamt der Tafflyns in einem, ganz über das Webinterface gesteuert. Grundlage ist das offizielle [MeshCore](https://github.com/meshcore-dev/MeshCore). Der Funk kommt von einem Modem im Heimnetz, mit dem Protokoll von [openHop Modem](https://github.com/openhop-dev/openhop_modem). Als Repeater hilft TafflynMesh allen im Netz, auch ohne Tafflyns.

## Bauen

Unter Linux mit `git`, `make`, `mtools` und `g++-aarch64-linux-gnu`:

```
python3 tafflynos/bauen.py
```

Ergebnis: `build-pi/TafflynOS-v….img.xz`, aufspielen mit dem Raspberry Pi Imager („Eigenes Image“). Bluetooth kann TafflynOS nicht.

## Lizenz

Der Quelltext in diesem Ordner steht unter der **GNU GPL, Version 3 oder später** ([LICENSE](LICENSE)). Er baut auf [Circle](https://github.com/rsta2/circle) von R. Stange auf.

**Nicht dabei und nicht frei:** die Tafflyns selbst, also ihre Figuren, Zeichnungen, Animationen und ihr Verhalten. Sie sind eigene Werke, alle Rechte vorbehalten. Ohne sie zeigt TafflynOS ein Funksymbol.
