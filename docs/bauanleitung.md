# Tafflyns · Bauanleitung

Hier steht zu jedem Gerät, was du brauchst, wie du es verdrahtest, wie die Firmware darauf kommt, wie du es zusammenbaust und woran du merkst, dass es läuft. Was die Teile kosten und wo es sie gibt, steht in der [Bestellliste](bestellliste.md), die Bedienung im [Handbuch](handbuch.md).

## Was möchtest du bauen?

**Am einfachsten fängst du so an:** ein fertiges [T-Embed](#t-embed-cc1101) als Tafflyn und ein [ESP32-S3-Entwicklerboard](#einfache-basis) als Basis. Beides läuft auf echter Hardware, und du brauchst weder Lötkolben noch 3D-Drucker.

| | Gerät | Aufgabe | Arbeit | Stand |
|---|---|---|---|---|
| <img src="bilder/geraete/t-embed.png" width="40" alt=""> | [T-Embed CC1101](#t-embed-cc1101) | Tafflyn | nur Firmware | **läuft auf echter Hardware** |
| <img src="bilder/geraete/t-deck.png" width="40" alt=""> | [T-Deck, T-Deck Plus](#t-deck-und-t-deck-plus) | Tafflyn | nur Firmware | **läuft auf echter Hardware** (T-Deck Plus) |
| <img src="bilder/geraete/rundes-geraet.png" width="40" alt=""> | [Rundes Gerät mit Gehäuse](#rundes-gerät-mit-gehäuse) | Tafflyn | drucken, stecken | ungetestet, Gehäuse noch nie gedruckt |
| <img src="bilder/geraete/ohne-display.png" width="40" alt=""> | [Board ohne Display](#tafflyn-ohne-display) | Tafflyn | nur Firmware | ungetestet |
|  | [Sprachstation](#sprachstation) | Tafflyn mit Ohren und Stimme | elf Kabel | ungetestet |
| <img src="bilder/geraete/basis.png" width="40" alt=""> | [Einfache Basis](#einfache-basis) | Basis | nur Firmware | **läuft auf echter Hardware** |
|  | [Mini-Basis mit Display und Sprache](#mini-basis-mit-display-und-sprache) | Basis mit Gesicht, Ohren und Stimme | bis zu 24 Kabel, Stiftleisten löten | ungetestet |
| <img src="bilder/marke/tafflynos-icon.png" width="40" alt=""> | [TafflynOS-Haus](#tafflynos-haus-raspberry-pi) | Zentrale auf dem Raspberry Pi | drucken, stecken | TafflynOS **läuft** auf dem Pi 4, Gehäuse noch nie gedruckt |
|  | [Funkbrücke](#funkbrücke) | verbindet TafflynOS mit den Tafflyns | nur Firmware | **läuft auf echter Hardware** (D1 mini ESP32, ESP32-S3) |
| <img src="bilder/geraete/display-basis.png" width="40" alt=""> | [Display-Basis](#display-basis-35-zoll) | Basis mit Touch und Akku | drucken, stecken, klemmen | ungetestet, Gehäuse noch nie gedruckt |
| <img src="bilder/geraete/poststelle.png" width="40" alt=""> | [Poststelle (Modul)](#poststelle-heltec-e290) | Briefe über LoRa | drucken, stecken | Gehäuse noch nie gedruckt, noch kein Brief über echtes LoRa |
| <img src="bilder/geraete/postkasten.png" width="40" alt=""> | [Postkasten](#postkasten) | leuchtet bei Post | drucken, stecken | ungetestet, Gehäuse noch nie gedruckt |
| <img src="bilder/geraete/speicherbasis.png" width="40" alt=""> | [Speicherbasis (Modul)](#speicherbasis) | Lager auf microSD | drucken, stecken | ungetestet, Gehäuse noch nie gedruckt |
|  | [Kopf auf dem Haus](#kopf-auf-dem-haus) | Gehäuse für Hauptbasis und Mini-Basis | drucken, stecken, Display löten | noch nie gedruckt |
|  | [Sprach-Brücke](#sprach-brücke) | Funkbrücke mit Ohren, Stimme und Gesicht | drucken, stecken, Display löten | ungetestet, Gehäuse noch nie gedruckt |
|  | [Brücke mit rundem Auge](#brücke-mit-rundem-auge) | Funkbrücke mit rundem Display, Leuchtring, Ohren und Stimme | drucken, stecken, löten | ungetestet, Gehäuse noch nie gedruckt |
|  | [Nest-Sockel](#nest-sockel) | hält zwei runde Geräte | drucken | noch nie gedruckt |

**Ungetestet** heißt: am PC und zum Teil im Emulator geprüft, aber noch nie auf diesem Gerät gelaufen. **Noch nie gedruckt** heißt: am PC konstruiert und auf Überschneidungen geprüft. Rechne dort mit Nacharbeit, drucke zuerst das genannte Probeteil und bestelle nicht gleich mehrere Sätze.

## Bevor du anfängst

### Werkzeug

- PC (Linux, Windows oder macOS) mit der [Tafflyns-App](handbuch.md#14-tafflyns-app-ausprobieren-ohne-hardware), dazu ein USB-Kabel **mit Datenleitungen**
- für alles mit Akku oder losen Kabeln: ein Multimeter
- für die Gehäuse: ein 3D-Drucker, 0,4-mm-Düse, PETG

Alle Gehäuse sind zum Stecken und Klipsen gemacht, ohne Schrauben, ohne Kleber und ohne Löten. Wieder auf gehen sie mit **einem gedruckten Öffner, der für alle passt**.

### Zuerst das Klips-Teststück

**Noch keines dieser Gehäuse wurde gedruckt.** Alles ist nur am PC gerechnet. Drucke darum als Allererstes diese drei kleinen Teile, zusammen rund 14 g:

- [`klipstest_unten.stl`](../druck/gemeinsam/klipstest_unten.stl), [`klipstest_oben.stl`](../druck/gemeinsam/klipstest_oben.stl) und [`oeffner.stl`](../druck/gemeinsam/oeffner.stl)

| Teststück | Öffner |
|---|---|
| ![Teststück](bilder/gemeinsam/klipstest_auf.png) | ![Öffner](bilder/gemeinsam/oeffner.png) |

1. Den Rahmen an der Seite mit der festen Nase einhängen, gegenüber zudrücken. Es muss **klicken**.
2. Daran ziehen: Er darf nicht abgehen.
3. Einen breiten Zapfen des Öffners in den Schlitz drücken und den Rahmen dort anheben. Er muss aufgehen, ohne dass etwas bricht.
4. Fünfmal wiederholen und ein USB-C-Kabel durch die Öffnung stecken. Es soll ohne Kraft hindurchgehen.

| Was du siehst | Was hilft |
|---|---|
| Klickt nicht oder hält nicht | Melden, dann wird die Nase des Hakens größer |
| Geht nur mit Gewalt zu | „Elefantenfuß“ am Druckbett ausgleichen, sonst melden |
| Haken bricht | PETG nehmen, Düse 5 bis 10 Grad heißer, Lüfter schwächer |
| Kabel passt nicht | Stecker messen (Breite und Höhe des Kunststoffs) und melden, dann wird die Öffnung angepasst |

Erst wenn das Teststück gut ist, lohnen sich die großen Teile.

### Drucken

Alle Druckdateien (STL) liegen nach Gerät sortiert im Ordner [„gehaeuse“](../druck/gehaeuse) und seinen Nachbarn. Lade eine einzelne Datei dort mit **Download raw file**. Die Teile liegen schon richtig auf dem Druckbett. Wenn beim Gerät nichts anderes steht, gilt:

| Einstellung | Wert |
|---|---|
| Material | PETG. PLA bricht an den Rasthaken leichter |
| Schicht | 0,2 mm |
| Wände | 4, damit die Haken federn, ohne zu brechen |
| Füllung | 15 bis 20 % |
| Stützen | keine, außer bei der Rückschale des runden Geräts |

**Immer zuerst das Probeteil drucken** und die Platine anprobieren. Danach erst die großen Teile.

### Firmware aufspielen

Das geht bei jedem Board gleich, am besten **vor** dem Zusammenbau:

1. Board mit dem Datenkabel an den PC stecken. Bei Geräten mit LoRa vorher die Antenne anstecken, einen Akku noch nicht.
2. Im [Tafflyns Flasher](flasher.md) **Boards** öffnen und deine **Hardware** aus der Liste wählen, die Namen stehen unten bei jedem Gerät.
3. **Board erkennen** drücken. Findet der Flasher nichts, den Boot-Modus von Hand starten, siehe Tabelle.
4. Beim ersten Mal **Komplett neu** wählen und die Sicherung angeschaltet lassen. Das löscht, was vorher auf dem Board war.
5. **Flashen** drücken und warten, bis das Board von selbst neu startet.

![Der Tafflyns Flasher mit einem erkannten Board](bilder/flasher/board.png)

| Board | Boot-Modus von Hand |
|---|---|
| T-Embed | Drehrad gedrückt halten, kurz RST drücken, Drehrad loslassen |
| T-Deck | einschalten, Rollkugel gedrückt halten, kurz RST an der Seite drücken, Kugel loslassen |
| Waveshare (rund, 3,5 Zoll, ETH), ESP32-S3 | BOOT gedrückt halten, kurz RESET oder RST drücken, BOOT loslassen |
| Heltec E290, V4, T190 | USER gedrückt halten, kurz RST drücken, USER loslassen |
| Heltec V3 | PRG gedrückt halten, kurz RST drücken, PRG loslassen |
| AtomS3 Lite | Reset an der Seite etwa zwei Sekunden halten, bis es grün leuchtet |
| ESP32-Entwicklerboard mit WROOM-32 | BOOT gedrückt halten, kurz EN drücken, BOOT loslassen |
| MINI D1 ESP32 | Pin 0 mit GND verbinden, kurz RST drücken, Verbindung lösen |

Mehr zur App und zu Fehlern unter Linux: [Handbuch, Kapitel 17](handbuch.md#firmware-aufspielen).

### Reihenfolge und Koppeln

1. **Zuerst die Basis** aufspielen und [mit dem Handy ins WLAN bringen](handbuch.md#einrichten-mit-dem-handy).
   Nimmst du einen Raspberry Pi, geht es [mit TafflynOS](handbuch.md#22-tafflynos-die-basis-auf-dem-raspberry-pi) los, danach folgt die Funkbrücke.
2. **Tafflyns** aufspielen, ein Ei aussuchen und sie am Gerät unter **Menü, Basis** [bekannt machen](handbuch.md#11-die-basis-und-updates-am-tafflyn).
3. **Module** (Poststelle, Postkasten, Speicherbasis) einschalten und im Webinterface der Basis unter **Module** auf [**Module suchen**](handbuch.md#module-suchen) drücken. Sie bekommen das WLAN von der Basis, du tippst nichts ein.

Danach kommen neue Versionen von selbst, siehe [Updates](handbuch.md#firmware-für-die-tafflyns).

### Sicherheit beim Akku

Gilt für jedes Gerät mit LiPo-Akku. Falsch behandelt kann er brennen.

- Nur Akkus **mit Schutzschaltung** nehmen. Einen verbeulten, aufgeblähten oder riechenden Akku nicht einbauen, sondern zur Sammelstelle bringen.
- **Polarität messen**, bevor du ihn zum ersten Mal einsteckst: Plus muss auf der Seite „+“ der Buchse liegen. Die Kabelfarbe allein sagt es nicht. Wie das geht, steht in der [Bestellliste](bestellliste.md#akku-polarität-prüfen-wichtig).
- Nicht knicken, nicht bohren, nichts Spitzes in seine Nähe. Er muss **ohne Druck** ins Fach passen.
- Rot und Schwarz dürfen sich nie berühren.
- Das erste Laden beaufsichtigen, auf fester, nicht brennbarer Unterlage. Wird er mehr als handwarm: Netzteil ziehen, Akku abstecken, nach draußen bringen.
- Alle paar Monate nachsehen. Steht das Gehäuse ab, bläht sich der Akku auf: nicht weiter benutzen.
- Bist du dir unsicher, lass den Aufbau vor dem Dauerbetrieb von jemandem prüfen, der sich mit LiPo-Akkus auskennt.

---

# Tafflyns

## T-Embed CC1101

<img src="bilder/geraete/t-embed.png" width="88" align="right" alt="">

Fertiges Gerät im Gehäuse mit Drehrad. **Läuft auf echter Hardware.**

1. [Firmware aufspielen](#firmware-aufspielen): Modul **Mainmodul**, Board **LilyGO T-Embed CC1101**. War vorher eine andere Firmware darauf, lass die Sicherung an, sonst bekommst du sie nicht zurück.
2. Mit dem Drehrad ein Ei aussuchen, mit OK bestätigen.
3. Die Uhrzeit unter **Einstellungen** stellen, oder das Tafflyn mit einer Basis [bekannt machen](handbuch.md#11-die-basis-und-updates-am-tafflyn), dann stellt sie die Uhr.

**Es läuft, wenn** das Ei auf dem Bildschirm steht und der Ring auf Drehen reagiert. [Bedienung am T-Embed](handbuch.md#bedienung-am-t-embed)

## T-Deck und T-Deck Plus

<img src="bilder/geraete/t-deck.png" width="88" align="right" alt="">

Fertiges Gerät mit Tastatur, eine Firmware für beide. Auf dem T-Deck Plus läuft sie auf echter Hardware mit 51 bis 62 Bildern je Sekunde.

1. T-Deck am Schalter einschalten, dann ans USB-Kabel.
2. [Firmware aufspielen](#firmware-aufspielen): Modul **Mainmodul**, Board **LilyGO T-Deck und T-Deck Plus**. Eine andere Firmware darauf, zum Beispiel Meshtastic, wird ersetzt.
3. Mit der Rollkugel ein Ei aussuchen, mit der Eingabetaste bestätigen.

LoRa, GPS und Speicherkarte nutzt dein Tafflyn noch nicht. [Bedienung am T-Deck](handbuch.md#bedienung-am-t-deck)

## Tafflyn ohne Display

<img src="bilder/geraete/ohne-display.png" width="88" align="right" alt="">

Ein nacktes Entwicklerboard als vollwertiges Tafflyn, bedient über eine Basis. **Ungetestet.**

1. [Firmware aufspielen](#firmware-aufspielen): Modul **Mainmodul**, Board **ESP32-S3-Entwicklerboard ohne Display** (N16R8 oder N8R8).
2. In der Nähe der Basis an ein USB-Netzteil stecken und dort lassen, es funkt dauernd.
3. Im Webinterface der Basis unter **Zuhause** die Anfrage von „Ohne Display“ annehmen und ein Ei aussuchen.

**Es läuft, wenn** die LED blau an- und abschwillt. Bleibt sie dunkel, sitzt sie an einem anderen Pin als GPIO 48, alles andere geht trotzdem. [Mehr dazu](handbuch.md#tafflyn-ohne-display)

## Sprachstation

Ein [Tafflyn ohne Display](#tafflyn-ohne-display), das hört und spricht. **Ungetestet**, ein Versuchsaufbau auf dem Steckbrett.

**Du brauchst** ein ESP32-S3-Entwicklerboard N16R8 oder N8R8, das Mikrofon INMP441, den Verstärker MAX98357A und einen Lautsprecher mit 4 oder 8 Ohm. [Teile und Preise](bestellliste.md#sprachstation)

1. Das Board vom Strom trennen und das Mikrofon anschließen:

   | INMP441 | VDD | GND | L/R | SCK | WS | SD |
   |---|---|---|---|---|---|---|
   | **ESP32-S3** | 3V3 | GND | GND | 4 | 5 | 6 |

2. Den Verstärker anschließen, **GAIN** und **SD** bleiben frei:

   | MAX98357A | VIN | GND | LRC | BCLK | DIN |
   |---|---|---|---|---|---|
   | **ESP32-S3** | 5V | GND | 12 | 13 | 14 |

3. Den Lautsprecher an **+** und **−** des Verstärkers, nie an GND.
4. Noch einmal prüfen: Das Mikrofon verträgt nur 3,3 Volt.
5. [Firmware aufspielen](#firmware-aufspielen): Modul **Mainmodul**, Board **Sprachstation**. Danach weiter wie beim Tafflyn ohne Display.

**Es läuft, wenn** dein Tafflyn nach dem Schlüpfen Laute von sich gibt und auf seinen Namen reagiert. Bleibt es stumm, miss nach, ob am Anschluss 5V wirklich 5 Volt ankommen. Auf manchen Boards fehlt dafür eine Lötbrücke, dann nimm 3V3 für VIN.

## Rundes Gerät mit Gehäuse

<img src="bilder/geraete/rundes-geraet.png" width="88" align="right" alt="">

Das Tafflyn für die Hand: Waveshare ESP32-S3-Touch-AMOLED-1.75 im gedruckten Gehäuse „Kiesel“, rund 74 × 70 × 40 mm. Stecken und klipsen, geöffnet wird nur mit dem gedruckten Werkzeug.

> **Ungetestet.** Das Gehäuse wurde noch nie gedruckt, die Firmware lief noch auf keinem runden Board. Drucke zuerst den **Testring** (Schritt 2).

![Die runde Kapsel von vorne, von der Seite und von hinten](bilder/gehaeuse/kapsel.jpg)

*Gezeichnet aus den Druckdateien. Die Farben sind ein Vorschlag, passend zu den neuen Basen: Front lila, Rückschale creme, Aufsätze und Taste gold.*

![Die Teile der Kapsel hintereinander: Rückschale, Lautsprecher, Akku, Board mit Display, Frontschale](bilder/gehaeuse/innenleben.jpg)

### Teile und Druck

- Elektronik: siehe [Bestellliste](bestellliste.md) (Board, Lautsprecher 2030 Type B, Akku 103450 mit 1,25-mm-Stecker, microSD)
- Druckteile: Ordner [„gehaeuse“](../druck/gehaeuse)

| Datei | Material | Ausrichtung | Stützen | Zeit (ca.) |
|---|---|---|---|---|
| `testring.stl` | PETG | wie exportiert | nein | 25 min |
| `front.stl` | PETG, Farbe 1 (im Bild lila) | Display-Seite aufs Bett (so exportiert) | nein | 1,5 h |
| `rueck.stl` | PETG, Farbe 2 (im Bild creme) | Öffnung nach oben (so exportiert) | **ja: Baumstützen nur vom Bett**, Brim | 3 h |
| `taster.stl` | PETG | stehend, Bund unten | nein | 5 min |
| `oeffner.stl` aus dem Ordner „gemeinsam“ | PETG | flach | nein | 20 min |
| `aufsatz_*.stl` | PLA, Akzentfarbe | Zapfen nach unten | Horn: evtl. | je 5 min |
| `aufsaetze/aufsatz_CODE.stl` | PLA/PETG, Akzentfarbe, 0,12–0,16 mm Schicht | Zapfen nach unten (so exportiert) | nein (Spirale: evtl. Stütze in der Schnecke) | 10–20 min |

Beispiel-Aufsätze für alle 12 Grundformen liegen im Unterordner `aufsaetze`.

Einstellungen: 0,2 mm Schicht, **4 Wände** (Rastnasen!), 20 % Füllung, Düse 0,4 mm.

### 1. Board testen und Firmware aufspielen

1. Board per USB-C an den PC stecken: Die Werks-Demo muss laufen.
2. [Firmware aufspielen](#firmware-aufspielen): Modul **Mainmodul**, Board **Waveshare ESP32-S3-Touch-AMOLED-1.75**. Danach muss die Ei-Auswahl erscheinen und auf Wischen reagieren.
3. microSD-Karte einstecken. Der Steckplatz ist am Rand des Boards und nach dem Einbau nicht mehr erreichbar.

### 2. Passungstest mit dem Testring

Der Testring ist der vordere Teil der Frontschale mit Board-Halter, Rastnasen, USB-C- und PWR-Öffnung.

1. Board von hinten (Display voran) in den Ring drücken → die 3 Rastnasen müssen hörbar hinter das Glas schnappen.
2. Prüfen: Sitzt das Board ohne Wackeln? Ist die **USB-C-Buchse mittig** in der Öffnung? Liegt die **PWR-Taste** hinter dem Loch oben rechts?
3. Board mit dem Spatel des Öffners wieder lösen (Rastnasen nach außen drücken).

### 3. Zusammenbau

1. **Taster-Stößel** von innen in das Loch oben rechts der Frontschale stecken (Bund innen).
2. **Board** von hinten in die Frontschale drücken, bis die 3 Rastnasen klicken. USB-C zeigt nach links (Blick auf das Display).
3. **Lautsprecher** in den Rahmen in der Rückschale drücken (Klemmnasen halten ihn), Schallöffnung zur Rückwand.
4. **Akku** in das Akkufach legen.
5. **Polarität prüfen** (Abschnitt „Akku-Polarität prüfen“ in der [Bestellliste](bestellliste.md)), dann **Akku an BAT** und **Lautsprecher an SPK** stecken (oben auf der Board-Rückseite).
6. Kabel ordentlich in die Zwischenräume legen.
7. **Rückschale oben einhängen:** die Zunge oben schräg in die Tasche der Frontschale schieben.
8. **Unten zuklappen**, bis die 2 Rasthaken in der Standfläche einrasten (klick).
9. Aufsätze oben einstecken, passend zur Entwicklungsstufe.

**Es läuft, wenn** das Tafflyn nach langem Druck auf PWR angeht und am Netzteil das Ladezeichen erscheint. Prüfe Ton und Mikrofon mit dem [Mikrofontest](handbuch.md#helligkeit-lautstärke-und-mikrofontest).

### 4. Öffnen

1. Kreatur auf den Rücken legen, Standfläche zeigt zu dir.
2. Die **zwei schmalen Zapfen** am Griff des Öffners in die 2 Schlitze der Standfläche drücken.
3. Gedrückt halten und die Rückschale **unten** vorsichtig abziehen.
4. Rückschale nach unten wegschwenken, oben aushängen.
5. Board lösen: mit dem **Spatel** nacheinander die 3 Rastnasen im Ring nach außen drücken.

![Öffnen](bilder/gehaeuse/oeffnen.png)

### Bekannte offene Punkte

- USB-C-Tiefe und PWR-Tasten-Lage stammen aus der Waveshare-Zeichnung, die Tiefe ist geschätzt → **Testring zuerst**.
- Mikrofone sitzen auf der Board-Rückseite; die 2 × 3 kleinen Löcher links sind ihre Schallöffnungen.
- Die Rastnasen sind für PETG ausgelegt (Dehnung ~1 %). Bei PLA vorsichtig öffnen.

---

# Basen

## Einfache Basis

<img src="bilder/geraete/basis.png" width="88" align="right" alt="">

Ein ESP32-S3-Entwicklerboard N16R8 mit zwei USB-C-Buchsen und einer LED. **Läuft auf echter Hardware.** Mehr als Board, Kabel und Netzteil brauchst du nicht.

1. [Firmware aufspielen](#firmware-aufspielen): Modul **Basis**, Board **ESP32-S3-Entwicklerboard N16R8**. Klappt es an einer USB-Buchse nicht, nimm die andere.
2. Basis an ein USB-Netzteil stecken, nicht an einen schwachen USB-Hub.
3. Mit dem Handy das WLAN **Tafflyns-Basis** wählen und die Basis [einrichten](handbuch.md#einrichten-mit-dem-handy).

**Auch mit 4 MB:** Mit einem ESP32-Entwicklerboard (WROOM-32) oder MINI D1 ESP32 (D1 mini32) geht es genauso, Board **ESP32-Entwicklerboard oder D1 mini32 (WROOM-32)**. Der D1 mini32 hat keine BOOT-Taste, dort verbindest du IO0 mit GND. Als Basis ist er noch ungetestet. Smartwatch, Radio, Display und Ton gibt es auf diesen Boards nicht, und die Adresse ist <http://tafflyns-buero.local>.

**Es läuft, wenn** <http://tafflyns.local> im Browser das Webinterface zeigt. Was die LED bedeutet, steht im [Handbuch](handbuch.md#die-led-der-basis).

## Mini-Basis mit Display und Sprache

Die [einfache Basis](#einfache-basis) auf dem ESP32-S3 N16R8, dazu Display, Lautsprecher, LED-Streifen und Mikrofon. Jedes Teil darf fehlen, die Firmware bleibt dieselbe. **Ungetestet.** [Teile](bestellliste.md#mini-basis-mit-display-und-sprache)

![Verdrahtung der Mini-Basis mit Mikrofon, Display, LED-Streifen und Lautsprecher](bilder/verdrahtung/mini-basis.png)

1. [Firmware aufspielen](#firmware-aufspielen): Modul **Basis**, Board **ESP32-S3-Entwicklerboard N16R8**. Läuft die Basis schon, genügt das Update. Dann das Board vom Strom trennen.
2. Das **Mikrofon** anschließen. Es verträgt nur 3,3 Volt:

   | INMP441 | VDD | GND | L/R | SCK | WS | SD |
   |---|---|---|---|---|---|---|
   | **ESP32-S3** | 3V3 | GND | GND | 4 | 5 | 6 |

3. Den **Verstärker** anschließen, **GAIN** und **SD** bleiben frei. Den Lautsprecher an **+** und **−**, nie an GND:

   | MAX98357A | VIN | GND | LRC | BCLK | DIN |
   |---|---|---|---|---|---|
   | **ESP32-S3** | 5V | GND | 12 | 13 | 14 |

4. Das **Display** quer anschließen, ebenfalls an 3,3 Volt:

   | Display | GND | VCC | SCL | SDA | RES | DC | CS | BLK |
   |---|---|---|---|---|---|---|---|---|
   | **ESP32-S3** | GND | 3V3 | 7 | 15 | 16 | 17 | 18 | 8 |

5. Den **LED-Streifen** anschließen, höchstens acht LEDs. Der Pfeil auf dem Streifen zeigt vom Eingang DIN weg:

   | WS2812 | DIN | 5V | GND |
   |---|---|---|---|
   | **wohin** | GPIO 11 über 330 Ohm | eigenes 5-V-Netzteil | GND des Netzteils **und** GND des Boards |

6. Alles noch einmal mit dem Bild vergleichen, dann einstecken.
7. Weiter geht es im Handbuch: [Display, Ton und Sprache an der Basis](handbuch.md#display-ton-und-sprache-an-der-basis).

Ein passendes Gehäuse, mit Display oder mit Leuchtaugen: [Kopf auf dem Haus](#kopf-auf-dem-haus).

**Es läuft, wenn** das Display Himmel und Uhrzeit zeigt und **Ton testen** in den Einstellungen zu hören ist. Bleibt es stumm, miss nach, ob am Anschluss 5V wirklich 5 Volt ankommen. Auf manchen Boards fehlt dafür eine Lötbrücke, dann nimm 3V3 für VIN. Steht das Bild auf dem Kopf, stell **Lage des Displays** um.

## Display-Basis (3,5 Zoll)

<img src="bilder/geraete/display-basis.png" width="88" align="right" alt="">

Teile: [Bestellliste](bestellliste.md#display-basis-35-zoll). Werkzeug: Schere, Abisolierzange, Multimeter.

> **Noch nicht nachgebaut.** Das Gehäuse ist am PC konstruiert und auf Überschneidungen geprüft, aber noch nicht gedruckt. Die Firmware ist gebaut, lief aber noch auf keiner echten Platine. Wer jetzt schon baut, druckt zuerst den Testrahmen.

![Alle Teile](bilder/displaybasis/explosion.png)

### Akku in diesem Gerät

Es gelten die [Hinweise oben](#sicherheit-beim-akku). Hier ist der Akku besonders groß, er speichert 37 Wh. Darum zusätzlich:

- **Den Akku erst anschließen, wenn die passende Firmware auf der Platine ist.** Sie stellt Ladestrom und Ladeschluss am Laderegler ein und meldet das über USB. Fehlt die Meldung, bleibt der Akku ab. Bis dahin nur mit Netzteil betreiben.
- Nicht in die Sonne, nicht auf die Heizung, nicht ans Bett stellen.
- Lass den Aufbau vor dem Dauerbetrieb von jemandem prüfen, der sich mit LiPo-Akkus auskennt.

### 1. Drucken

1. **Testrahmen** drucken. Platine von hinten einlegen: Das Glas muss ohne Kraft hineinpassen, der USB-C-Stecker durch die Öffnung rechts ganz einrasten, und die Tasten PWR und BOOT müssen unter den Löchern liegen.
2. Passt etwas nicht, drucke die großen Teile noch nicht.
3. Die übrigen Teile drucken, PETG, 0,2 mm, ohne Stützen. `taste.stl` zweimal. Lichtscheibe und Lichtträger weiß oder transparent.

### 2. Platine testen und Firmware aufspielen

Platine allein per USB-C anschließen, noch **ohne Akku**. Das Display muss angehen. Dann die [Firmware aufspielen](#firmware-aufspielen): Modul **Basis**, Board **Waveshare ESP32-S3-Touch-LCD-3.5 (Display-Basis)**. Den Lautsprecher in die Buchse **SPK** stecken und mit etwas Klebeband hinten auf der Platine befestigen.

### 3. Lichtleiste

1. Vom Anfang des Streifens (dort, wo das Kabel sitzt und die Pfeile wegzeigen) **15 LEDs** an der Schnittmarke abschneiden.
2. In den Lichtträger kleben. Das Kabel kommt durch das Loch am Ende nach hinten. Von vorn gesehen sitzt es **links**.
3. Bei drei Dupont-Kabeln die Buchse abschneiden, den Stecker behalten. Das offene Ende 11 mm abisolieren. Dünne Kabel (AWG 28) doppelt falten, damit die Klemme greift.
4. Je eine WAGO-Klemme verbindet Streifen und Dupont-Kabel. An jedem Kabel ziehen, es muss halten.
5. Die drei Klemmen in die Wanne auf der Zwischenwand legen, Kabel nach unten.

| Streifen | Klemme | Stiftleiste (gezählt ab der Buchse BAT) |
|---|---|---|
| 5V (meist rot) | 1 | **1. Paar, innen** (5V) |
| GND (meist weiß oder schwarz) | 2 | **2. Paar, innen** (GND) |
| DIN (meist grün) | 3 | **3. Paar, außen** (GPIO 21) |

Es gilt der Aufdruck auf dem Streifen, nicht die Kabelfarbe. Außen ist die Reihe am Platinenrand, innen die zur Platinenmitte, wie im [Bild des Herstellers](https://docs.waveshare.com/ESP32-S3-Touch-LCD-3.5). **1. Paar, außen ist der Akku-Pluspol und bleibt frei.**

**Vorher messen,** weil Waveshare die Reihen je nach Platinenstand verschieden nummeriert: Netzteil an USB-C, kein Akku. Schwarze Messspitze an das 2. Paar (beide GND), rote an das 1. Paar, innen. Dort müssen rund **5 V** stehen. Sind es höchstens 4,2 V, sind die Reihen vertauscht: dann nichts anschließen und erst nachfragen. Beim Messen keine zwei Stifte überbrücken.

### 4. Front bestücken

![Front von innen](bilder/displaybasis/front_innen.png)

1. Front mit dem Gesicht nach unten auf ein weiches Tuch legen.
2. Beide Tasten von innen in die Löcher oben stecken.
3. Lichtscheibe einlegen, darauf den Lichtträger mit den LEDs nach unten.
4. Platine einlegen, Tasten der Platine zu den gedruckten Tasten, USB-C zur länglichen Öffnung.
5. Die drei Dupont-Stecker nach der Tabelle einstecken.

### 5. Akku prüfen und einlegen

1. Mit dem Multimeter am Akkustecker messen: 3,0 bis 4,2 V. Notieren, welcher Kontakt Plus ist.
2. Adapter anstecken, am 1,25-mm-Ende noch einmal messen. **Plus muss auf der Seite „+“ der Buchse BAT liegen.** Liegt es falsch, nicht einstecken: anderen Adapter nehmen. Platinen mit Aufdruck „Rev2.0“ haben zwar einen Verpolschutz mit Warn-LED, darauf aber nicht verlassen.
3. Akku in die Rückschale zwischen die Rippen legen, Kabel zur Seite mit der Lücke. Er darf nicht klemmen.

![Zwischenwand auf der Rückschale](bilder/displaybasis/zwischenwand.png)

### 6. Schließen

1. Zwischenwand mit den Säulen nach unten in die Front legen. Vier Säulen stehen auf den Messinghülsen der Platine, zwei auf dem Lichtträger. Das Akkukabel geht durch die Aussparung an der Seite.
2. Akku in **BAT** einstecken. Kein Kabel darf auf einer Säule oder am Rand liegen.
3. Rückschale oben mit den zwei Zungen schräg einhängen, dann unten zudrücken, bis es zweimal klickt. Geht es schwer, wieder öffnen und nach einem eingeklemmten Kabel suchen, nicht pressen.
4. Vier Steckfüße (`fuss.stl` aus dem Ordner „gemeinsam“) unten in den Fuß drücken, Gehäuse in den Fuß stellen.
5. Netzteil rechts einstecken. Ohne Netzteil schaltet die Taste **PWR** (die rechte) ein.
6. Mit dem Handy [einrichten](handbuch.md#einrichten-mit-dem-handy).

**Es läuft, wenn** die Übersicht mit Uhr und Tafflyns erscheint und die Leiste unter dem Display leuchtet, sobald du **Licht** antippst.

### 7. Öffnen

Netzteil abziehen, Gehäuse aus dem Fuß heben. Die zwei breiten Zapfen des Öffners in die Fenster an der Unterseite drücken und dabei die Rückschale unten abziehen. Dann **zuerst den Akku ausstecken**.

![Öffnen](bilder/displaybasis/oeffnen.png)

### microSD-Karte (freiwillig)

Die Firmware nutzt den Kartenleser **noch nicht**. Heute bewahrt die [Speicherbasis](#speicherbasis) das Archiv auf. Willst du die Karte für später gleich mit einbauen:

1. Karte **vor** dem Schließen einstecken: Der Kartenleser ist das Metallkästchen in der Ecke gegenüber von USB-C, auf der Seite der Tasten. Kontakte zur Platine, Einschub vom Rand her.
2. Beim Anprobieren mit `testrahmen.stl` die Karte schon einstecken. Zwischen Platinenrand und Glaskante sind rechnerisch rund 4 mm Platz.
3. Neue Karten bis 32 GB sind fertig eingerichtet. Größere vorher am PC mit FAT32 formatieren.
4. Karte nie im Betrieb herausziehen. Nach dem Einbau kommst du nur über das geöffnete Gehäuse heran.

## TafflynOS-Haus (Raspberry Pi)

Das Haus für die Zentrale. Es passt für Zero W, Zero 2 W, 3A+, 3B, 3B+, 4B und 5.

> **Gehäuse noch nie gedruckt.** TafflynOS selbst läuft auf einem Raspberry Pi 4, auf den anderen Modellen ist es nur im Emulator geprüft.

![Alle Teile](bilder/tafflynos-haus/4b_explosion.png)

### 1. Drucken

Die Dateien liegen im Ordner [„tafflynos-haus“](../druck/tafflynos-haus). PETG, 0,2 mm, 4 Wände, 15 % Füllung, ohne Stützen, so wie die Dateien liegen. Bei den Hörnern einen Rand (Brim) einschalten.

1. **Zuerst das [Klips-Teststück](#zuerst-das-klips-teststück)**, falls noch nicht geschehen.
2. **Dann die Blenden** deines Pi, zum Beispiel `blende_hinten_4b.stl` und `blende_links_4b.stl`. Sie sind in wenigen Minuten fertig. Steck sie von außen auf die Buchsen: Jede Buchse muss durch ihre Öffnung passen.
3. **Dann das Probeteil**, zum Beispiel `probe_4b.stl`, und eine `klemmhuelse.stl`. Die Platine muss ohne Druck auf die vier Zapfen gleiten, die Hülse muss auf dem Zapfen klemmen.
4. Passt alles: `unterteil_….stl` in Creme, `dach_….stl` in Lila, beide Hörner und die Tür in Gold. Das sind die Farben aus dem Logo, jede andere geht auch.
5. 4 × `klemmhuelse.stl`, 2 × `hornstift.stl` und aus dem Ordner „gemeinsam“ 4 × `fuss.stl` und den Öffner.

Zapfen zu dick: leicht abschleifen. Hülse sitzt locker: im Druckprogramm auf 98 % verkleinern.

### 2. Zusammenstecken

![Offen](bilder/tafflynos-haus/4b_offen.png)

1. Netzteil abziehen. Die SD-Karte bleibt noch draußen.
2. Die vier Füße von unten in die Löcher am Boden drücken. Ohne Füße bekommt der Pi keine Luft von unten.
3. Die Tür in die Vertiefung vorn drücken, bis sie anliegt.
4. Die Blenden auf die Buchsen des Pi stecken, die angeschrägten Kanten zeigen nach außen.
5. Den Pi **mit den Blenden** gerade von oben einsetzen. Strom und Bild zeigen nach hinten, USB und Netzwerk nach links, von vorn gesehen. Beim Zero liegen alle Buchsen hinten.
6. Auf jeden Zapfen eine Klemmhülse drücken, bis sie auf der Platine aufliegt. Nur auf die Hülse drücken, nie auf Bauteile.
7. Je einen Stift ins Dach drücken und das Horn darauf. Die Spitzen zeigen nach außen und oben.
8. Dach **hinten einhängen**, dort sind die Lüftungsschlitze. Dann **vorn zudrücken**, bis es zweimal klickt.
9. SD-Karte rechts einschieben, die Kontakte zeigen zur Platine. In der runden Mulde lässt sie sich mit den Fingernägeln wieder greifen.

Am Pi 5 ist rechts neben der Karte eine federnde Taste zum Ein- und Ausschalten. Drücke oben auf den kleinen Punkt.

### Öffnen

![Öffnen](bilder/tafflynos-haus/4b_oeffnen.png)

1. Alle Kabel und die SD-Karte abziehen.
2. Die zwei breiten Zapfen des Öffners vorn unter dem Dach in die zwei Schlitze drücken.
3. Gedrückt halten und das Dach vorn anheben, dann hinten aushängen.

### 3. Wärme

Luft kommt unten hinein und hinten unter dem First heraus. Stell das Haus nicht in ein geschlossenes Fach. **Der Pi 5 braucht einen Kühlkörper.** Ein aufgesetzter Lüfter bis 12 mm über der Platine ist eingeplant, wie warm es wird, ist noch nicht gemessen.

### 4. Hörner fürs TafflynModem

Das Modem steckt im [Gehäuse der Poststelle](#poststelle-heltec-e290). Dazu `modemhorn_links.stl`, `modemhorn_rechts.stl`, 2 × `hornklammer.stl` und 2 × `hornstift.stl` drucken. Horn mit dem Stift auf die Klammer stecken und die Klammer oben über die Kante des Gehäuses schieben. Halte Abstand zur Antenne und schiebe die Klammer nicht über die Tasten.

---

## Funkbrücke

Der Raspberry Pi versteht den Funk der Tafflyns nicht. Ein kleines ESP32-Board übersetzt. Kabel und Lötkolben brauchst du nicht.

1. Board aussuchen: ESP32-S3 N16R8 oder das runde Display ESP32-C6-LCD-1.28. Das ESP32-S3 läuft auf echter Hardware, das runde Display ist noch ungetestet. Ein MINI D1 ESP32, der schon läuft, läuft weiter, bekommt aber keine neue Firmware mehr.
2. Firmware aufspielen, ins WLAN bringen und koppeln: [Handbuch, Funkbrücke aufspielen und koppeln](handbuch.md#funkbrücke-aufspielen-und-koppeln).
3. An ein USB-Netzteil stecken, nicht an einen schwachen USB-Hub. Beim Einschalten braucht der Funk kurz viel Strom. Stell sie nicht hinter Metall.

**Es läuft, wenn** auf der Startseite von TafflynOS oben in der Leiste bei der Funkbrücke eine Zahl statt **fehlt** steht. Am ESP32-S3 leuchtet die LED dann grün.

### Gehäuse für den ESP32-S3

![Gehäuse der Funkbrücke](bilder/bruecke-s3/oben.png)

> **Noch nie gedruckt.** Darum zuerst die Passprobe.

Für das Board N16R8 mit zwei USB-C-Buchsen und angelöteten Stiftleisten, 72 × 44 × 26 mm, nur geklipst. Im Deckel sitzt ein Tafflyn, dahinter leuchtet die LED des Boards.

1. Aus dem Ordner [„bruecke-s3“](../druck/bruecke-s3) `passprobe.stl` drucken und das Board mit den Stiften nach unten einlegen. Beide Buchsen müssen in ihren Mulden liegen.
2. `unterteil.stl` und `deckel.stl` drucken, den Deckel dunkel, dann leuchtet nur das Gesicht. `gesicht.stl` und `blende.stl` in Weiß. Alles ohne Stützen.
3. Gesicht von innen in den Deckel legen, die Hörner zeigen zur USB-Seite. Blende mit den vier Stiften voran darauf drücken, bis sie einrastet. Das viereckige Loch liegt bei der USB-Seite.
4. Board ins Unterteil legen, Stifte nach unten, USB in die Mulden.
5. Deckel auf der Seite ohne Schlitze einhängen und gegenüber herunterdrücken, bis es zweimal klickt.

BOOT und RST erreichst du mit einer Büroklammer durch die zwei Glanzpunkte im linken Auge, oben BOOT. Öffnen: beide breiten Zapfen des Öffners in die Schlitze an der langen Seite drücken und den Deckel anheben. Bleibt das Gesicht dunkel, ist auf manchen Boards die Lötbrücke „RGB“ noch offen.

### Kleine Basis: Pi Zero und Funkbrücke in einem Gehäuse

![Kleine Basis](bilder/pi-zero-basis/vorne.png)

> **Noch nie gedruckt.** Vorher das [Klips-Teststück](#zuerst-das-klips-teststück) drucken.

Für Raspberry Pi Zero W oder Zero 2 W und einen D1 mini ESP32 ohne Stiftleisten, 107 × 51 × 24 mm. Der Kühlkörper des Pi darf bis 7 mm hoch sein.

1. Aus dem Ordner [„pi-zero-basis“](../druck/pi-zero-basis) `unterteil.stl` drucken, dazu `deckel_offen.stl` (die 40 Stifte bleiben erreichbar) oder `deckel_zu.stl`. Ohne Stützen.
2. microSD-Karte aus dem Pi nehmen. Pi mit den Buchsen nach vorn auf die vier Zapfen setzen.
3. D1 mini **umdrehen**, Bauteile nach unten, USB nach vorn. Der Eckausschnitt mit dem Reset-Taster liegt dann rechts vorn. Zwischen die Leisten legen.
4. Deckel vorn einhängen, hinten herunterdrücken, bis es zweimal klickt. microSD-Karte links einstecken.

**Ein Netzteil für beide:** Der D1 mini bekommt seinen Strom auf Wunsch vom Pi, über zwei Kabel von Stift 2 (5 V) an `VCC` und von Stift 6 (GND) an `GND`. Das Netzteil sollte 5 V und 2,5 A liefern. **Dann nie zugleich ein USB-Kabel am D1 mini anschließen.**

Öffnen: beide breiten Zapfen des Öffners hinten in die Schlitze drücken und den Deckel anheben.

# Module

## Poststelle (Heltec E290)

<img src="bilder/geraete/poststelle.png" width="88" align="right" alt="">

Ein **Modul** für die Basis, das Briefe der Tafflyns über LoRa zu Freunden bringt. Eine Basis brauchst du zusätzlich.

![Ansicht](bilder/poststelle/ansicht.png)

> **Nur noch für vorhandene Geräte:** Die Mini-Basis nimmt seit Tafflyns 1.24.0 keine Poststelle mehr an. Für Briefe trägst du dort einen [MQTT-Server](handbuch.md#tafflynmesh-über-mqtt) ein. Das Heltec läuft im selben Gehäuse als [TafflynMesh-Modem](handbuch.md#funkland-auf-dem-raspberry-pi) an TafflynOS.

> **Das Gehäuse wurde noch nie gedruckt.** Ein E290 lief schon mit einer früheren Firmware, die Fassung als Modul noch nicht. Über echtes LoRa ging noch kein Brief. Teile: [Bestellliste](bestellliste.md#poststelle-heltec-e290).

**Für den Akku gelten die [Hinweise oben](#sicherheit-beim-akku)**, mit einer Besonderheit: Diese Platine lädt den Akku auch ohne unsere Firmware, sobald USB-C steckt. Sie misst seine Temperatur nicht. Das erste Laden deshalb beaufsichtigen. Lass den Aufbau vor dem Dauerbetrieb von jemandem prüfen, der sich mit LiPo-Akkus auskennt.

### 1. Drucken und anprobieren

1. Zuerst nur `front.stl` drucken. Platine mit dem Display nach unten einlegen, **ohne auf das Glas zu drücken**. Sie muss leicht hineingleiten, der USB-Stecker ganz einrasten, und die Tasten BOOT und USER (Aufdruck „21“) müssen unter den zwei großen Löchern liegen.
2. Passt es, die übrigen Teile drucken: PETG, 0,2 mm, ohne Stützen.

### 2. Antenne

1. **Vor dem ersten Einschalten** die LoRa-Antenne auf die kleine runde Buchse am **Metallkästchen** der Platine drücken, gerade von oben. Die zweite, gleiche Buchse neben USB-C ist für WLAN und bleibt frei.
2. Mit großer Antenne: Einbaubuchse von innen durch das Loch der Rückschale stecken, Zahnscheibe und Mutter außen mit den Fingern festziehen, Antenne aufschrauben und hochklappen.
3. Mit der beiliegenden Antenne: Sie bleibt im Fach links neben dem Akku. Sie darf den Akku nicht berühren oder drücken.

### 3. Firmware aufspielen

Mit angesteckter Antenne, noch ohne Akku: [Firmware aufspielen](#firmware-aufspielen), Modul **Poststelle (Modul)**, dann dein Board: **Heltec Vision Master E290**, **WiFi LoRa 32 V3**, **V4** oder **Vision Master T190**.

### 4. Akku

1. Mit dem Multimeter am Stecker messen: 3,0 bis 4,2 V. **Plus muss auf der Seite „+“ der Buchse liegen.** Sonst nicht einstecken.
2. Akku rechts in die Rückschale legen, Kabel nach links zum Antennenloch. Er darf nicht klemmen. Einen kleineren Akku mit etwas Schaumstoff gegen Verrutschen sichern.

![Akkufach](bilder/poststelle/akkufach.png)

### 5. Schließen

1. Beide Tasten von innen in die großen Löcher stecken, Platine einlegen.
2. Akku- und Antennenkabel durch die Öffnung der Zwischenwand führen. Zwischenwand mit den vier Säulen auf die Ecken der Platine setzen.
3. Antenne und Akku einstecken. Kein Kabel darf unter einer Säule oder am Rand liegen.
4. Rückschale an der Seite mit den Tasten schräg einhängen, gegenüber zudrücken, bis es zweimal klickt. Nicht pressen.
5. Vier Steckfüße (`fuss.stl` aus dem Ordner „gemeinsam“) unten in `fuss_hochkant` drücken. Gehäuse **hochkant** hineinstellen: USB-C nach oben, Tasten rechts.
6. USB-C von oben einstecken, das Kabel locker nach hinten führen. Antenne nach oben klappen.

Rechts liegt oben BOOT, darunter USER, darunter RST hinter dem Nadelloch (Büroklammer). **Nichts darüber abstellen, was tropfen kann:** USB-Buchse und Lüftung zeigen nach oben.

### 6. Koppeln und prüfen

1. Im Webinterface der Basis unter **Module** auf **Module suchen** drücken. Dauert es länger als eine Minute, an der Poststelle **USER** 1 bis 10 Sekunden halten.
2. **Es läuft, wenn** die Poststelle unter **Module** steht und ihr Bildschirm „Post-Modul“ zeigt.
3. Danach [Freunde eintragen](handbuch.md#briefe-in-die-ferne).

### 7. Öffnen

USB-C abziehen, Gehäuse aus dem Fuß heben. Die zwei breiten Zapfen des Öffners in die zwei Fenster gegenüber den Tasten drücken und dabei die Rückschale dort abziehen. **Zuerst den Akku ausstecken**, dann erst die Antenne.

![Öffnen](bilder/poststelle/oeffnen.png)

### 8. Mit Heltec V3, V4 oder T190

![V3 und T190](bilder/poststelle/varianten.png)

Rückschale, Öffner und Akkufach sind dieselben. Diese Platinen stehen **quer** in `fuss.stl` statt hochkant in `fuss_hochkant.stl`, USB-C links, Tasten oben, Rasthaken unten. Statt `front.stl`, `zwischenwand.stl` und `taste.stl` druckst du:

| Platine | Front | Zwischenwand | Taste |
|---|---|---|---|
| V3 | `front_v3_v4.stl` | `zwischenwand_v3.stl` | 1 × `fronttaste_v3_v4.stl` |
| V4 | `front_v3_v4.stl` | `zwischenwand_v4.stl` | 1 × `fronttaste_v3_v4.stl` |
| T190 | `front_t190.stl` | `zwischenwand_t190.stl` | 2 × `fronttaste_t190.stl` |

Alles andere geht wie oben, mit diesen Unterschieden:

1. **Zuerst nur die Front drucken** und die Platine einlegen, Display nach unten, USB-C links. Sie muss auf den schmalen Auflagen am Rand liegen, nichts darf auf das Glas drücken.
2. Die Taste kommt **vor** der Platine von innen in das Loch vorn. Bei V3 und V4 ist es oben PRG (V4: USER), darunter liegt RST hinter dem Nadelloch. Beim T190 sind beide Tasten frei belegbar, RST erreichst du durch das Loch oben.
3. **Stiftleisten nicht anlöten.** Zwischen Platine und Zwischenwand ist kein Platz dafür.
4. **LoRa-Antenne:** V3 und V4 haben den Anschluss an der Spitze gegenüber von USB-C. Beim T190 sitzt er auf dem Metallkästchen „HT-RA62“. Erst Antenne, dann Strom.
5. **Akku:** Die Buchse sitzt hinten neben USB-C. Das **V4 hat dort zwei gleiche Buchsen**: Der Akku gehört in die **obere** (Seite der Taste USER). Die untere ist für eine Solarzelle. Vergleiche mit dem Aufdruck, bevor du einsteckst.

## Postkasten

<img src="bilder/geraete/postkasten.png" width="88" align="right" alt="">

![Postkasten](bilder/postkasten/leuchtbrief.png)

> **Ungetestet.** Das Gehäuse wurde noch nie gedruckt, die Firmware lief noch auf keinem dieser Boards. Teile: [Bestellliste](bestellliste.md#postkasten).

### 1. Drucken

PETG, 0,2 mm, ohne Stützen. Alle Teile liegen schon richtig.

| Ausführung | Teile |
|---|---|
| **Leuchtbrief** | `kasten`, `front_leuchtbrief`, `leuchtbrief` (weiß oder transparent), `einsatz_atoms3`, `sockel` |
| **mit Poststelle** | `kasten_antenne`, `front_poststelle`, `fronttaste`, `einsatz_v3` oder `einsatz_v4`, `sockel` |

Drucke Front und Einsatz zuerst und probiere die Elektronik an.

### 2. Leuchtbrief

![Schnitt](bilder/postkasten/leuchtbrief_schnitt.png)

1. AtomS3 Lite mit der Taste nach vorn in die Schale des Einsatzes legen, USB-C nach unten.
2. USB-C-Kabel von hinten durch die Öffnung des Kastens und unten durch den Ausschnitt des Einsatzes führen, dann einstecken.
3. Einsatz in den Kasten schieben, bis er auf den Leisten aufliegt.
4. Leuchtbrief von hinten in die Front legen. Front gerade aufdrücken, bis es links und rechts klickt.
5. Vor dem Zusammenbau die [Firmware aufspielen](#firmware-aufspielen) (Modul **Postkasten**, Board **M5Stack AtomS3 Lite**) und koppeln: Beim ersten Start blinkt der Postkasten blau, dann im Webinterface der Basis **Module suchen** wählen. Der Brief muss sich leicht drücken lassen. Sitzt er stramm auf der Taste, feile seinen Stift hinten um etwa 0,3 mm kürzer.
6. In den Sockel stellen.

**Es läuft, wenn** der Brief warm atmet, sobald ein Tafflyn oder ein Freund geschrieben hat. Drückst du darauf, geht er aus.

### 3. Mit Poststelle

![Schnitt](bilder/postkasten/mit_v3_schnitt.png)

**Für den Akku gelten die [Hinweise oben](#sicherheit-beim-akku) und die der [Poststelle](#poststelle-heltec-e290).** Firmware ist die der Poststelle, Board **WiFi LoRa 32 V3** oder **V4**. Lass den Aufbau vor dem Dauerbetrieb von jemandem prüfen, der sich mit LiPo-Akkus auskennt.

1. Antennenbuchse von innen durch das Loch oben in der Rückwand stecken, Mutter außen mit den Fingern festziehen, Antenne aufschrauben.
2. Akku messen (Plus auf der Seite „+“) und zwischen die zwei Leisten an der Rückwand legen, Kabel nach unten. Er darf nicht klemmen. Mit etwas Schaumstoff sichern.
3. Einsatz einschieben. Antennenkabel oben, Akkukabel und USB-Kabel unten durch die Ausschnitte führen.
4. Taste in die Front stecken, Platine mit dem Display nach vorn und USB-C nach unten in den Rahmen legen.
5. **Zuerst die Antenne**, dann den Akku einstecken. Beim V4 ist die Akkubuchse von hinten gesehen die **rechte**, die linke ist für Solar. Aufdruck vergleichen.
6. USB-C-Winkelstecker einstecken. Front aufdrücken, bis es links und rechts klickt. Kein Kabel darf unter einer Säule liegen.

### 4. Öffnen

Netzteil abziehen, Kasten aus dem Sockel heben. Einen breiten Zapfen des Öffners in das Fenster links drücken und die Front dort ein Stück herausziehen, dann rechts genauso. Klemmt sie, hilft der Spatel in der Kerbe unten. Kein Metall benutzen, innen liegt der Akku. **Zuerst den Akku ausstecken.**

## Speicherbasis

<img src="bilder/geraete/speicherbasis.png" width="88" align="right" alt="">

Kiste auf einer Palette mit Speicherkarte. Teile: [Bestellliste](bestellliste.md#speicherbasis).

> **Ungetestet.** Das Gehäuse wurde noch nie gedruckt, die Firmware lief noch auf keiner echten Platine und mit keiner echten Karte. Trotz des Namens ist sie ein **Modul**, keine Basis.

![Speicherbasis](bilder/speicherbasis/ansicht.png)

### 1. Drucken

PETG, 0,2 mm, ohne Stützen, so wie die Dateien liegen. **Zuerst nur `einsatz.stl`** und die Platine anprobieren, dann `kiste.stl`, `palette.stl` und eine Front:

- `front_ohne_display.stl` passt immer.
- `front_muster.stl` mit 2 × `querleiste.stl` passt **nur**, wenn die Platine deines Displays 86 × 50 mm groß ist. Für jedes andere wird die Front angepasst: Miss Breite und Höhe der Platine, die Bildfläche und ihren Abstand zu den Rändern.

### 2. Firmware aufspielen

[Firmware aufspielen](#firmware-aufspielen): Modul **Speicherbasis**, Board **Waveshare ESP32-S3-ETH mit microSD-Karte**. Karten bis 32 GB sind fertig eingerichtet, größere vorher am PC mit FAT32 formatieren.

### 3. Platine einsetzen

1. Netzteil ist nicht angeschlossen. microSD-Karte einstecken, bis sie sitzt.
2. Platine mit der Netzwerkbuchse **nach unten** halten, die Stifte zeigen nach oben.
3. Das Ende mit der Karte schräg unter die zwei festen Haken schieben, dann das andere Ende herunterdrücken, bis beide Haken an der Seite einrasten. Nur am Platinenrand drücken.
4. Einsatz von vorn in die Kiste schieben: links unter die Leiste, rechts hinten unter die kleine Nase. Die Buchsen zeigen zur Öffnung rechts.

![Innen](bilder/speicherbasis/innen.png)

### 4. Display anschließen (wenn vorhanden)

Die fertige Firmware lässt das Display **ausgeschaltet**, weil sie den Typ nicht kennt. Lass es fürs Erste weg und nimm die Front ohne Display. Die Belegung für später:

**Immer ohne Strom stecken und nach Aufdruck gehen, nicht nach Reihenfolge.**

| Display | Platine |
|---|---|
| VCC | 3V3 (steht am Display „5V“, dann VBUS) |
| GND | GND |
| SCK, CLK oder SCL | IO17 |
| MOSI, SDI oder SDA | IO16 |
| CS | IO18 |
| DC, RS oder A0 | IO15 |
| RST oder RES | IO2 |
| BL, BLK oder LED | IO1. Im Zweifel 3V3 |

Zwischen IO18 und IO15 liegt RUN, dort kommt nichts hin. Alles andere am Display bleibt frei, auch sein eigener Kartenleser.

Display von hinten in die vier Winkel der Front legen. Die zwei Querleisten leicht biegen und in die Schlitze links und rechts einsetzen, die Polster drücken auf die Ecken der Platine, nicht auf Bauteile.

### 5. Schließen

Kabel nach oben in den freien Raum legen, nichts einklemmen. Front gerade ansetzen und drücken, bis die vier Haken einrasten. Kiste auf die Palette stellen, dann USB-C anschließen.

### 6. Koppeln und prüfen

1. An der Basis **Module suchen** drücken.
2. Im Webinterface den **Wiederherstellungscode** (`TL1-…`) anzeigen, aufschreiben und bestätigen. Ohne Basis **und** ohne diesen Code kann niemand das Archiv lesen. Bewahre ihn getrennt von der Karte auf.
3. **Es läuft, wenn** die LED alle fünf Sekunden kurz blitzt.

### 7. Karte wechseln

Netzteil und Netzwerkkabel abziehen. Kiste von der Palette nehmen. Die zwei breiten Zapfen des Öffners oben in die Fenster drücken und die Front dort ein Stück herausziehen, dann unten genauso. Die Karte steckt links am Ende der Platine und lässt sich dort zur Seite herausziehen. **Nie im Betrieb herausziehen.**

## Kopf auf dem Haus

Eine Gehäusefamilie für alle Basen. Die **Hauptbasis** ist ein flaches Haus mit dem Raspberry Pi, darauf sitzt der Kopf mit der Funkbrücke. Die **Mini-Basis** ist derselbe Kopf allein, mit Display oder mit Leuchtaugen. Für das runde Display gibt es die [Brücke mit rundem Auge](#brücke-mit-rundem-auge).

| Hauptbasis | Mini-Basen |
|---|---|
| ![Haus mit Kopf](bilder/basis-familie/1-hauptbasis-vorne.png) | ![Kopf mit Display und Kopf mit Leuchtaugen](bilder/basis-familie/3-mini-basen.png) |

> **Noch nie gedruckt.** Drucke zuerst das [Klips-Teststück](#zuerst-das-klips-teststück) und die zwei Passproben der [Sprach-Brücke](#sprach-brücke). Der Platz für Lautsprecher, Verstärker und Mikrofon ist angenommen, nicht an echten Teilen gemessen.

Die Hauptbasis ist mit Pi 3B, 4B oder 5 etwa 101 × 90 mm groß und mit Hörnern 130 mm hoch. Der Kopf misst 78 × 83 × 85 mm. Darin steckt ein ESP32-S3 N16R8 mit den Teilen der [Mini-Basis mit Display und Sprache](#mini-basis-mit-display-und-sprache).

### 1. Drucken

PETG, 0,2 mm Schichten, 3 Wände, 20 % Füllung, ohne Stützen. Alle Dateien liegen richtig auf dem Druckbett. Teile mit `haus_` und `kopf_` liegen im Ordner [„basis-familie“](../druck/basis-familie), das Gehäuse des Kopfes in [„bruecke-sprache“](../druck/bruecke-sprache), Füße und Öffner in [„gemeinsam“](../druck/gemeinsam).

| Für | Teile |
|---|---|
| **Haus** (nur Hauptbasis) | `haus_unterteil_…`, `haus_dach_…` und `haus_blende_…` passend zu deinem Pi, `haus_tuer`, 2 × `haus_fensterrahmen`, 4 × `haus_klemmhuelse`, 4 × `fuss` |
| **Kopf, immer** | `gehaeuse`, `leuchttaste`, ein Lautsprecherschlitten (welcher, steht bei der [Sprach-Brücke](#sprach-brücke)), `kopf_horn_links`, `kopf_horn_rechts`, 4 × `fuss`, `oeffner` |
| **Kopf mit Display** | `kopf_front_display`, `kopf_traeger_display`, `kopf_lichtscheibe_display` |
| **Kopf mit Leuchtaugen** | `kopf_front_augen`, `kopf_traeger_augen`, `kopf_lichtscheibe_augen`, `kopf_auge_links`, `kopf_auge_rechts`, 2 × `kopf_pupille` |

Der Pi 3B+ nimmt die Teile mit `3b`. Farben wie im Bild: Dach, Fensterrahmen und Front lila, Unterteil, Blenden und Gehäuse creme, Tür und Hörner gold, Füße und Pupillen dunkel. **Lichtscheibe, Träger, Augen und Leuchttaste müssen weiß sein**, dort leuchten die LEDs hindurch.

### 2. Haus zusammenstecken

![Einzelteile des Hauses](bilder/basis-familie/4-haus-einzelteile.png)

1. Netzteil abziehen, microSD-Karte herausnehmen.
2. Tür und Fensterrahmen von vorn eindrücken, die Füße von unten.
3. Blenden an die Buchsen des Pi halten und zusammen mit der Platine von oben einsetzen, bis sie auf den vier Säulen liegt.
4. Auf jeden Zapfen eine Klemmhülse drücken. Nur auf die Hülse drücken, nie auf Bauteile.
5. Dach vorn mit den zwei Zungen einhängen, hinten herunterdrücken, bis es zweimal klickt.

Öffnen: die breiten Zapfen des Öffners hinten in die zwei Schlitze drücken und das Dach hinten anheben.

### 3. Kopf zusammenstecken

![Einzelteile des Kopfes mit Display](bilder/basis-familie/5-kopf-display-einzelteile.png)

Alles ohne Strom.

1. Hörner auf die Laschen der Front schieben, bis sie anliegen.
2. **Mit Display:** dünne Kabel ans Display löten. Display, Mikrofon mit einem Ring aus Schaumstoff und Lichtscheibe von hinten in die Front legen.
   **Mit Leuchtaugen:** Pupillen in die Augen drücken. Augen, Mikrofon und Lichtscheibe von hinten einlegen.
3. Den LED-Streifen in die Nut des Trägers kleben. Für die Augen kommt ein zweites Stück mit 44 mm in die obere Nut, je eine LED möglichst hinter ein Auge. Es wird hinter dem ersten Stück angeschlossen, DOUT an DIN.
4. Den Träger auf die drei Säulen drücken.
5. Weiter wie bei der [Sprach-Brücke](#sprach-brücke), Abschnitt 3, ab Schritt 4. Die Anschlüsse zeigt der Schaltplan der [Mini-Basis](#mini-basis-mit-display-und-sprache).
6. Bei der Hauptbasis den Kopf mit seinen Füßen in die Mulden im Dach stellen. Er lässt sich einfach abheben.

![Einzelteile des Kopfes mit Leuchtaugen](bilder/basis-familie/6-kopf-augen-einzelteile.png)

### 4. Firmware

- **Kopf auf der Hauptbasis:** [Funkbrücke](#funkbrücke), Board ESP32-S3.
- **Mini-Basis:** Modul **Basis**, Board **ESP32-S3-Entwicklerboard N16R8**.

## Sprach-Brücke

Ein Gehäuse für die Funkbrücke auf dem ESP32-S3 N16R8 mit Display, Mikrofon, Lautsprecher und acht LEDs. Die LEDs leuchten als Mund, der Tafflyn oben ist die Taste BOOT. 78 mm breit, 82 mm tief, 83 mm hoch, rund 115 g PETG.

> **Noch nie gedruckt.** Die Firmware für Ton, Display und Streifen ist fertig, lief aber noch nie auf echter Hardware. Drucke zuerst nur die zwei Passproben.

![Ansicht](bilder/bruecke-sprache/1-ansicht.png)

**Du brauchst** die Teile aus der [Bestellliste](bestellliste.md#sprach-brücke), dünnen Schaumstoff, doppelseitiges Klebeband und einen Kabelbinder.

### 1. Passproben

Ordner [„bruecke-sprache“](../druck/bruecke-sprache): `passprobe_usb.stl` und `passprobe_front.stl`, zusammen rund 12 g. Alle Dateien liegen richtig auf dem Druckbett, Stützen sind nicht nötig.

1. Board von vorn mit den USB-Buchsen in die erste Probe schieben, Stifte nach unten. Beide Buchsen müssen in ihren Öffnungen sitzen, beide Stecker müssen ganz hineingehen.
2. Display in den Rahmen der zweiten Probe legen, Stiftleiste oben. Das Bild muss im Fenster ganz zu sehen sein.
3. Mikrofon in den runden Ring legen. Das Schallloch muss hinter den sieben Löchern liegen.

Passt etwas nicht, melde das Maß, bevor du den Rest druckst.

### 2. Drucken

`gehaeuse.stl`, `front.stl`, `traeger.stl`, `lautsprecherschlitten_40.stl`, viermal `fuss.stl`, dazu `lichtscheibe.stl` und `leuchttaste.stl` in Weiß. Statt `lautsprecherschlitten_40` geht auch der flache Schlitten.

| Lautsprecher | Schlitten |
|---|---|
| flach, 20 × 30 × 6,8 mm (empfohlen, hat seinen Resonanzraum schon dabei) | `lautsprecherschlitten_20x30` im Ordner [„basis-familie“](../druck/basis-familie) |
| rund, 40 mm Durchmesser, höchstens 20 mm hoch | `lautsprecherschlitten_40` |

![Aufteilung des Kopfes mit dem ESP32-S3, die Teile sind nummeriert](bilder/gehaeuse/s3-innen.jpg)

### 3. Zusammenbau

![Einzelteile](bilder/bruecke-sprache/3-einzelteile.png)

Alles ohne Strom.

1. Dünne Kabel ans Display löten. Für Stecker ist dahinter kein Platz.
2. Lichtscheibe, Display und Mikrofon von hinten in die Front legen. Zwischen Mikrofon und Front kommt ein Ring aus Schaumstoff.
3. Den Streifen mit acht LEDs in die Nut des Trägers kleben, die Kabel gehen durch die Schlitze nach hinten. Schaumstoff auf die Stützen für Display und Mikrofon kleben, dann den Träger auf die drei Säulen drücken.
4. Den Verstärker in den Rahmen an der Rückwand kleben.
5. Das Gehäuse auf den Kopf stellen und die Leuchttaste von innen einlegen.
6. Die Kabel auf die Stifte des Boards stecken und das Board mit den USB-Buchsen voran einschieben, bis die Zunge einrastet.
7. Den Lautsprecher mit der Schallseite nach unten in den Schlitten legen und einschieben.
8. Das 5-V-Kabel für den Streifen durch das runde Loch führen und mit dem Kabelbinder sichern.
9. Die Front aufdrücken, bis beide Seiten klicken. Füße einstecken.

### 4. Anschlüsse

![Verdrahtung der Sprach-Brücke](bilder/verdrahtung/sprach-bruecke.png)

| Teil | Anschlüsse am ESP32-S3 |
|---|---|
| Mikrofon INMP441 | VDD 3V3, GND und L/R an GND, SCK 4, WS 5, SD 6 |
| Verstärker MAX98357A | VIN 5V, GND, LRC 12, BCLK 13, DIN 14 |
| Display | VCC 3V3, GND, SCL 7, SDA 15, RES 16, DC 17, CS 18, BLK 8 |
| LED-Streifen | DIN 11 über 330 Ohm |

Der Streifen bekommt seine 5 Volt vom eigenen Netzteil. **GND von Netzteil und Board verbinden, die 5 Volt nicht.**

### 5. Öffnen

Haken durch die Schlitze links und rechts eindrücken und die Front unten an der Kerbe mit dem Öffner abheben. Vor dem Herausziehen des Boards die Zunge vorn nach unten drücken.

## Brücke mit rundem Auge

Eine Funkbrücke mit rundem Display (ESP32-C6-LCD-1.28), Leuchtring, Mikrofon und Lautsprecher. Gehäuse, Leuchttaste, Hörner und Füße sind dieselben wie beim [Kopf auf dem Haus](#kopf-auf-dem-haus), nur die Front ist neu. 78 × 83 × 85 mm, passt auch auf das Haus mit dem Raspberry Pi.

![Links die Brücke mit rundem Auge, rechts der Kopf mit dem ESP32-S3](bilder/gehaeuse/brueckenkoepfe.jpg)

> **Noch nie gedruckt.** Gehäuse und Firmware sind nur am PC geprüft. Die Dicke des Boards (4,2 mm vom Displayglas bis zur Rückseite der Platine) ist angenommen. Drucke zuerst nur die Passproben.

**Du brauchst** die Teile aus der [Bestellliste](bestellliste.md#brücke-mit-rundem-auge), einen Lötkolben, dünne Litze, Schaumstoffklebeband und einen Kabelbinder.

### 1. Passproben

![Passprobe: Fassung für das runde Board und Ring für das Mikrofon](bilder/basis-familie/9-passprobe-rund.png)

`passprobe_rund` und `passprobe_usb`, dazu gleich `rund_einschub`, den brauchst du später sowieso. Teile mit `rund` liegen im Ordner [„basis-familie“](../druck/basis-familie), `passprobe_usb` in [„bruecke-sprache“](../druck/bruecke-sprache).

1. Board mit dem Display nach oben in die Fassung legen, USB-C in die Lücke. Es muss auf den vier Stützen aufliegen. **Das Glas soll mit dem Rand der Fassung abschließen.** Liegt es tiefer, kommt später Schaumstoff auf die Stützen. Steht es mehr als 0,5 mm heraus, melde das Maß, bevor du den Rest druckst.
2. Winkelstecker anstecken. Er darf höchstens 12 mm über die Buchse hinausstehen.
3. Mikrofon in den kleinen Ring legen. Das Schallloch muss hinter den sieben Löchern liegen.
4. USB-C-Buchse in die Mulde des Einschubs legen und ihn in `passprobe_usb` schieben. Ein USB-C-Kabel muss sich von hinten ganz einstecken lassen.

### 2. Drucken

PETG, 0,2 mm Schichten, 3 Wände, 20 % Füllung, ohne Stützen. Alle Dateien liegen richtig auf dem Druckbett.

| Farbe | Teile |
|---|---|
| Lila | `rund_front` |
| Creme | `gehaeuse` |
| Gold | `kopf_horn_links`, `kopf_horn_rechts` |
| **Weiß, sonst leuchtet nichts** | `rund_leuchtring`, `rund_traeger`, `leuchttaste` |
| Dunkel | `rund_augenring`, 4 × `fuss` |
| beliebig | `rund_einschub`, `lautsprecherschlitten_20x30`, `oeffner` |

### 3. Firmware zuerst

Das Board noch **vor** dem Einbau mit einem normalen USB-C-Kabel an den PC anschließen und die [Funkbrücke](#funkbrücke) aufspielen. Nimm die Datei mit `bruecke-c6-rund` im Namen. Fehlt sie bei den Downloads noch, kommt sie mit dem nächsten Release. Geht das Display an, das Board wieder abziehen. Bleibt es dunkel, bau noch nichts ein.

### 4. Löten

![Verdrahtung der Brücke mit rundem Auge](bilder/verdrahtung/rundes-auge.png)

| Teil | Wohin |
|---|---|
| Mikrofon INMP441 | VDD an **3V3**, GND und L/R an GND, SCK an IO1, WS an IO2, SD an IO3 |
| Verstärker MAX98357A | VIN an **5 Volt der USB-C-Buchse**, GND, BCLK an IO1, LRC an IO2, DIN an IO4, SD an IO23, GAIN bleibt frei |
| LED-Ring | DIN über 330 Ohm an IO6, 5V an die USB-C-Buchse, GND |
| Taster | ein Bein an BOOT, das Bein schräg gegenüber an GND |
| Winkelstecker | seine vier Adern an VBUS, GND, D+ und D− der USB-C-Buchse |

IO1 und IO2 gehen an Mikrofon **und** Verstärker. Alle GND werden verbunden.

- **Miss die vier Adern des Winkelsteckers nach**, bevor du ihn ansteckst. Die Farben (meist Rot 5 Volt, Schwarz GND, Grün D+, Weiß D−) stimmen nicht immer. Vertauschte 5 Volt zerstören das Board.
- An die 14-polige Leiste kommen niemals 5 Volt.
- Die Leuchttaste leuchtet, wenn du zwei LEDs vom Rest des Streifens unter sie klebst. Ihr DIN kommt an dieselbe Stelle wie der DIN des Rings, hinter den Widerstand. Sie zeigen dann dasselbe wie die ersten zwei LEDs. Das ist freiwillig.
- Stecke alles einmal offen zusammen und probiere es aus, bevor du es einbaust.

### 5. Zusammenbau

![Aufteilung der Brücke mit rundem Auge, die Teile sind nummeriert](bilder/gehaeuse/rundes-auge-innen.jpg)

Alles ohne Strom.

1. Hörner auf die Laschen der Front (1) schieben, bis sie anliegen.
2. Den LED-Streifen (6) mit 17 LEDs außen um die Fassung des Trägers (7) kleben. Die Lücke bleibt dort, wo die Fassung offen ist. Die Kabel gehen durch den Schlitz nach hinten.
3. Das 14-polige Kabel ans Board stecken und durch den Träger führen. Das Board (4) von vorn in die Fassung legen, USB-C zeigt von vorn gesehen nach **rechts**. Winkelstecker anstecken, sein Kabel geht nach hinten.
4. Die Front mit dem Gesicht nach unten auf ein weiches Tuch legen. Zuerst den Leuchtring (2), dann den Augenring (3) einlegen. Das Mikrofon (5) kommt mit einem Ring aus Schaumstoff hinter die Löcher.
5. Den Träger mit dem Board auf die drei Säulen der Front drücken. Das Display darf nicht unter Druck stehen.
6. Den Verstärker (9) in den Rahmen an der Rückwand des Gehäuses (12) kleben.
7. Das Gehäuse auf den Kopf stellen und die Leuchttaste (11) von innen einlegen.
8. USB-C-Buchse und Taster in den Einschub (10) setzen, das Kabel der Buchse mit dem Kabelbinder am Schlitz sichern. Den Einschub mit der Buchse voran einschieben, bis die Zunge einrastet.
9. Den Lautsprecher (8) mit der Schallseite nach unten in den Schlitten legen und einschieben.
10. Kabel ordnen, die Front aufdrücken, bis beide Seiten klicken. Füße einstecken.
11. Das Netzteil (5 Volt, mindestens 1 A) hinten an die USB-C-Buchse stecken.

**Es läuft, wenn** das Display ein Bild zeigt und der Ring leuchtet. Danach geht es bei der [Funkbrücke](#funkbrücke) mit dem Koppeln weiter. Zum Sprechen hältst du die Leuchttaste gedrückt. Auf einen Namen hört diese Brücke nicht.

### 6. Öffnen

Wie bei der [Sprach-Brücke](#sprach-brücke): Haken durch die Schlitze links und rechts eindrücken und die Front unten an der Kerbe mit dem Öffner abheben. Vor dem Herausziehen des Einschubs die Zunge vorn nach unten drücken.

# Zubehör

## Nest-Sockel

Ein Sockel mit zwei Mulden für zwei runde Geräte im [Kiesel-Gehäuse](#rundes-gerät-mit-gehäuse): eine Station und ein Tafflyn. **Noch nie gedruckt.** Eine Firmware, die das runde Gerät zur Basis macht, gibt es noch nicht. Bis dahin ist der Sockel ein Ladeplatz für zwei Tafflyns.

![Nest](bilder/homestation/nest_schraeg.png)

1. [`nest_sockel.stl`](../druck/homestation/nest_sockel.stl) drucken: 176 × 108 × 15 mm, PETG oder PLA, 10 bis 15 % Füllung, ohne Stützen, flache Seite aufs Bett. Das Druckbett braucht mindestens 180 × 180 mm.
2. USB-Kabel in die Kanäle legen und nach hinten herausführen.
3. Geräte in die Mulden stellen und anstecken.
