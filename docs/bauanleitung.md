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
