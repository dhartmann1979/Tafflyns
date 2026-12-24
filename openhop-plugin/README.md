# Tafflyn-Post für openHop

Ein Plugin für [openHop Repeater](https://github.com/openhop-dev/openhop_repeater). Es bringt Briefe der [Tafflyns](https://github.com/dhartmann1979/Tafflyns) über LoRa zu Freunden, auch dorthin, wo das eigene WLAN nicht reicht.

> **Vorschau 0.1.0.** Zwei openHop-Knoten können damit schon Probepäckchen austauschen. **Echte Briefe gehen noch nicht:** Die Firmware der Tafflyn-Basis kann das Plugin noch nicht koppeln, das kommt mit einer späteren Version. Geprüft ist es am PC mit dem echten Plugin-Verwalter und den echten Companions von openHop. Dazwischen lag eine nachgebildete Funkstrecke, über echtes LoRa ist noch nichts gelaufen.

| Teil | Stand |
|---|---|
| Installieren, Einstellungen, Statusseite | geht |
| Probepäckchen zwischen zwei Knoten, mit Empfangsbestätigung | geht, über echtes LoRa noch nicht erprobt |
| Anmelden an der Basis, Briefe annehmen und abliefern | im Plugin fertig, geprüft mit einer nachgebauten Basis |
| Kopplungscode und Briefe auf der Basis | fehlt noch in der Firmware |

## Installieren

Du brauchst openHop Repeater mit Plugin-Verwalter und einem LoRa-Funkgerät.

1. Die `.whl`-Datei von der **[Release-Seite](https://github.com/dhartmann1979/Tafflyns/releases/tag/openhop-post-v0.1.0)** laden.
2. Im Dashboard unter **System → Plugins** auf **Install wheel** tippen und die Datei wählen. Einen Link zum Repository nimmt openHop dort nicht an.
3. Unter **Rooms, Companions → Companions** einen **eigenen Companion** nur für die Post anlegen, mit eigenem Port.
4. Das Plugin auf **Installed** einschalten und seine Seite öffnen. Dort den Port des Companions eintragen und speichern.

> **Nimm nicht den Companion, den du mit der MeshCore-App benutzt.** openHop erlaubt je Companion nur eine Verbindung. Außerdem holt das Plugin alle Nachrichten ab und verwirft, was keine Post von eingetragenen Freunden ist.

Läuft openHop in Docker, findet es `tafflyns.local` meist nicht. Trage dann die IP-Adresse der Basis ein.

**Neue Version:** Plugin ausschalten, neue Datei installieren, wieder einschalten. Einstellungen und wartende Post bleiben erhalten.

## Ausprobieren

![Statusseite des Plugins](bilder/statusseite.png)

1. Beide Seiten installieren das Plugin und tauschen den Schlüssel aus, der unter **Dein Knoten** steht.
2. Jeder trägt den anderen unter **Freunde** ein.
3. Unter **Probepäckchen an** den Freund wählen und speichern. Nach spätestens etwa acht Minuten steht unter **Letzte Probe**, ob es angekommen ist.

## Was es sendet

- **Nichts von selbst.** Es sendet nur Päckchen, die die Basis aufgibt, und das Probepäckchen, das du auslöst. Es antwortet auf keine Nachricht. Empfangsbestätigungen verschickt openHop selbst.
- **Nur an eingetragene Freunde**, als verschlüsselte Direktnachricht, nie in einen Kanal. Kennt openHop den Weg zum Freund noch nicht, leitet das Netz die erste Nachricht über alle Knoten weiter.
- **Höchstens 60 Päckchen je Stunde**, einstellbar von 1 bis 200, Wiederholungen mitgezählt. Die Grenze gilt auch nach einem Neustart. Zwischen zwei Päckchen liegen mindestens 3 Sekunden. Für die erlaubte Sendezeit in deinem Band bleibst du selbst verantwortlich.
- **Drei Versuche**, mit 1 und 5 Minuten Pause. Danach entscheidet die Basis, ob sie es später noch einmal versucht. Nach 24 Stunden verfällt ein Päckchen.
- **Ausschalten wirkt sofort:** Ohne **Über LoRa senden** werden auch wartende Päckchen abgesagt.

## Was es speichert und sieht

- **Den Inhalt der Briefe soll es nie lesen können:** Die Basis versiegelt sie, bevor sie das Plugin erreichen. Sichtbar bleiben Absender- und Zielknoten, Größe und Zeit.
- Höchstens 500 Päckchen je Richtung warten in einer Datei im Datenordner des Plugins, bis sie bestätigt sind.
- Der Kopplungscode wandert beim ersten Start aus den Einstellungen in eine eigene Datei. Andere Plugins laufen unter demselben Konto und könnten sie trotzdem lesen. Installiere nur Plugins, denen du vertraust.
- Verbindungen gibt es nur zu deinem Companion und deiner Basis im Heimnetz. Das Plugin ruft nichts aus dem Internet ab und braucht keine weiteren Pakete.

## Einstellungen

| Name | Vorgabe | Bedeutung |
|---|---|---|
| `companion_host`, `companion_port` | `127.0.0.1`, `5000` | der eigene Companion für die Post |
| `basis` | `tafflyns.local` | Adresse der Tafflyn-Basis |
| `code` | leer | Kopplungscode der Basis, wird nach dem Start geleert |
| `freunde` | leer | Liste aus `name` und `knoten` (öffentlicher Schlüssel, 64 Zeichen) |
| `senden` | an | aus = es geht nichts über LoRa hinaus |
| `je_stunde` | 60 | höchstens so viele Päckchen je Stunde |
| `probe` | leer | Schlüssel des Freundes, der ein Probepäckchen bekommt |

## Format über LoRa

Eine MeshCore-Textnachricht an einen Kontakt: `TP1:` und dahinter das versiegelte Päckchen als Base64, höchstens 117 Byte Inhalt. Probepäckchen beginnen mit `TP0:`. Damit können sich auch andere Poststellen beteiligen, die dasselbe Format sprechen.

## Selbst bauen und prüfen

Python ab 3.10. Die Tests in `test_openhop.py` brauchen zusätzlich [openhop_core](https://github.com/openhop-dev/openhop_core).

```sh
pip install build
python -m build --wheel
PYTHONPATH=. python -m unittest discover -s tests
```

## Rechte

© 2026 Daniel (dhartmann1979). Alle Rechte vorbehalten. Private Nutzung ist kostenlos erlaubt, Verändern und Weitergeben nicht. Näheres in den [Nutzungsbedingungen](LICENSE). Das Plugin ist kein offizielles Projekt von openHop oder MeshCore und steht nicht in deren Plugin-Katalog.
