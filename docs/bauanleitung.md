# Tafflyns · Bauanleitung (Klips-Version v0.2)

> **Nur stecken und klipsen – kein Löten, keine Schrauben.** Öffnen nur mit dem gedruckten Werkzeug.
> Status: Entwurf, noch nicht mit einem echten Board probegebaut. Deshalb zuerst den **Testring** drucken (Schritt 2).

![Explosionsansicht](bilder/gehaeuse/explosion.png)

## Teile

- Elektronik: siehe [Bestellliste](bestellliste.md) (Board, Lautsprecher 2030 Type B, Akku 103450 mit 1,25-mm-Stecker, microSD)
- Druckteile: Ordner [„gehaeuse“](../druck/gehaeuse)

| Datei | Material | Ausrichtung | Stützen | Zeit (ca.) |
|---|---|---|---|---|
| `testring.stl` | PETG | wie exportiert | nein | 25 min |
| `front.stl` | PETG, Farbe 1 | Display-Seite aufs Bett (so exportiert) | nein | 1,5 h |
| `rueck.stl` | PETG, Farbe 2 | Öffnung nach oben (so exportiert) | **ja: Baumstützen nur vom Bett**, Brim | 3 h |
| `taster.stl` | PETG | stehend, Bund unten | nein | 5 min |
| `werkzeug.stl` | PETG/PLA | flach | nein | 15 min |
| `aufsatz_*.stl` | PLA, Akzentfarbe | Zapfen nach unten | Horn: evtl. | je 5 min |
| `aufsaetze/aufsatz_CODE.stl` | PLA/PETG, Akzentfarbe, 0,12–0,16 mm Schicht | Zapfen nach unten (so exportiert) | nein (Spirale: evtl. Stütze in der Schnecke) | 10–20 min |

Beispiel-Aufsätze für alle 12 Grundformen liegen im Unterordner `aufsaetze`.

Einstellungen: 0,2 mm Schicht, **4 Wände** (Rastnasen!), 20 % Füllung, Düse 0,4 mm.

## 1. Board testen

Board per USB-C an den PC – die Werks-Demo muss laufen. microSD-Karte einstecken (der Steckplatz ist am Rand des Boards; nach dem Einbau nicht mehr erreichbar).

## 2. Passungstest mit dem Testring

Der Testring ist der vordere Teil der Frontschale mit Board-Halter, Rastnasen, USB-C- und PWR-Öffnung.

1. Board von hinten (Display voran) in den Ring drücken → die 3 Rastnasen müssen hörbar hinter das Glas schnappen.
2. Prüfen: Sitzt das Board ohne Wackeln? Ist die **USB-C-Buchse mittig** in der Öffnung? Liegt die **PWR-Taste** hinter dem Loch oben rechts?
3. Board mit der Spatel-Seite des Werkzeugs wieder lösen (Rastnasen nach außen drücken).

## 3. Zusammenbau

1. **Taster-Stößel** von innen in das Loch oben rechts der Frontschale stecken (Bund innen).
2. **Board** von hinten in die Frontschale drücken, bis die 3 Rastnasen klicken. USB-C zeigt nach links (Blick auf das Display).
3. **Lautsprecher** in den Rahmen in der Rückschale drücken (Klemmnasen halten ihn), Schallöffnung zur Rückwand.
4. **Akku** in das Akkufach legen.
5. **Polarität prüfen** (Abschnitt „Akku-Polarität prüfen“ in der [Bestellliste](bestellliste.md)), dann **Akku an BAT** und **Lautsprecher an SPK** stecken (oben auf der Board-Rückseite).
6. Kabel ordentlich in die Zwischenräume legen.
7. **Rückschale oben einhängen:** die Zunge oben schräg in die Tasche der Frontschale schieben.
8. **Unten zuklappen**, bis die 2 Rasthaken in der Standfläche einrasten (klick).
9. Aufsätze oben einstecken – passend zur Entwicklungsstufe.

## 4. Öffnen

1. Kreatur auf den Rücken legen, Standfläche zeigt zu dir.
2. **Gabel des Werkzeugs** mit beiden Stiften in die 2 Schlitze der Standfläche drücken.
3. Gedrückt halten und die Rückschale **unten** vorsichtig abziehen.
4. Rückschale nach unten wegschwenken, oben aushängen.
5. Board lösen: mit der **Spatel-Seite** nacheinander die 3 Rastnasen im Ring nach außen drücken.

![Werkzeug](bilder/gehaeuse/werkzeug.png)

## Bekannte offene Punkte

- USB-C-Tiefe und PWR-Tasten-Lage stammen aus der Waveshare-Zeichnung, die Tiefe ist geschätzt → **Testring zuerst**.
- Mikrofone sitzen auf der Board-Rückseite; die 2 × 3 kleinen Löcher links sind ihre Schallöffnungen.
- Die Rastnasen sind für PETG ausgelegt (Dehnung ~1 %). Bei PLA vorsichtig öffnen.

---

# Display-Basis (3,5 Zoll)

Teile: [Bestellliste](bestellliste.md#display-basis-35-zoll). Werkzeug: Schere, Abisolierzange, Multimeter.

> **Noch nicht nachgebaut.** Das Gehäuse ist am PC konstruiert und auf Überschneidungen geprüft, aber noch nicht gedruckt. Die Firmware ist gebaut, lief aber noch auf keiner echten Platine. Wer jetzt schon baut, druckt zuerst den Testrahmen.

![Alle Teile](bilder/displaybasis/explosion.png)

## Sicherheit beim Akku

Der Akku speichert 37 Wh. Falsch behandelt kann er brennen.

- Nur einen Akku **mit Schutzschaltung** nehmen. Einen verbeulten, aufgeblähten oder riechenden Akku nicht einbauen, sondern zur Sammelstelle bringen.
- Nicht knicken, nicht bohren, nichts Spitzes in seine Nähe. Er muss **ohne Druck** ins Fach passen.
- Rot und Schwarz dürfen sich nie berühren. Nur ein Kabel zugleich anfassen, nie beide zusammen abschneiden.
- **Den Akku erst anschließen, wenn die passende Firmware auf der Platine ist.** Sie stellt Ladestrom und Ladeschluss am Laderegler ein und meldet das über USB. Fehlt die Meldung, bleibt der Akku ab. Bis dahin nur mit Netzteil betreiben.
- Das erste Laden beaufsichtigen, auf fester, nicht brennbarer Unterlage. Wird er mehr als handwarm: Netzteil ziehen, Akku abstecken, nach draußen bringen.
- Nicht in die Sonne, nicht auf die Heizung, nicht ans Bett stellen.
- Alle paar Monate nachsehen. Steht die Rückschale ab, bläht sich der Akku auf: nicht weiter benutzen.
- Lass den Aufbau vor dem Dauerbetrieb von jemandem prüfen, der sich mit LiPo-Akkus auskennt.

## 1. Drucken

1. **Testrahmen** drucken. Platine von hinten einlegen: Das Glas muss ohne Kraft hineinpassen, der USB-C-Stecker durch die Öffnung rechts ganz einrasten, und die Tasten PWR und BOOT müssen unter den Löchern liegen.
2. Passt etwas nicht, die Maße im Modell ändern, bevor die großen Teile gedruckt werden.
3. Die übrigen Teile drucken, PETG, 0,2 mm, ohne Stützen. `taste.stl` zweimal. Lichtscheibe und Lichtträger weiß oder transparent.

## 2. Platine testen

Platine allein per USB-C anschließen, noch **ohne Akku**. Das Display muss angehen. Den Lautsprecher in die Buchse **SPK** stecken und mit etwas Klebeband hinten auf der Platine befestigen.

## 3. Lichtleiste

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

## 4. Front bestücken

![Front von innen](bilder/displaybasis/front_innen.png)

1. Front mit dem Gesicht nach unten auf ein weiches Tuch legen.
2. Beide Tasten von innen in die Löcher oben stecken.
3. Lichtscheibe einlegen, darauf den Lichtträger mit den LEDs nach unten.
4. Platine einlegen, Tasten der Platine zu den gedruckten Tasten, USB-C zur großen Öffnung.
5. Die drei Dupont-Stecker nach der Tabelle einstecken.

## 5. Akku prüfen und einlegen

1. Mit dem Multimeter am Akkustecker messen: 3,0 bis 4,2 V. Notieren, welcher Kontakt Plus ist.
2. Adapter anstecken, am 1,25-mm-Ende noch einmal messen. **Plus muss auf der Seite „+“ der Buchse BAT liegen.** Liegt es falsch, nicht einstecken: anderen Adapter nehmen. Platinen mit Aufdruck „Rev2.0“ haben zwar einen Verpolschutz mit Warn-LED, darauf aber nicht verlassen.
3. Akku in die Rückschale zwischen die Rippen legen, Kabel zur Seite mit der Lücke. Er darf nicht klemmen.

![Zwischenwand auf der Rückschale](bilder/displaybasis/zwischenwand.png)

## 6. Schließen

1. Zwischenwand mit den Säulen nach unten in die Front legen. Vier Säulen stehen auf den Messinghülsen der Platine, zwei auf dem Lichtträger. Das Akkukabel geht durch die Aussparung an der Seite.
2. Akku in **BAT** einstecken. Kein Kabel darf auf einer Säule oder am Rand liegen.
3. Rückschale oben mit den zwei Zungen schräg einhängen, dann unten zudrücken, bis es zweimal klickt. Geht es schwer, wieder öffnen und nach einem eingeklemmten Kabel suchen, nicht pressen.
4. Klebefüße in die Mulden unter dem Fuß kleben, Gehäuse in den Fuß stellen.
5. Netzteil rechts einstecken. Ohne Netzteil schaltet die Taste **PWR** (die rechte) ein.

## 7. Öffnen

Netzteil abziehen, Gehäuse aus dem Fuß heben. Die zwei Zapfen des Werkzeugs in die Fenster an der Unterseite drücken und dabei die Rückschale unten abziehen. Dann **zuerst den Akku ausstecken**.

---

# Poststelle (Heltec E290)

![Ansicht](bilder/poststelle/ansicht.png)

> Entwurf vom 24.12.2026, **noch nicht gedruckt oder gebaut**. Die Firmware ist fertig gebaut, aber auf keiner echten Platine geprüft. Teile: [Bestellliste](bestellliste.md#poststelle-heltec-e290).

**Für den Akku gelten die Hinweise der Display-Basis weiter oben**, mit einem Unterschied: Diese Platine lädt den Akku auch ohne unsere Firmware, sobald USB-C steckt. Sie misst seine Temperatur nicht. Das erste Laden deshalb beaufsichtigen. Lass den Aufbau vor dem Dauerbetrieb von jemandem prüfen, der sich mit LiPo-Akkus auskennt.

## 1. Drucken und anprobieren

1. Zuerst nur `front.stl` drucken. Platine mit dem Display nach unten einlegen, **ohne auf das Glas zu drücken**. Sie muss leicht hineingleiten, der USB-Stecker ganz einrasten, und die Tasten BOOT und USER (Aufdruck „21“) müssen unter den zwei großen Löchern liegen.
2. Passt es, die übrigen Teile drucken: PETG, 0,2 mm, ohne Stützen.

## 2. Antenne

1. **Vor dem ersten Einschalten** die LoRa-Antenne auf die kleine runde Buchse am **Metallkästchen** der Platine drücken, gerade von oben. Die zweite, gleiche Buchse neben USB-C ist für WLAN und bleibt frei.
2. Mit großer Antenne: Einbaubuchse von innen durch das Loch der Rückschale stecken, Zahnscheibe und Mutter außen mit den Fingern festziehen, Antenne aufschrauben und hochklappen.
3. Mit der beiliegenden Antenne: Sie bleibt im Fach links neben dem Akku. Sie darf den Akku nicht berühren oder drücken.

## 3. Akku

1. Mit dem Multimeter am Stecker messen: 3,0 bis 4,2 V. **Plus muss auf der Seite „+“ der Buchse liegen.** Sonst nicht einstecken.
2. Akku rechts in die Rückschale legen, Kabel nach links zum Antennenloch. Er darf nicht klemmen. Einen kleineren Akku mit etwas Schaumstoff gegen Verrutschen sichern.

![Akkufach](bilder/poststelle/akkufach.png)

## 4. Schließen

1. Beide Tasten von innen in die großen Löcher stecken, Platine einlegen.
2. Akku- und Antennenkabel durch die Öffnung der Zwischenwand führen. Zwischenwand mit den vier Säulen auf die Ecken der Platine setzen.
3. Antenne und Akku einstecken. Kein Kabel darf unter einer Säule oder am Rand liegen.
4. Rückschale an der Seite mit den Tasten schräg einhängen, gegenüber zudrücken, bis es zweimal klickt. Nicht pressen.
5. Klebefüße unter `fuss_hochkant` kleben. Gehäuse **hochkant** hineinstellen: USB-C nach oben, Tasten rechts.
6. USB-C von oben einstecken, das Kabel locker nach hinten führen. Antenne nach oben klappen.

Rechts liegt oben BOOT, darunter USER, darunter RST hinter dem Nadelloch (Büroklammer). **Nichts darüber abstellen, was tropfen kann:** USB-Buchse und Lüftung zeigen nach oben.

## 5. Öffnen

USB-C abziehen, Gehäuse aus dem Fuß heben. Beide Zapfen des Werkzeugs in die zwei Fenster gegenüber den Tasten drücken und dabei die Rückschale dort abziehen. **Zuerst den Akku ausstecken**, dann erst die Antenne.

## 6. Mit Heltec V3, V4 oder T190

![V3 und T190](bilder/poststelle/varianten.png)

Rückschale, Werkzeug und Akkufach sind dieselben. Diese Platinen stehen **quer** in `fuss.stl` statt hochkant in `fuss_hochkant.stl`, USB-C links, Tasten oben, Rasthaken unten. Statt `front.stl`, `zwischenwand.stl` und `taste.stl` druckst du:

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

---

# Postkasten

![Postkasten](bilder/postkasten/leuchtbrief.png)

> Entwurf vom 24.12.2026, **noch nicht gedruckt oder gebaut**. Die Firmware ist gebaut, aber auf keiner echten Platine geprüft. Teile: [Bestellliste](bestellliste.md#postkasten).

## 1. Drucken

PETG, 0,2 mm, ohne Stützen. Alle Teile liegen schon richtig.

| Ausführung | Teile |
|---|---|
| **Leuchtbrief** | `kasten`, `front_leuchtbrief`, `leuchtbrief` (weiß oder transparent), `einsatz_atoms3`, `sockel` |
| **mit Poststelle** | `kasten_antenne`, `front_poststelle`, `fronttaste`, `einsatz_v3` oder `einsatz_v4`, `sockel` |

Drucke Front und Einsatz zuerst und probiere die Elektronik an.

## 2. Leuchtbrief

![Schnitt](bilder/postkasten/leuchtbrief_schnitt.png)

1. AtomS3 Lite mit der Taste nach vorn in die Schale des Einsatzes legen, USB-C nach unten.
2. USB-C-Kabel von hinten durch die Öffnung des Kastens und unten durch den Ausschnitt des Einsatzes führen, dann einstecken.
3. Einsatz in den Kasten schieben, bis er auf den Leisten aufliegt.
4. Leuchtbrief von hinten in die Front legen. Front gerade aufdrücken, bis es links und rechts klickt.
5. Vor dem Zusammenbau die Firmware `postkasten-atoms3` aufspielen und koppeln: Beim ersten Start blinkt der Postkasten blau, dann im Webinterface der Basis **Modul hinzufügen** wählen. Der Brief muss sich leicht drücken lassen. Sitzt er stramm auf der Taste, `reach` im Modell um 0,3 mm kürzen.
6. In den Sockel stellen.

## 3. Mit Poststelle

![Schnitt](bilder/postkasten/mit_v3_schnitt.png)

**Für den Akku gelten die Hinweise der Display-Basis und der Poststelle weiter oben.** Lass den Aufbau vor dem Dauerbetrieb von jemandem prüfen, der sich mit LiPo-Akkus auskennt.

1. Antennenbuchse von innen durch das Loch oben in der Rückwand stecken, Mutter außen mit den Fingern festziehen, Antenne aufschrauben.
2. Akku messen (Plus auf der Seite „+“) und zwischen die zwei Leisten an der Rückwand legen, Kabel nach unten. Er darf nicht klemmen. Mit etwas Schaumstoff sichern.
3. Einsatz einschieben. Antennenkabel oben, Akkukabel und USB-Kabel unten durch die Ausschnitte führen.
4. Taste in die Front stecken, Platine mit dem Display nach vorn und USB-C nach unten in den Rahmen legen.
5. **Zuerst die Antenne**, dann den Akku einstecken. Beim V4 ist die Akkubuchse von hinten gesehen die **rechte**, die linke ist für Solar. Aufdruck vergleichen.
6. USB-C-Winkelstecker einstecken. Front aufdrücken, bis es links und rechts klickt. Kein Kabel darf unter einer Säule liegen.

## 4. Öffnen

Netzteil abziehen, Kasten aus dem Sockel heben. Mit einem Holz- oder Kunststoffstab durch die Fenster links und rechts die Haken leicht nach innen drücken und die Front an der Kerbe unten abziehen. Kein Metall benutzen, innen liegt der Akku. **Zuerst den Akku ausstecken.**

---

# microSD in der Display-Basis

Nur nötig, wenn diese Basis auch das Archiv aufbewahren soll. Sonst übernimmt das die [Speicherbasis](#speicherbasis).

1. Karte **vor** dem Schließen einstecken: Der Kartenleser ist das Metallkästchen in der Ecke gegenüber von USB-C, auf der Seite der Tasten. Kontakte zur Platine, Einschub vom Rand her.
2. Beim Anprobieren mit `testrahmen.stl` die Karte schon einstecken. Zwischen Platinenrand und Glaskante sind rechnerisch rund 4 mm Platz.
3. Neue Karten bis 32 GB sind fertig eingerichtet. Größere vorher am PC mit FAT32 formatieren.
4. Karte nie im Betrieb herausziehen. Nach dem Einbau kommst du nur über das geöffnete Gehäuse heran.

---

# Speicherbasis

Kiste auf einer Palette mit Speicherkarte. Teile: [Bestellliste](bestellliste.md#speicherbasis).

> **Entwurf.** Am PC geprüft, noch nicht gedruckt. Die Firmware ist gebaut, lief aber noch auf keiner echten Platine.

![Speicherbasis](bilder/speicherbasis/ansicht.png)

## 1. Drucken

PETG, 0,2 mm, ohne Stützen, so wie die Dateien liegen. **Zuerst nur `einsatz.stl`** und die Platine anprobieren, dann `kiste.stl`, `palette.stl` und eine Front:

- `front_ohne_display.stl` passt immer.
- `front_muster.stl` mit 2 × `querleiste.stl` passt **nur**, wenn die Platine deines Displays 86 × 50 mm groß ist. Für jedes andere wird die Front angepasst: Miss Breite und Höhe der Platine, die Bildfläche und ihren Abstand zu den Rändern.

## 2. Platine einsetzen

1. Netzteil ist nicht angeschlossen. microSD-Karte einstecken, bis sie sitzt.
2. Platine mit der Netzwerkbuchse **nach unten** halten, die Stifte zeigen nach oben.
3. Das Ende mit der Karte schräg unter die zwei festen Haken schieben, dann das andere Ende herunterdrücken, bis beide Haken an der Seite einrasten. Nur am Platinenrand drücken.
4. Einsatz von vorn in die Kiste schieben: links unter die Leiste, rechts hinten unter die kleine Nase. Die Buchsen zeigen zur Öffnung rechts.

![Innen](bilder/speicherbasis/innen.png)

## 3. Display anschließen (wenn vorhanden)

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

## 4. Schließen

Kabel nach oben in den freien Raum legen, nichts einklemmen. Front gerade ansetzen und drücken, bis die vier Haken einrasten. Kiste auf die Palette stellen, dann USB-C anschließen.

## 5. Karte wechseln

Netzteil und Netzwerkkabel abziehen. Haken durch die Fenster oben und unten leicht nach innen drücken, Front an der Kerbe oben abziehen. Die Karte steckt links am Ende der Platine und lässt sich dort zur Seite herausziehen. **Nie im Betrieb herausziehen.**
