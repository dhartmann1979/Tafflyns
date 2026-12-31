# Tafflyns

![Tafflyns: kleine Wesen mit eigenem Kopf](docs/bilder/marke/tafflyns.png)

**Tafflyns** sind kleine, lernende Taschen-Wesen auf ESP32-Basis. Sie schlüpfen aus einem Ei, wollen gepflegt und bespielt werden, lernen Wörter, Orte und Menschen kennen und treffen Artgenossen in der Nähe per Funk, ganz ohne Internet.

![Jedes Tafflyn sieht anders aus](docs/bilder/firmware/vielfalt.png)

| Startbildschirm | Menü | Freunde |
|---|---|---|
| ![Startbildschirm](docs/bilder/firmware/home.png) | ![Menü](docs/bilder/firmware/menu.png) | ![Freunde](docs/bilder/firmware/freunde.png) |

- **Jedes ist einmalig:** Aussehen und Charakter entstehen aus dem Ei und daraus, wie du dich kümmerst.
- **Es lernt:** Namen, Wörter, Tricks, Orte und deinen Tagesablauf.
- **Es hat Freunde:** Tafflyns finden sich per Funk, erzählen sich Neuigkeiten und sammeln Karten voneinander.
- **Alles bleibt bei dir:** kein Konto und keine Cloud. Internet nur für Updates.

## Downloads

Alles liegt unter **[Releases](https://github.com/dhartmann1979/Tafflyns/releases)**:

| Was | Für |
|---|---|
| **Tafflyns-App** | Für Linux, Windows und macOS: Tafflyns am PC ausprobieren und Geräte einrichten |
| **[Tafflyns Flasher](docs/flasher.md)** | Firmware per USB auf Boards und TafflynOS auf SD-Karten. Direkt laden: [Windows](https://github.com/dhartmann1979/Tafflyns/releases/download/flasher-v1.1.0/Tafflyns-Flasher_1.1.0_x64-setup.exe), [macOS](https://github.com/dhartmann1979/Tafflyns/releases/download/flasher-v1.1.0/Tafflyns-Flasher_1.1.0_universal.dmg), Linux: [AppImage](https://github.com/dhartmann1979/Tafflyns/releases/download/flasher-v1.1.0/Tafflyns-Flasher_1.1.0_amd64.AppImage), [deb](https://github.com/dhartmann1979/Tafflyns/releases/download/flasher-v1.1.0/Tafflyns-Flasher_1.1.0_amd64.deb), [rpm](https://github.com/dhartmann1979/Tafflyns/releases/download/flasher-v1.1.0/Tafflyns-Flasher-1.1.0-1.x86_64.rpm), [Android](https://github.com/dhartmann1979/Tafflyns/releases/download/flasher-v1.1.0/Tafflyns-Flasher_1.1.0_android.apk) |
| **Tafflyns-App für Android** | Ab Android 10: dein Tafflyn zieht aufs Handy und wieder zurück. Dateiname: `Tafflyns_…_android.apk` mit der Versionsnummer. Hast du schon eine ältere Version, installiere sie einmal von Hand darüber, ohne die alte zu löschen |
| **Tafflyn auf der Uhr** | Redmi Watch 6: `Tafflyn-Uhr-v….rpk`, [so geht es](docs/handbuch.md#auf-der-uhr) |
| **Tafflyn auf dem runden Badge** | Badge BG02: `Tafflyns-Badge-BG02-v….ufw`, die Apps holen sie von selbst, [so geht es](docs/handbuch.md#rundes-badge). Enthält Bibliotheken von JieLi, die Rechte daran liegen bei JieLi |
| **Firmware** | Tafflyns, Basen und Module, je Board eine Datei. Der Tafflyns Flasher lädt die richtige von selbst |
| **Firmware für Funkmodems** | `tafflynmesh-modem-….bin` für sechs Heltec-Boards, in jedem Release. TafflynOS hält deine Modems damit von selbst aktuell |
| **Druckdateien** | `Tafflyns-Druckdateien-v….zip`: alle Gehäuse als STL |
| **[TafflynOS](https://github.com/dhartmann1979/Tafflyns/tree/main/tafflynos)** | Die Basis auf dem Raspberry Pi, mit eigenen Releases (`tafflynos-v…`): Abbild für die SD-Karte und Firmware der Funkbrücke. [So richtest du sie ein](docs/handbuch.md#22-tafflynos-die-basis-auf-dem-raspberry-pi). Freie Software |
| **[Plugin für openHop](https://github.com/dhartmann1979/Tafflyns/tree/main/openhop-plugin)** | Vorschau: bringt die Post der Tafflyns über LoRa zu Freunden, mit einer Basis ab 1.1.0. Eigenes Release, [Anleitung und Download](https://github.com/dhartmann1979/Tafflyns/tree/main/openhop-plugin#installieren) |

Die Apps für PC und Android finden neue Versionen selbst und prüfen jede Datei vor dem Installieren. Zum Ausprobieren brauchst du kein Gerät, in der Tafflyns-App läuft die echte Firmware.

## Geräte

| <img src="docs/bilder/geraete/t-embed.png" width="72" alt=""><br>T-Embed | <img src="docs/bilder/geraete/t-deck.png" width="72" alt=""><br>T-Deck | <img src="docs/bilder/geraete/rundes-geraet.png" width="72" alt=""><br>Rundes Gerät | <img src="docs/bilder/geraete/ohne-display.png" width="72" alt=""><br>Ohne Display |
|:-:|:-:|:-:|:-:|
| <img src="docs/bilder/geraete/basis.png" width="72" alt=""><br>Einfache Basis | <img src="docs/bilder/geraete/display-basis.png" width="72" alt=""><br>Display-Basis | <img src="docs/bilder/geraete/speicherbasis.png" width="72" alt=""><br>Speicherbasis | |
| <img src="docs/bilder/geraete/poststelle.png" width="72" alt=""><br>Poststelle | <img src="docs/bilder/geraete/postkasten.png" width="72" alt=""><br>Postkasten | | |

| | Geräte |
|---|---|
| **Läuft auf echter Hardware** | T-Embed CC1101, T-Deck Plus, einfache Basis (ESP32-S3), TafflynOS auf dem Raspberry Pi 4 mit Funkbrücke |
| **Am PC geprüft, noch nicht auf dem Gerät** | rundes Gerät, Board ohne Display, Display-Basis, Poststelle als Modul, Postkasten, Speicherbasis, Apps für Handy und Uhr |
| **Noch nie gedruckt** | alle Gehäuse. Drucke zuerst das Probeteil |

**Einfachster Anfang:** ein T-Embed als Tafflyn und ein ESP32-S3-Board als Basis, ganz ohne Löten und Drucken.

## Anleitungen

- **[Handbuch](docs/handbuch.md):** alles vom ersten Ei bis zum Umzug aufs Handy, mit Bildern
- **[Tafflyns Flasher](docs/flasher.md):** Firmware aufspielen und SD-Karten schreiben, Schritt für Schritt mit Bildern
- **[Die Geschichte der Tafflyns (PDF)](docs/tafflyns-geschichte.pdf):** wie sie entstanden sind, was schon läuft und was noch kommt, Stand 24.12.2026
- **[Bauanleitung](docs/bauanleitung.md):** jedes Gerät Schritt für Schritt, mit Verdrahtung, Firmware und Zusammenbau
- **[Bestellliste](docs/bestellliste.md):** welche Teile du brauchst und was sie kosten
- **Druckdateien (STL):** [rundes Gerät](druck/gehaeuse), [Display-Basis](druck/displaybasis), [Poststelle](druck/poststelle), [Postkasten](druck/postkasten), [Speicherbasis](druck/speicherbasis), [Nest-Sockel](druck/homestation)

> Tafflyns ist in Entwicklung. Was schon auf echten Geräten geprüft ist und was noch nicht, steht im Handbuch und bei jedem Release.

## Rechte

© 2026 Daniel (dhartmann1979). **Alle Rechte vorbehalten.** Du darfst die fertigen Programme kostenlos privat benutzen und dir Gehäuse und Zubehör für den eigenen Gebrauch drucken und zusammenbauen. Verändern, Weitergeben und Verkaufen sind nicht erlaubt, auch nicht als Bausatz oder fertiges Gerät. Näheres in den [Nutzungsbedingungen](LICENSE), fremde Bestandteile in [THIRD_PARTY.md](THIRD_PARTY.md). Der Quellcode ist nicht öffentlich, ausgenommen das Plugin für openHop. Auch dafür gelten die Nutzungsbedingungen.
