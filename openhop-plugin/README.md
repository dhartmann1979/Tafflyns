# Tafflyn-Post für openHop

Ein Plugin für [openHop Repeater](https://github.com/openhop-dev/openhop_repeater). Es bringt Briefe der [Tafflyns](https://github.com/dhartmann1979/Tafflyns) über LoRa zu Freunden, auch dorthin, wo das eigene WLAN nicht reicht.

> **Vorschau 0.4.0. Echte Briefe gehen**, zusammen mit einer Tafflyn-Basis ab Firmware **1.1 (Test 4)**. Basen mit 1.0 oder älter haben die Seite „Post“ nicht. Geprüft ist die ganze Strecke am PC: zwei Basen im Emulator, zweimal dieses Plugin, zwei echte Companions von openHop. Dazwischen lag eine nachgebildete Funkstrecke, **über echtes LoRa ist noch nichts gelaufen**.

## Installieren

Du brauchst openHop Repeater mit Plugin-Verwalter und einem LoRa-Funkgerät.

1. Die `.whl`-Datei von der **[Release-Seite](https://github.com/dhartmann1979/Tafflyns/releases/tag/openhop-post-v0.4.0)** laden.
2. Im Dashboard unter **System → Plugins** auf **Install wheel** tippen und die Datei wählen. Einen Link zum Repository nimmt openHop dort nicht an.
3. Unter **Rooms, Companions → Companions** einen **eigenen Companion** nur für die Post anlegen, mit eigenem Port, zum Beispiel 5010.
4. Das Plugin auf **Installed** einschalten und seine Seite öffnen. Dort den Port des Companions eintragen und speichern. Neben **openHop** steht dann „verbunden“.

> **Nimm nicht den Companion, den du mit der MeshCore-App benutzt.** openHop erlaubt je Companion nur eine Verbindung. Außerdem holt das Plugin alle Nachrichten ab und verwirft, was keine Post von Freunden ist.

**Neue Version:** Plugin ausschalten, neue Datei installieren, wieder einschalten. Einstellungen, Kopplung und wartende Post bleiben erhalten.

## Mit der Basis koppeln

Gekoppelt wird mit deiner **Tafflyn-Basis**, nicht mit einer Tafflyn-Poststelle. Beide Geräte müssen im selben Heimnetz sein.

1. Auf der Seite des Plugins auf **Basis im Netzwerk suchen** tippen. Nach ein paar Sekunden steht deine Basis da.
2. **Koppeln** tippen. Das Plugin zeigt eine sechsstellige Zahl.
3. Im Webinterface der Basis unter **Zuhause, Post** steht dieselbe Zahl. Vergleichen und bestätigen, fertig. Ohne dieses Ja koppelt sich nichts.

![Das Plugin zeigt die Zahl zum Vergleichen](bilder/koppeln.png)

Das Koppeln mit der Zahl braucht eine Basis ab der nächsten Teststufe von 1.1, nach Test 10. Dort findet auch **Module suchen** an der Basis dein openHop. Ältere Basen findet die Suche ebenfalls, dann geht es mit dem Kopplungscode weiter:

1. Im Webinterface der Basis die Seite **Post** öffnen und auf **openHop koppeln** tippen. Der Code `TP1-…` gilt 10 Minuten und nur einmal. Nach einem Neustart der Basis ist er weg.
2. Auf der Seite des Plugins bei der gefundenen Basis auf **Mit Code koppeln** tippen und ihn eintragen. Findet die Suche nichts, trag unter **Von Hand koppeln** auch die IP-Adresse der Basis ein.

Neben **Tafflyn-Basis** steht danach „verbunden“, und die Basis zeigt auf der Seite **Post** ihren Freundescode `TF1-…`. Klappt etwas nicht, steht der Grund an derselben Stelle.

**openHop in Docker** sieht dein Heimnetz nur mit `network_mode: host`. Sonst hilft die IP-Adresse der Basis mit dem Kopplungscode.

## Der erste Brief

1. Tauscht eure Freundescodes `TF1-…` aus und tragt sie gegenseitig auf der Seite **Post** eurer Basis ein. Im Plugin müsst ihr keine Freunde eintragen, es bekommt sie von der Basis.
2. Vergleicht am Telefon die sechsstellige Zahl. Sie muss auf beiden Seiten gleich sein.
3. Auf **Brief schreiben** tippen. Ein kurzer Brief braucht ein Päckchen, ein voller fünf.

Der Freund braucht ebenfalls eine Tafflyn-Basis und einen Postweg, also openHop mit diesem Plugin oder eine Tafflyn-Poststelle. Beide müssen mit denselben Funkeinstellungen arbeiten. Die Poststelle nutzt 869,618 MHz, 62,5 kHz und SF8, wie MeshCore in der EU.

## Nur die Funkstrecke probieren

![Statusseite des Plugins](bilder/statusseite.png)

Das geht auch ohne Basis. Tragt euch im Plugin gegenseitig unter **Freunde** ein, mit dem Schlüssel unter **Dein Knoten im MeshCore-Netz**. Wähl dann unter **Probepäckchen an** den Freund und speichere. Nach spätestens etwa acht Minuten steht unter **Letzte Probe**, ob es angekommen ist.

## Was es sendet

- **Nichts von selbst.** Es sendet nur Päckchen, die die Basis aufgibt, und das Probepäckchen, das du auslöst. Die Basis gibt neben Briefen auch Quittungen auf und nennt Freunden die Namen der Tafflyns, die bei dir wohnen. Es antwortet auf keine Nachricht. Empfangsbestätigungen verschickt openHop selbst.
- **Nur an Freunde**, die auf der Basis oder im Plugin eingetragen sind, als verschlüsselte Direktnachricht, nie in einen Kanal. Kennt openHop den Weg zum Freund noch nicht, leitet das Netz die erste Nachricht über alle Knoten weiter.
- **Höchstens 60 Päckchen je Stunde**, einstellbar von 1 bis 200, Wiederholungen mitgezählt. Die Grenze gilt auch nach einem Neustart. Zwischen zwei Päckchen liegen mindestens 3 Sekunden. Für die erlaubte Sendezeit in deinem Band bleibst du selbst verantwortlich.
- **Drei Versuche**, mit 1 und 5 Minuten Pause. Danach entscheidet die Basis, ob sie es später noch einmal versucht. Nach 24 Stunden verfällt ein Päckchen.
- **Ausschalten wirkt sofort:** Ohne **Über LoRa senden** werden auch wartende Päckchen abgesagt.

## Was es speichert und sieht

- **Den Inhalt der Briefe soll es nie lesen können:** Die Basis versiegelt sie, bevor sie das Plugin erreichen. Sichtbar bleiben Absender- und Zielknoten, Größe und Zeit.
- Höchstens 500 Päckchen je Richtung warten in einer Datei im Datenordner des Plugins, bis sie bestätigt sind.
- Der Kopplungscode wandert beim ersten Start aus den Einstellungen in eine eigene Datei. Andere Plugins laufen unter demselben Konto und könnten sie trotzdem lesen. Installiere nur Plugins, denen du vertraust.
- Für die MeshCore-Karte merkt es sich höchstens 64 Knoten, die sich im Netz selbst vorgestellt haben: Schlüssel, Name, Art, Position, Zahl der Stationen und wann zuletzt gehört. Nach 14 Tagen Stille vergisst es sie. An die Basis gibt es sie nur, wenn deren Firmware danach fragt. Das kommt mit einer späteren Teststufe von 1.1.
- Verbindungen gibt es nur zu deinem Companion und deiner Basis im Heimnetz. Tippst du auf „Basis im Netzwerk suchen“, fragt es dort einmal jede Adresse auf Port 4280. Auf UDP-Port 4283 hört es, ob eine Basis gerade Module sucht. Das Plugin ruft nichts aus dem Internet ab und braucht keine weiteren Pakete.

## Einstellungen

| Name | Vorgabe | Bedeutung |
|---|---|---|
| `companion_host`, `companion_port` | `127.0.0.1`, `5000` | der eigene Companion für die Post |
| `basis` | `tafflyns.local` | Adresse der Tafflyn-Basis, trägt die Suche selbst ein |
| `code` | leer | Kopplungscode der Basis, wird nach dem Start geleert |
| `freunde` | leer | zusätzliche Freunde, die nicht auf der Basis stehen: Liste aus `name` und `knoten` (öffentlicher Schlüssel, 64 Zeichen) |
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
