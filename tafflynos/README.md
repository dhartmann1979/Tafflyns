# TafflynOS

Firmware für den **Raspberry Pi Zero W, Zero 2 W, 3, 4 und 5**, den **Banana Pi M2 Zero** und den **Orange Pi Zero 2** (am besten mit Netzwerkkabel, sein WLAN ist neu und noch nicht auf einer echten Platine geprüft), ohne Linux darunter. Sie startet in Sekunden und wird die Basis der [Tafflyns](https://github.com/dhartmann1979/Tafflyns).

> **Vorschau.** Im Emulator geprüft, auf echten Geräten erst in Teilen.

## Was geht

- **Einrichten ohne Bildschirm:** TafflynOS öffnet ein eigenes WLAN, ein Assistent fragt nach Land, Heimnetz und Adresse (automatisch oder fest)
- **Webinterface** unter `http://tafflyns-pi.local`, mit Passwort
- **Funkbrücke** (ESP32, mit oder ohne Display) finden und koppeln
- **Module zum An- und Ausschalten:** Wetter, Musik, Radio, Sprache, Home Assistant, Google Home, Ansagen auf Netzwerklautsprechern, TafflynMesh und mehr. Ab Werk ist alles aus
- **Musik ohne Cloud:** Lieder auf die SD-Karte laden, der Raspberry Pi spielt sie direkt auf Netzwerklautsprechern: Sonos, Google Nest, Geräte mit DLNA wie Denon, Yamaha oder WiiM, über Home Assistant auch HomePods. Echos spielen Radio und Ansagen
- **Musikanlage:** Tuner, Player und Verstärker als Hi-Fi-Anlage, ohne Scrollen auf einem Bildschirm. Musik und Cover von einer NAS (SMB), Spotify fernsteuern (Premium), Links aus YouTube Music
- **Kino:** Filme, Serien und eigene Videos von einer NAS (SMB) mit Plakat, Weiterschauen auf jedem Gerät, dazu Neues von YouTube-Kanälen ohne Konto
- **Tafflyns Welt:** eine weitläufige 3D-Welt mit den eigenen Tafflyns, abends beleuchtet, mit Wetter, Mond, Planeten und Satelliten wie draußen, der Landschaft deiner Gegend und einer eigenen Zeitung
- **Post und Zuhören:** anderen Eltern schreiben, versiegelt über LoRa und MeshCore, und mitlesen, was die Tafflyns einander erzählen
- **Stammbaum:** Familie jedes Tafflyns, ein Glossar aller Arten zum Entdecken und eine Vorschau möglicher Kinder
- **Systemmonitor und Hardware:** Last, Temperatur, Speicher, alle Geräte, Prozessortakt von–bis einstellbar
- **Alles in einer Datenbank** (SQLite) auf der SD-Karte: übersteht Stromausfälle, pflegt sich jede Woche selbst und legt jede Nacht eine gepackte Sicherung an. Beim Einrichten lässt sie sich zurückholen
- **Radio für Tafflyns:** holt MP3-Sender aus dem Internet und funkt sie über die Funkbrücke per ESP-NOW. Der Decoder ist [minimp3](https://github.com/lieff/minimp3) (CC0).
- **TafflynMesh:** ein Repeater für [MeshCore](https://github.com/meshcore-dev/MeshCore). Der Funk kommt von einem Modem im Heimnetz mit dem Protokoll von [openHop Modem](https://github.com/openhop-dev/openhop_modem)

## Updates

TafflynOS und die Funkbrücke sehen zu jeder vollen Stunde hier nach, ob es etwas Neues gibt, und spielen es selbst ein. Sie nehmen nur, was richtig unterschrieben ist. Eine neue Fassung läuft erst zur Probe: Kommt sie drei Minuten lang nicht ins Heimnetz oder bleibt sie hängen, startet wieder die alte.

Das Funkmodem zeigt ab Firmware 1.2.0 unter seiner Adresse im Heimnetz Statistik, Verläufe und technische Daten und lässt sich dort neu starten. Im Funkland öffnest du die Seite mit einem Klick.

Die Firmware für alle Geräte (Funkbrücken, Funkmodems) legt TafflynOS nach jedem Update auf seiner SD-Karte bereit und behält die laufende und die vorige Fassung. Funkmodems im Heimnetz hält es damit von selbst aktuell, auch solche, die gerade nicht verbunden sind. Ausgenommen sind Modems mit Token, die nicht verbunden sind.

## Bauen

Unter Linux mit `git`, `make`, `mtools`, `g++-aarch64-linux-gnu`, `gcc-arm-none-eabi` und `libstdc++-arm-none-eabi-newlib`:

```
python3 tafflynos/bauen.py
```

Ergebnis: `build-pi/TafflynOS-v….img.xz`, aufspielen mit dem Raspberry Pi Imager („Eigenes Image“). Bluetooth kann TafflynOS nicht.

## Lizenz

Der Quelltext in diesem Ordner steht unter der **GNU GPL, Version 3 oder später** ([LICENSE](LICENSE)). Er baut auf [Circle](https://github.com/rsta2/circle) von R. Stange auf.

**Nicht frei:** die Tafflyns selbst, also ihre Figuren, Zeichnungen, Animationen und ihr Verhalten. `karte/welt/` enthält Tafflyns Welt mit den Figuren als eigenes Werk, **alle Rechte vorbehalten**, siehe [LIZENZ.txt](karte/welt/LIZENZ.txt). Ebenso `karte/lernen/` mit den Seiten Tagebuch, Üben und Spielen, siehe [LIZENZ.txt](karte/lernen/LIZENZ.txt). Dasselbe gilt für die beiden Vorschaubilder der Welt in `einstellungen.html`. Du darfst sie unverändert zusammen mit TafflynOS benutzen und weitergeben. TafflynOS läuft auch ohne sie.
