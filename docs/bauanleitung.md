# Tafflyns · Bauanleitung

Hier steht zu jedem Gerät, was du brauchst, wie du es verdrahtest, wie die Firmware darauf kommt, wie du es zusammenbaust und woran du merkst, dass es läuft. Was die Teile kosten und wo es sie gibt, steht in der [Bestellliste](bestellliste.md), die Bedienung im [Handbuch](handbuch.md).

## Was möchtest du bauen?

**Am einfachsten fängst du so an:** ein fertiges [T-Embed](#t-embed-cc1101) als Tafflyn und ein [ESP32-S3-Entwicklerboard](#einfache-basis) als Basis. Beides läuft auf echter Hardware, und du brauchst weder Lötkolben noch 3D-Drucker.

| | Gerät | Aufgabe | Arbeit | Stand |
|---|---|---|---|---|
| <img src="bilder/geraete/t-embed.png" width="40" alt=""> | [T-Embed CC1101](#t-embed-cc1101) | Tafflyn | nur Firmware | **läuft auf echter Hardware** |
| <img src="bilder/geraete/t-deck.png" width="40" alt=""> | [T-Deck, T-Deck Plus](#t-deck-und-t-deck-plus) | Tafflyn | nur Firmware | **läuft auf echter Hardware** (T-Deck Plus) |
| <img src="bilder/geraete/rundes-geraet.png" width="40" alt=""> | [Rundes Gerät mit Gehäuse](#rundes-gerät-mit-gehäuse) | Tafflyn | drucken, stecken | ungetestet, Gehäuse noch nie gedruckt |
| <img src="bilder/geraete/cyd.png" width="40" alt=""> | [CYD 2,8 Zoll](#cyd-28-zoll) | Tafflyn | nur Firmware | ungetestet |
| <img src="bilder/geraete/ohne-display.png" width="40" alt=""> | [Board ohne Display](#tafflyn-ohne-display) | Tafflyn | nur Firmware | ungetestet |
|  | [Sprachstation](#sprachstation) | Tafflyn mit Ohren und Stimme | elf Kabel | ungetestet |
| <img src="bilder/geraete/basis.png" width="40" alt=""> | [Einfache Basis](#einfache-basis) | Basis | nur Firmware | **läuft auf echter Hardware** |
| <img src="bilder/geraete/tv-basis.png" width="40" alt=""> | [TV-Basis](#tv-basis) | Basis mit Bildschirm | Firmware, Umbau freiwillig | **läuft auf echter Hardware**, Klang nicht bestätigt |
| <img src="bilder/geraete/buero-basis.png" width="40" alt=""> | [Büro-Basis](#büro-basis) | Basis mit Luftsensor | vier Kabel | **läuft auf echter Hardware**, Sensor nicht bestätigt |
| <img src="bilder/marke/tafflynos-icon.png" width="40" alt=""> | [TafflynOS-Haus](#tafflynos-haus-raspberry-pi) | Zentrale auf dem Raspberry Pi | drucken, stecken | TafflynOS **läuft** auf dem Pi 4, Gehäuse noch nie gedruckt |
|  | [Funkbrücke](#funkbrücke) | verbindet TafflynOS mit den Tafflyns | nur Firmware | **läuft auf echter Hardware** (D1 mini ESP32, ESP32-S3) |
| <img src="bilder/geraete/display-basis.png" width="40" alt=""> | [Display-Basis](#display-basis-35-zoll) | Basis mit Touch und Akku | drucken, stecken, klemmen | ungetestet, Gehäuse noch nie gedruckt |
| <img src="bilder/geraete/poststelle.png" width="40" alt=""> | [Poststelle (Modul)](#poststelle-heltec-e290) | Briefe über LoRa | drucken, stecken | Gehäuse noch nie gedruckt, noch kein Brief über echtes LoRa |
| <img src="bilder/geraete/postkasten.png" width="40" alt=""> | [Postkasten](#postkasten) | leuchtet bei Post | drucken, stecken | ungetestet, Gehäuse noch nie gedruckt |
| <img src="bilder/geraete/postamt.png" width="40" alt=""> | [Postamt](#postamt) | Postfächer und Archiv | acht Kabel | ungetestet, noch ohne Gehäuse |
| <img src="bilder/geraete/speicherbasis.png" width="40" alt=""> | [Speicherbasis (Modul)](#speicherbasis) | Lager auf microSD | drucken, stecken | ungetestet, Gehäuse noch nie gedruckt |
| <img src="bilder/geraete/fahrmodul.png" width="40" alt=""> | [Fahrmodul](#fahrmodul) | fährt dein Tafflyn | drucken, stecken, verkabeln | ungetestet, Gehäuse noch nie gedruckt |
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
| Stützen | keine, außer bei der Rückschale des runden Geräts und der Wanne des Fahrmoduls |

**Immer zuerst das Probeteil drucken** und die Platine anprobieren. Danach erst die großen Teile.

### Firmware aufspielen

Das geht bei jedem Board gleich, am besten **vor** dem Zusammenbau:

1. Board mit dem Datenkabel an den PC stecken. Bei Geräten mit LoRa vorher die Antenne anstecken, einen Akku noch nicht.
2. In der Tafflyns-App **Einstellungen**, **Flashen** öffnen. **Modul** und **Board** wählen, die Namen stehen unten bei jedem Gerät.
3. **Board erkennen** drücken. Findet die App nichts, den Boot-Modus von Hand starten, siehe Tabelle.
4. Beim ersten Mal **Komplett neu** wählen und die Sicherung angeschaltet lassen. Das löscht, was vorher auf dem Board war.
5. **Flashen** drücken und warten, bis das Board von selbst neu startet.

![Die Seite Flashen](bilder/flasher/start.png)

| Board | Boot-Modus von Hand |
|---|---|
| T-Embed | Drehrad gedrückt halten, kurz RST drücken, Drehrad loslassen |
| T-Deck | einschalten, Rollkugel gedrückt halten, kurz RST an der Seite drücken, Kugel loslassen |
| Waveshare (rund, 3,5 Zoll, ETH), ESP32-S3, CYD | BOOT gedrückt halten, kurz RESET oder RST drücken, BOOT loslassen |
| ESP32-Entwicklerboard, General Driver | BOOT gedrückt halten, kurz EN drücken, BOOT loslassen |
| Heltec E290, V4, T190 | USER gedrückt halten, kurz RST drücken, USER loslassen |
| Heltec V3 | PRG gedrückt halten, kurz RST drücken, PRG loslassen |
| AtomS3 Lite | Reset an der Seite etwa zwei Sekunden halten, bis es grün leuchtet |
| LILYGO T7, MINI D1 ESP32 | Pin 0 mit GND verbinden, kurz RST drücken, Verbindung lösen |

Mehr zur App und zu Fehlern unter Linux: [Handbuch, Kapitel 17](handbuch.md#firmware-aufspielen).

### Reihenfolge und Koppeln

1. **Zuerst die Basis** aufspielen und [mit dem Handy ins WLAN bringen](handbuch.md#einrichten-mit-dem-handy).
   Nimmst du einen Raspberry Pi, geht es [mit TafflynOS](handbuch.md#22-tafflynos-die-basis-auf-dem-raspberry-pi) los, danach folgt die Funkbrücke.
2. **Tafflyns** aufspielen, ein Ei aussuchen und sie am Gerät unter **Menü, Basis** [bekannt machen](handbuch.md#11-die-basis-und-updates-am-tafflyn).
3. **Module** (Poststelle, Postkasten, Speicherbasis, Fahrmodul) einschalten und im Webinterface der Basis unter **Module** auf [**Module suchen**](handbuch.md#module-suchen) drücken. Sie bekommen das WLAN von der Basis, du tippst nichts ein.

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

## CYD 2,8 Zoll

<img src="bilder/geraete/cyd.png" width="88" align="right" alt="">

Günstiges Board mit Touch-Bildschirm (ESP32-2432S028R). **Ungetestet**, rechne mit Kleinigkeiten wie einem verschobenen Bild.

1. [Firmware aufspielen](#firmware-aufspielen): Modul **Mainmodul**, Board **CYD 2.8 Zoll**.
2. Ein Ei antippen und bestätigen.

Das CYD hat wenig Speicher: Updates gehen nur per USB, und der gemeinsame Radioempfang fehlt. [Bedienung am CYD](handbuch.md#bedienung-am-cyd)

## Tafflyn ohne Display

<img src="bilder/geraete/ohne-display.png" width="88" align="right" alt="">

Ein nacktes Entwicklerboard als vollwertiges Tafflyn, bedient über eine Basis. **Ungetestet.**

1. [Firmware aufspielen](#firmware-aufspielen): Modul **Mainmodul**, Board **ESP32-S3-Entwicklerboard ohne Display** (N16R8 oder N8R8). Für ein ESP32 mit 4 MB gibt es eine Versuchsfassung.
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

![Explosionsansicht](bilder/gehaeuse/explosion.png)

### Teile und Druck

- Elektronik: siehe [Bestellliste](bestellliste.md) (Board, Lautsprecher 2030 Type B, Akku 103450 mit 1,25-mm-Stecker, microSD)
- Druckteile: Ordner [„gehaeuse“](../druck/gehaeuse)

| Datei | Material | Ausrichtung | Stützen | Zeit (ca.) |
|---|---|---|---|---|
| `testring.stl` | PETG | wie exportiert | nein | 25 min |
| `front.stl` | PETG, Farbe 1 | Display-Seite aufs Bett (so exportiert) | nein | 1,5 h |
| `rueck.stl` | PETG, Farbe 2 | Öffnung nach oben (so exportiert) | **ja: Baumstützen nur vom Bett**, Brim | 3 h |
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

**Es läuft, wenn** <http://tafflyns.local> im Browser das Webinterface zeigt. Was die LED bedeutet, steht im [Handbuch](handbuch.md#die-led-der-basis).

## TV-Basis

<img src="bilder/geraete/tv-basis.png" width="88" align="right" alt="">

Der kleine Würfel „Nerdminer TV“ (NMMiner NM-TV-154) mit 1,54-Zoll-Bildschirm. **Läuft auf echter Hardware**, nur der Klang ist noch nicht bestätigt.

1. [Firmware aufspielen](#firmware-aufspielen): Modul **Basis**, Board **NMMiner NM-TV-154**. **Lass die Sicherung angeschaltet**, sonst bekommst du die Miner-Firmware nicht zurück.
2. Der Bildschirm zeigt WLAN-Name und Passwort. Damit [einrichten](handbuch.md#einrichten-mit-dem-handy).

**Es läuft, wenn** die Uhr mit Landschaft erscheint und <http://tafflyns-tv.local> das Webinterface zeigt.

**Lautsprecher und Licht (freiwillig).** Beides ist nicht eingebaut und muss an die Platine im Würfel, je nach Ausführung mit dem Lötkolben. Ohne läuft alles andere genauso. Vor dem Öffnen den Stecker ziehen.

| Teil | Anschluss |
|---|---|
| Lautsprecher, Signal | GPIO 4. Ein Piezo darf direkt daran, für einen Lautsprecher mit 4 oder 8 Ohm gehört ein kleiner Verstärker dazwischen |
| WS2812, DIN | GPIO 5, bis zu 8 LEDs |
| WS2812, Strom | 5V und GND |

## Büro-Basis

<img src="bilder/geraete/buero-basis.png" width="88" align="right" alt="">

Basis fürs Büro mit dem Sensor BME680 für Temperatur, Luftfeuchte, Luftdruck und Luftqualität. Board, Funk und WLAN **laufen auf echter Hardware**. Der Sensor hat dort mit dieser Firmware noch nicht geantwortet, plan ihn als Versuch ein. Ein Gehäuse gibt es nicht.

1. Ohne Strom vier Kabel stecken, **nach dem Aufdruck, nicht nach der Farbe**. Falsch gepolt kann der Sensor kaputtgehen.

![Verdrahtung der Büro-Basis](bilder/verdrahtung/buero-basis.png)

| Sensor BME680 | ESP32-Entwicklerboard | LILYGO T7 V1.5, weißer Stecker |
|---|---|---|
| VCC oder VIN | 3V3 | 3V |
| GND | GND | GND |
| SCL oder SCK | GPIO 22 | 22 |
| SDA oder SDI | GPIO 21 | 21 |

2. [Firmware aufspielen](#firmware-aufspielen): Modul **Büro-Basis**, Board **ESP32-Entwicklerboard mit BME680** oder **LILYGO T7 V1.5**.
3. Im WLAN des Büros [einrichten](handbuch.md#einrichten-mit-dem-handy). Die Adresse ist <http://tafflyns-buero.local>.

**Es läuft, wenn** im Webinterface unter **Module**, **Büro** Messwerte stehen. Fehlen sie, zeigt dort die Karte **I²C-Suche**, was an den Kabeln los ist, siehe [Handbuch](handbuch.md#büro-basis-mit-ladeschale-und-luftsensor).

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

 PETG, 0,2 mm, 4 Wände, 15 % Füllung, ohne Stützen, so wie die Dateien liegen. Bei den Hörnern einen Rand (Brim) einschalten.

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

1. Board aussuchen: ESP32-S3 N16R8, MINI D1 ESP32, LILYGO T7, ein anderes ESP32-Board mit 4 MB, ESP32-C3 SuperMini oder den Nerdminer TV (NM-TV-154). Auf echter Hardware laufen bisher D1 mini und ESP32-S3.
2. Firmware aufspielen, ins WLAN bringen und koppeln: [Handbuch, Funkbrücke aufspielen und koppeln](handbuch.md#funkbrücke-aufspielen-und-koppeln).
3. An ein USB-Netzteil stecken, nicht an einen schwachen USB-Hub. Beim Einschalten braucht der Funk kurz viel Strom. Stell sie nicht hinter Metall.

**Es läuft, wenn** auf der Startseite von TafflynOS oben in der Leiste bei der Funkbrücke eine Zahl statt **fehlt** steht. Am ESP32-S3 leuchtet die LED dann grün.

# Module

## Poststelle (Heltec E290)

<img src="bilder/geraete/poststelle.png" width="88" align="right" alt="">

Ein **Modul** für die Basis, das Briefe der Tafflyns über LoRa zu Freunden bringt. Eine Basis brauchst du zusätzlich.

![Ansicht](bilder/poststelle/ansicht.png)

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

## Postamt

<img src="bilder/geraete/postamt.png" width="88" align="right" alt="">

Der Postkasten mit 1,14-Zoll-Display: Postfächer mit Gesichtern, Karten, Archiv und eine eigene Webseite. Er hängt dauerhaft am USB-Netzteil und braucht eine Basis. Teile: [Bestellliste](bestellliste.md#postamt).

> **Ungetestet.** Am PC und im Emulator geprüft, auf der echten Platine noch nicht. Ein Gehäuse gibt es noch nicht.

![Die Seiten am Display](bilder/postamt/display.png)

1. **Ohne Strom** nach dem Aufdruck verbinden:

![Verdrahtung des Postamts](bilder/verdrahtung/postamt.png)

| Display | MINI D1 ESP32 |
|---|---|
| GND | GND |
| VCC | **3.3V**. Nicht an VCC der Platine, dort liegen 5 V |
| SCL | IO18 |
| SDA | IO23 |
| RES | IO26 |
| DC | IO19 |
| CS | IO5 |
| BLK | IO22 |

2. Einen Taster zwischen IO21 und GND setzen, wenn du am Gerät blättern möchtest. Ohne geht alles über die Webseite.
3. [Firmware aufspielen](#firmware-aufspielen): Modul **Postkasten**, Board **Wemos ESP32 mit 1,14-Zoll-Display**.
4. An der Basis **Module suchen** drücken.

**Es läuft, wenn** das Display die Postfächer zeigt und <http://postamt.local> im Browser aufgeht. Das Passwort ist das der Basis. [Bedienung](handbuch.md#postkasten-und-postamt)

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

## Fahrmodul

<img src="bilder/geraete/fahrmodul.png" width="88" align="right" alt="">

Das Fahrgestell „Wanderkiesel“ für das [runde Gerät mit Gehäuse](#rundes-gerät-mit-gehäuse). Teile: [Bestellliste](bestellliste.md#fahrmodul-ausbaustufe).

> **Ungetestet.** Noch nie gedruckt und nie auf echter Hardware gefahren, nur am PC mit nachgebildeter Fahrphysik geprüft. Lass es am Anfang nie unbeaufsichtigt und nicht in der Nähe einer Treppe fahren.

| Fertig mit Tafflyn | Innen |
|---|---|
| ![Fahrmodul mit Tafflyn](bilder/fahrmodul/fahrmodul_schraeg.png) | ![Fahrmodul innen](bilder/fahrmodul/fahrmodul_innen.png) |

![Alle Teile](bilder/fahrmodul/fahrmodul_explosion.png)

### 1. Drucken

Dateien: [Ordner „fahrmodul“](../druck/fahrmodul). PETG, 0,2 mm, 3 bis 4 Wände, zusammen rund 150 g.

| Datei | Anzahl | Stützen |
|---|---|---|
| `testteil.stl` | 1, **zuerst drucken** | nein |
| `wanne.stl` | 1 | **ja, nur in den Radkästen** |
| `deckel.stl` | 1 | nein |
| `rad.stl` | 2 | nein |
| `kugelhalter.stl` | 2 | nein |
| `sensorhalter.stl` | 2 | nein |

Mit dem Testteil prüfen: Der Motor klickt mit leichtem Druck in den Kanal, das Rad geht straff auf die Welle, der Stift schnappt durch ein Loch der Platine.

### 2. Firmware aufspielen

[Firmware aufspielen](#firmware-aufspielen): Modul **Fahrmodul**, Board **Waveshare General Driver for Robots**. Noch ohne Akku.

### 3. Verdrahtung

![Verdrahtung des Fahrmoduls](bilder/verdrahtung/fahrmodul.png)

| Teil | Anschluss |
|---|---|
| Motor links | Stecker **A** (PH2.0, 6-polig) |
| Motor rechts | Stecker **B** (PH2.0, 6-polig) |
| PCF8574-Modul | Buchse **IIC**: VCC, GND, SDA, SCL. Alle Adress-Jumper auf GND (0x20) |
| Abgrund-Sensor links, D0 | PCF8574 **P0** |
| Abgrund-Sensor rechts, D0 | PCF8574 **P1** |
| Hindernis-Sensor links, OUT | PCF8574 **P2** |
| Hindernis-Sensor rechts, OUT | PCF8574 **P3** |
| VCC aller vier Sensoren | 40-Pin-Leiste, **3,3 V** (Pin 1 oder 17) |
| GND aller vier Sensoren | 40-Pin-Leiste, GND (Pin 6, 9, 14 oder 20) |

**Ohne PCF8574-Modul fährt es nicht:** Es sieht dann keinen Boden und bleibt aus Sicherheit stehen.

### 4. Zusammenbau

1. **Kugeln:** Je eine Kugel von oben in einen Kugelhalter legen. Halter von unten in die runden Löcher vorn und hinten drücken, bis die drei Finger einrasten.
2. **Abgrund-Sensoren:** TCRT5000 mit den Bauteilen nach unten in den Sensorhalter legen, Halter vorn links und rechts ins Bodenfenster stecken.
3. **Hindernis-Sensoren:** FC-51 von innen hinter die zwei Fenster vorn legen, LEDs nach außen. Einen eigenen Halter gibt es noch nicht, Deckel und Kabel halten sie.
4. **Motoren:** Kabel anstecken, dann von oben in die Kanäle drücken. Das Getriebe zeigt zum Radkasten, die Welle liegt im Schlitz.
5. **Akku:** Polarität am Aufdruck der Platine prüfen. Von vorn unter die Brücke schieben, bis die Nase einrastet. **Stecker noch nicht einstecken.**
6. **Platine:** Kabel nach der Tabelle anschließen, Platine auf die vier Stifte drücken. USB-C zeigt nach hinten. Das Kabel zum Laden und Aufspielen wird durch die längliche Öffnung hinten geschoben und innen eingesteckt.
7. **Räder:** O-Ring in die Nut spannen, Rad auf die Welle drücken, flache Seite der Bohrung auf die Abflachung.
8. **Akku einstecken**, Deckel auflegen und rundum eindrücken, bis die vier Zungen klicken.

### 5. Koppeln und erste Fahrt

1. An der Basis **Module suchen** drücken, sie gibt dem Fahrmodul das WLAN.
2. Fahrmodul aufbocken, damit die Räder frei drehen. Das Tafflyn von oben in den Sattel drücken, bis es klickt, Display nach vorn.
3. Fahrmodul einschalten und innerhalb von zwei Minuten **zweimal kurz oben auf das Tafflyn klopfen**.
4. **Es läuft, wenn** unter **Karte**, **Fahren & Wache** „verbunden“ mit der Akkuspannung steht.
5. Halte im Webinterface die Hand unter die Abgrund-Sensoren und wieder weg: Die Anzeige muss wechseln. Erst dann auf den Boden stellen.
6. Von selbst losfahren darf es erst, wenn du es am Tafflyn [erlaubst](handbuch.md#15-fahrmodul-und-hüter-ausbaustufe).

### 6. Öffnen

Akku-Schalter aus. Spatel des Öffners in eine Kerbe am Deckelrand stecken, die Zunge nach außen drücken und den Deckel dort anheben. Reihum wiederholen.

### Bekannte offene Punkte

- Die Maße der Motoren sind Normmaße, darum zuerst das Testteil.
- Die Lage von Schalter und USB-C an der Platine ist noch nicht an einer echten geprüft.

---

# Zubehör

## Nest-Sockel

Ein Sockel mit zwei Mulden für zwei runde Geräte im [Kiesel-Gehäuse](#rundes-gerät-mit-gehäuse): eine Station und ein Tafflyn. **Noch nie gedruckt.** Eine Firmware, die das runde Gerät zur Basis macht, gibt es noch nicht. Bis dahin ist der Sockel ein Ladeplatz für zwei Tafflyns.

![Nest](bilder/homestation/nest_schraeg.png)

1. [`nest_sockel.stl`](../druck/homestation/nest_sockel.stl) drucken: 176 × 108 × 15 mm, PETG oder PLA, 10 bis 15 % Füllung, ohne Stützen, flache Seite aufs Bett. Das Druckbett braucht mindestens 180 × 180 mm.
2. USB-Kabel in die Kanäle legen und nach hinten herausführen.
3. Geräte in die Mulden stellen und anstecken.
