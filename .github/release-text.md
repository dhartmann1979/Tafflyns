**Boards flashen oder eine SD-Karte schreiben?** Das macht der **Tafflyns Flasher**, ein eigenes Programm: [Hier herunterladen](https://github.com/dhartmann1979/Tafflyns/blob/main/docs/flasher.md#1-installieren)

| Datei | Wofür |
|---|---|
| `Tafflyns_…_amd64.AppImage`, `.deb`, `.rpm` | Tafflyns-App für Linux |
| `Tafflyns_…-setup.exe`, `.msi` | Tafflyns-App für Windows (beim ersten Start „Weitere Informationen“, dann „Trotzdem ausführen“) |
| `Tafflyns_…_universal.dmg` | Tafflyns-App für macOS (beim ersten Mal in den Systemeinstellungen unter „Datenschutz & Sicherheit“ erlauben) |
| `Tafflyns_…_android.apk` | Handy-App für Android 10 oder neuer. `Tafflyns.apk` ist dieselbe Datei, ältere Apps suchen ihr Update unter diesem Namen |
| `Tafflyn-Uhr-{VERSION}.rpk` | Uhren-App für die Redmi Watch 6, zusammen mit der Handy-App derselben Version |
| `tafflyns-<Modul>-<Board>-….bin` | Firmware für jedes Modul und Board: `….bin` komplett für leere Boards, `…-update.bin` für Updates. Aufspielen per USB mit dem [Tafflyns Flasher](https://github.com/dhartmann1979/Tafflyns/blob/main/docs/flasher.md) |
| `tafflyns-matrixuhr-…` | LED-Matrix-Uhr mit ESP8266: `…-flasher-….html` in Edge oder Chrome öffnen und per USB aufspielen, danach kommt neue Firmware per Funk. `…-neulinken-….zip` braucht nur, wer den Arduino-Kern (LGPL) darin austauschen will |
| `Tafflyns-Badge-BG02-….ufw` | Firmware fürs runde Badge BG02. Handy-App, TafflynOS und TafflynOS Mini holen sie von selbst (die `.tbf` daneben ist für ältere Fassungen). Enthält Bibliotheken des Chipherstellers JieLi (Zhuhai Jieli Technology), die Rechte daran liegen bei JieLi |
| `tafflynmesh-modem-<Board>-….bin` | Firmware für Funkmodems (Heltec): `….bin` komplett ab Adresse 0x0, `…-update.bin` für Updates. Ist ein Modem mit TafflynOS verbunden, kommt sie von selbst. Baut auf [MeshCore](https://github.com/meshcore-dev/MeshCore) auf (MIT-Lizenz) |
| `tafflyns-gehaeuse-stl-…`, `tafflyns-aufsaetze-stl-…` | Druckdateien (STL) für Gehäuse mit Basis-Sockel und Aufsätze |
| `Tafflyns-Druckdateien-{VERSION}.zip` | Druckdateien, nach Gerät sortiert |
| `SHA256SUMS.txt` | Prüfsummen |

Die Pakete „Source code“ legt GitHub von selbst an. Sie enthalten nur die Seiten dieses Repositorys, nicht den Quellcode von Tafflyns.
