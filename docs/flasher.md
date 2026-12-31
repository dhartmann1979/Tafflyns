# Tafflyns Flasher

![Tafflyns Flasher: macht Boards und SD-Karten startklar](bilder/marke/flasher.png)

Der **Tafflyns Flasher** ist ein eigenes Programm für Windows, macOS, Linux und Android. Er bringt Firmware per USB auf deine Boards und schreibt TafflynOS auf SD-Karten.

1. [Installieren](#1-installieren)
2. [Der Start](#2-der-start)
3. [Ein Board flashen](#3-ein-board-flashen)
4. [Eine Basis gleich einrichten](#4-eine-basis-gleich-einrichten)
5. [Weitere Optionen](#5-weitere-optionen)
6. [Eine SD-Karte schreiben](#6-eine-sd-karte-schreiben)
7. [Schutz vor dem falschen Laufwerk](#7-schutz-vor-dem-falschen-laufwerk)
8. [Ohne Internet](#8-ohne-internet)
9. [Am Handy mit Android](#9-am-handy-mit-android)
10. [Wenn es klemmt](#10-wenn-es-klemmt)
11. [Was geprüft ist](#11-was-geprüft-ist)

## 1. Installieren

Lade die Datei für dein System direkt hier. Alle Dateien samt Prüfsummen liegen im [Release Tafflyns Flasher](https://github.com/dhartmann1979/Tafflyns/releases/tag/flasher-v1.1.0).

| System | Datei | So geht es |
|---|---|---|
| **Windows** | [setup.exe laden](https://github.com/dhartmann1979/Tafflyns/releases/download/flasher-v1.1.0/Tafflyns-Flasher_1.1.0_x64-setup.exe) | Doppelklick. Warnt Windows, dann **Weitere Informationen** und **Trotzdem ausführen** |
| **macOS** | [dmg laden](https://github.com/dhartmann1979/Tafflyns/releases/download/flasher-v1.1.0/Tafflyns-Flasher_1.1.0_universal.dmg) | Öffnen und in den Ordner Programme ziehen. Beim ersten Start in den Systemeinstellungen unter **Datenschutz & Sicherheit** erlauben |
| **Debian, Ubuntu, Mint** | [deb laden](https://github.com/dhartmann1979/Tafflyns/releases/download/flasher-v1.1.0/Tafflyns-Flasher_1.1.0_amd64.deb) | Doppelklick oder `sudo apt install ./Datei.deb` |
| **Fedora, openSUSE** | [rpm laden](https://github.com/dhartmann1979/Tafflyns/releases/download/flasher-v1.1.0/Tafflyns-Flasher-1.1.0-1.x86_64.rpm) | Doppelklick oder `sudo dnf install ./Datei.rpm` |
| **Arch, CachyOS und andere** | [AppImage laden](https://github.com/dhartmann1979/Tafflyns/releases/download/flasher-v1.1.0/Tafflyns-Flasher_1.1.0_amd64.AppImage) | Rechtsklick, ausführbar machen, starten |
| **Android** ab 10 | [apk laden](https://github.com/dhartmann1979/Tafflyns/releases/download/flasher-v1.1.0/Tafflyns-Flasher_1.1.0_android.apk) | Antippen und das Installieren aus dem Browser erlauben. Mehr dazu [weiter unten](#9-am-handy-mit-android) |

Die Warnungen kommen, weil das Programm nicht bei Microsoft oder Apple angemeldet ist. Neue Fassungen findet es selbst, du siehst sie unter **Info**.

**Linux:** Für Boards per USB muss dein Benutzer in der Gruppe `dialout` (Debian, Ubuntu, Fedora) oder `uucp` (Arch, CachyOS) sein. Fehlt das, zeigt die Startseite den passenden Befehl zum Kopieren.

## 2. Der Start

![Startseite mit den zwei Wegen Board per USB und SD-Karte](bilder/flasher/start.png)

Hier wählst du, was du machen möchtest: **Board per USB** oder **SD-Karte**. Unter jedem Weg steht, ob schon etwas angesteckt ist. Hell und Dunkel stellst du unter **Info** um.

## 3. Ein Board flashen

Steck das Board mit einem **Datenkabel** an den Computer. Reine Ladekabel gehen nicht. Hat das Gerät LoRa, schraub vorher die Antenne an.

### Schritt 1: Hardware

![Aufgeklappte Liste mit der Hardware](bilder/flasher/board_liste.png)

Klapp die Liste auf und wähle dein Board. Sie ist sortiert nach dem, was es werden soll: Mainmodul, Basis oder Funkbrücke. **Passt** oder **könnte es sein** steht bei allem, was zum angesteckten Gerät passt. **Ungetestet** heißt: Die Firmware lief noch nie auf einem echten Board dieser Art.

Die Liste kommt immer live von GitHub. Neue Boards erscheinen von selbst, ohne dass du das Programm aktualisierst. **Neu laden** holt sie sofort noch einmal.

### Schritt 2: Port

![Aufgeklappte Liste mit den Ports](bilder/flasher/port_liste.png)

Das ist der USB-Anschluss, an dem dein Board steckt. Die Liste füllt sich von selbst, sobald du etwas ansteckst. Meist ist der richtige Port schon gewählt.

**Board erkennen** liest Chip, Speicher und die laufende Version aus und ändert nichts. Mach das ruhig immer zuerst.

### Schritt 3: Image

![Aufgeklappte Liste mit den Images](bilder/flasher/image_liste.png)

Die neueste Version ist schon gewählt. Eine Testversion erscheint nur, wenn es gerade eine gibt. Mit **Eigene Datei** nimmst du eine `.bin` von deinem Rechner.

### Schritt 4: Wie soll geflasht werden?

| Auswahl | Was passiert | Wann |
|---|---|---|
| **Aktualisieren, Spielstand behalten** | Schreibt nur, was sich geändert hat. Tafflyn, WLAN und Kopplungen bleiben | Es läuft schon Tafflyns-Firmware darauf |
| **Komplett neu** | Löscht alles und schreibt frisch. Vorher macht das Programm auf Wunsch eine Sicherung | Beim ersten Mal oder wenn etwas klemmt |

![Alles gewählt, das Board ist erkannt](bilder/flasher/board.png)

### Flashen

Drück **Flashen** und lass das Kabel stecken. Rechts siehst du, wie weit es ist. Zum Schluss liest das Programm alles noch einmal zurück und startet das Board neu.

| Läuft | Fertig |
|---|---|
| ![Fortschritt beim Flashen](bilder/flasher/board_laeuft.png) | ![Geschafft](bilder/flasher/board_fertig.png) |

Bricht es ab, ist nichts kaputt. Starte einfach noch einmal.

## 4. Eine Basis gleich einrichten

![Basis einrichten](bilder/flasher/basis_einrichten.png)

Hängt eine Basis am Kabel, kannst du ihr hier Name, Funkkanal, WLAN und das Passwort fürs Webinterface geben. Nach dem Flashen öffnet sich das von selbst, sonst unter **Weitere Optionen**, **Serielle Ansicht öffnen**. Die Passwörter gehen nur über das Kabel, das Programm merkt sie sich nicht.

## 5. Weitere Optionen

![Weitere Optionen](bilder/flasher/optionen.png)

| Punkt | Wozu |
|---|---|
| **Nach dem Schreiben prüfen** | Vergleicht den Speicher mit der Firmware. Lass es an |
| **Danach neu starten** | Aus: Das Board wartet im Boot-Modus |
| **Board steht schon im Boot-Modus** | Wenn du es von Hand hineingebracht hast |
| **Baudrate** | Bei Abbrüchen eine kleinere nehmen |
| **Sicherung machen** | Kopiert den ganzen Speicher nach `Downloads/tafflyns-sicherungen`. Darin stehen auch Passwörter, gib die Datei nicht weiter |
| **Sicherung zurückspielen** | Stellt genau diesen Stand wieder her |
| **Nur löschen** | Danach ist das Gerät leer |
| **Serielle Ansicht öffnen** | Zeigt, was das Gerät meldet |

## 6. Eine SD-Karte schreiben

Damit machst du eine Karte mit [TafflynOS](handbuch.md#22-tafflynos-die-basis-auf-dem-raspberry-pi) für Raspberry Pi, Banana Pi oder Orange Pi. Gut sind 8 bis 64 GB. **Alles auf der Karte wird gelöscht.**

![SD-Karte schreiben mit aufgeklappter Kartenliste](bilder/flasher/sdkarte_liste.png)

1. **Hardware:** Wähle deinen kleinen Rechner. Auch diese Liste kommt live von GitHub.
2. **Image:** Die neueste Fassung ist schon gewählt. **Eigene Datei** nimmt eine `.img` oder `.img.xz`.
3. **SD-Karte:** Klapp die Liste auf und wähle deine Karte. Zum Wiedererkennen stehen Größe und Namen dabei. Vorausgewählt ist nie etwas.
4. **WLAN:** Trag es gleich ein, dann ist der kleine Rechner sofort im Heimnetz. Oder schalte es aus und richte es später am Handy ein.

![Alles ausgefüllt](bilder/flasher/sdkarte.png)

Drück **Schreiben**. Das Programm fragt noch einmal nach, und der Knopf geht erst, wenn du das Löschen erlaubst:

![Sicherheitsfrage mit Name, Größe und Inhalt der Karte](bilder/flasher/sdkarte_frage.png)

Fragt dein Computer nach dem Passwort, ist das richtig so: Karten beschreiben darf nur der Verwalter. Danach wird geladen, geschrieben und geprüft:

![Fortschritt beim Schreiben](bilder/flasher/sdkarte_laeuft.png)

Steck die Karte in den kleinen Rechner und schalte ihn ein. [So geht es weiter](handbuch.md#einrichten).

## 7. Schutz vor dem falschen Laufwerk

- In der Liste stehen nur Wechseldatenträger. Systemplatten, USB-Festplatten und fest eingebauter Speicher erscheinen nie.
- Keine Karte ist vorausgewählt, auch nicht die einzige.
- Du siehst Größe und Namen dessen, was darauf liegt.
- Karten über 256 GB bekommen eine Warnung, denn das könnte ein Sicherungslaufwerk sein.
- Kurz vor dem Schreiben sieht das Programm noch einmal nach, ob es genau diese Karte ist.

**USB-Sticks melden sich wie SD-Karten.** Zieh sie zur Sicherheit vorher ab.

## 8. Ohne Internet

![Meldung ohne Internet](bilder/flasher/ohne_internet.png)

Im Programm steckt keine Firmware, damit nie etwas Veraltetes auf dein Gerät kommt. Ohne Internet bleiben die Listen darum leer. Verbinde dich und drück **Noch einmal versuchen**.

Das geht trotzdem: eine Sicherung machen oder zurückspielen, ein Gerät löschen, eine Basis einrichten und eine SD-Karte aus einer **eigenen Datei** schreiben.

## 9. Am Handy mit Android

Der Flasher sieht am Handy genauso aus und macht dieselben Schritte. Das Board oder der Kartenleser steckt direkt am Handy.

| Start | Board erkannt | SD-Karte |
|---|---|---|
| ![Startseite am Handy](bilder/flasher/android_start.png) | ![Ein Board ist gewählt und erkannt](bilder/flasher/android_board.png) | ![Hardware, Image und Karte sind gewählt](bilder/flasher/android_sdkarte.png) |

**Das brauchst du:**

- Android 10 oder neuer und einen USB-Anschluss, an dem Geräte laufen (OTG). Manche Handys haben dafür in den Einstellungen einen Schalter **OTG**.
- Für Boards ein Datenkabel von USB-C auf USB-C oder einen OTG-Adapter.
- Für SD-Karten einen **USB-Kartenleser**.

**So geht es:**

1. Steck Board oder Kartenleser an und öffne den Flasher.
2. Android fragt, ob der Flasher das USB-Gerät benutzen darf. Tippe auf **OK**. Hast du abgelehnt, hilft bei der Karte **Noch einmal fragen**.
3. Alles Weitere geht wie am Computer. Lass den Flasher offen und das Kabel stecken, bis er fertig ist. Der Bildschirm bleibt so lange an.

**Der eingebaute Kartenschacht im Handy geht nicht.** Android lässt kein Programm eine ganze Karte darin beschreiben. Nimm dafür den USB-Kartenleser.

Ein Handy liefert nur wenig Strom. Startet das Board immer wieder neu, hilft ein USB-Hub mit eigenem Netzteil. Eine Sicherung liegt danach unter `Downloads/tafflyns-sicherungen`.

Eine neue Fassung meldet der Flasher unter **Info**. **Laden** öffnet sie im Browser, dann installierst du sie einfach darüber.

## 10. Wenn es klemmt

| Problem | Das hilft |
|---|---|
| Kein Port in der Liste | Anderes Kabel und anderen Anschluss probieren. Unter Windows brauchen manche Boards den Treiber für CP210x oder CH340 |
| Das Board antwortet nicht | Boot-Modus von Hand: BOOT gedrückt halten, kurz RST drücken, BOOT loslassen. Wie es bei deinem Board geht, steht im Programm unter **Anleitung** |
| Abbruch beim Schreiben | Unter **Weitere Optionen** eine kleinere Baudrate wählen, Kabel direkt an den Computer statt an einen Verteiler |
| Das Board erscheint am Handy nicht | Anderes Kabel oder OTG-Adapter nehmen, den Schalter **OTG** in den Einstellungen suchen |
| Zugriff verweigert (Linux) | Den Befehl von der Startseite ausführen, danach ab- und wieder anmelden |
| **Aktualisieren** geht nicht | Der Speicher ist anders aufgeteilt oder leer. Dann hilft nur **Komplett neu** |
| Die SD-Karte erscheint nicht | Den kleinen Schieber für den Schreibschutz prüfen, Karte neu einstecken |
| GitHub lässt nichts mehr laden | GitHub begrenzt die Abfragen je Stunde. Etwas später noch einmal versuchen |

## 11. Was geprüft ist

| | |
|---|---|
| **Geprüft** | Unter Linux: das Programm mit Fenster, die Listen von GitHub, das Schreiben und Prüfen auf nachgebaute Karten. Dass es auf Ubuntu 26.04 startet. Die Schritte beim Flashen mit einem nachgebauten Speicher. Unter Android: das Programm im Emulator, das Flashen mit einem nachgebauten Chip und das Schreiben mit einem nachgebauten Kartenleser |
| **Noch nicht geprüft** | Eine echte SD-Karte, ein echtes Board mit diesem neuen Programm, die Passwortfrage, unter Windows und macOS das Benutzen, und ein echtes Handy |

Nimm für den ersten Versuch eine Karte, auf der nichts Wichtiges liegt, und mach bei einem Board vorher eine Sicherung.

Der Tafflyns Flasher gehört zu den [Tafflyns](https://github.com/dhartmann1979/Tafflyns). © 2026 Daniel (dhartmann1979), alle Rechte vorbehalten.
