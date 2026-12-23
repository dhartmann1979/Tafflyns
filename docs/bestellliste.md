# Bestellliste (pro Kreatur)

> Stand: 20.12.2026 · **Alles nur stecken, nichts löten, nichts schrauben.** 3D-Drucker und Filament sind vorhanden.
> Preise ändern sich, bitte beim Bestellen prüfen. Links sind Vorschläge, keine Werbung.

## Pflicht

| # | Teil | Wo bestellen | Preis (ca.) | Worauf achten |
|---|---|---|---|---|
| 1 | **Waveshare ESP32-S3-Touch-AMOLED-1.75** (Standard, SKU 31261) | [openelab.de](https://openelab.de/products/display-entwicklungsboard-466-46-qspi) → Variante „Ohne Gehäuse, ohne GPS“ · oder direkt bei [Waveshare](https://www.waveshare.com/esp32-s3-touch-amoled-1.75.htm?sku=31261) | 34,60 € (openelab) | **Nicht** die Variante 1.75**C** (Alu-Gehäuse) – unser Gehäuse ist für das Standard-Board |
| 2 | **Lautsprecher Waveshare „2030 Cavity Speaker Type B“** (8 Ω, 2 W, 20 × 30 × 6,8 mm, Stecker PH1.25 **2-polig**) | [Waveshare](https://www.waveshare.com/product/8ohm-2w-speaker-b.htm) (gleich mit dem Board bestellen) · oder [Eckstein](https://eckstein-shop.de/2030-cavity-speaker-8ohm-2w_1) | ~2 $ | **Type B** (2 Pins). Die Version ohne „B“ hat 4 Pins und passt nicht |
| 3 | **LiPo-Akku 3,7 V, 2000 mAh, Bauform 103450** (max. 50 × 34 × 10 mm) **mit 1,25-mm-Stecker (2-polig) und Schutzschaltung** | [Amazon.de – Seamuing 4er-Pack 2000 mAh, Micro-JST 1.25, für ESP32](https://www.amazon.de/Seamuing-Schutzplatine-Isolierband-1-25-Stecker-ESP32-Entwicklungsplatine/dp/B08TQSC5G9) · oder [eBay – 103450 2000 mAh JST 1,25 2-Pin](https://www.ebay.at/itm/124445060828) | ~15 € (4 Stück) | Maße auf der Produktseite prüfen (≤ 50 × 34 × 10 mm). **Polarität prüfen, siehe unten!** |
| 4 | **microSD 32 GB „High Endurance“** | [Berrybase – SanDisk High Endurance 32 GB](https://www.berrybase.de/en/sandisk-high-endurance-microsdhc-uhs-i-u3-memory-card-adapter-32gb) · [Alternate](https://www.alternate.de/SanDisk/High-Endurance-32-GB-microSDHC-Speicherkarte/html/product/1560222) | ~10 € | Für Dauerschreiben gebaut (Gedächtnis) |
| 5 | USB-C-Kabel **mit Datenleitungen** | vorhanden? | – | Reine Ladekabel können nicht flashen |

**Summe pro Kreatur:** ca. 50 € (Akku im 4er-Pack günstiger, reicht für 4 Kreaturen – praktisch fürs Mesh!).

## Zum Drucken (vorhanden)

| Material | Menge | Teile |
|---|---|---|
| **PETG** (empfohlen) oder PLA | ca. 35 g | Front, Rückschale, Taster, Werkzeug, Aufsätze |
| 2. Farbe (optional) | ca. 5 g | Aufsätze, Taster |

PETG wird empfohlen, weil die **Rastnasen und Rasthaken federn müssen**. PLA geht auch, kann bei oft öffnen aber brechen.

## ⚠️ Akku-Polarität prüfen (wichtig!)

Bei 1,25-mm-Akkus gibt es beide Steckerbelegungen. Ein falsch herum gepolter Akku kann das Board zerstören.

1. Board umdrehen (Rückseite). Oben stehen die zwei Buchsen **SPK** und **BAT**.
2. Neben der BAT-Buchse ist **„+“** und **„−“** aufgedruckt.
3. Akku-Stecker davor halten (nicht einstecken): Das **rote Kabel muss auf der „+“-Seite** liegen.
4. Passt es nicht: **nicht einstecken!** Die Kontakte lassen sich ohne Löten tauschen (mit einer Nadel die kleinen Plastiknasen am Stecker anheben, Kontakte herausziehen, vertauscht wieder einschieben) – oder einen anderen Akku nehmen.

## Optional (später)

| Teil | Wofür | Hinweis |
|---|---|---|
| Waveshare-Variante **-G** (mit GPS) statt Standard | Karte auch draußen | +12 €, mehr Stromverbrauch |
| Zweites/drittes Board | Mesh testen (Kreaturen treffen sich) | Das Mesh macht erst ab 2 Geräten Spaß |

---

## HomeStation

Die HomeStation (Basis) hängt dauerhaft am USB-Netzteil. Sie spricht mit den Tafflyns nur über ESP-NOW und steht mit ihrem Webinterface im Heim-WLAN.

**Heute lauffähig:** ein **ESP32-S3-Entwicklerboard N16R8** (16 MB Flash, 8 MB PSRAM, zwei USB-C-Buchsen, WS2812-LED), dazu ein USB-Kabel mit Datenleitungen und ein Netzteil. Mehr brauchst du nicht.

**Später, mit rundem Display:** Die folgende Liste gehört zum Konzept „Nest“. Dafür gibt es noch **keine Firmware**, also noch nicht bestellen.

| # | Teil | Wo bestellen | Preis (ca.) | Worauf achten |
|---|---|---|---|---|
| H1 | **Waveshare ESP32-S3-Touch-AMOLED-1.75** (Standard, SKU 31261) | wie Teil 1 oben | 34,60 € | gleiches Board wie die Kreatur, damit beide dieselbe Firmware-Basis haben |
| H2 | **microSD 64 GB „High Endurance“** | [Berrybase](https://www.berrybase.de/) / [Alternate](https://www.alternate.de/) – SanDisk High Endurance 64 GB | ~14 € | Platz für Backups aller Kreaturen + Update-Dateien |
| H3 | **USB-Netzteil 5 V, mind. 2 A, 2 Anschlüsse** (USB-C oder USB-A) | Elektronikhandel / vorhanden? | ~12 € | 2 Anschlüsse: Station + Kreatur laden gleichzeitig im Nest |
| H4 | 2 × **USB-C-Kabel** (je ca. 1 m, eines **mit Daten**) | vorhanden? | ~8 € | Das Datenkabel braucht man für die Companion-App am PC |
| H5 | Lautsprecher Type B (wie Teil 2) | optional | ~2 $ | Nur wenn die Station Töne machen soll |

**Kein Akku nötig.** Summe HomeStation: ca. 60–70 €.

**Zum Drucken (Station):** Front + Rückschale wie bei der Kreatur, dazu `aufsatz_antenne.stl` und der **Nest-Sockel** `nest_sockel.stl` (176 × 108 × 15 mm, ca. 70–90 g PETG oder PLA, 10–15 % Füllung; passt auf ein Druckbett ab 180 × 180 mm). Der Sockel hält Station und Kreatur, die Kabel laufen in Kanälen nach hinten.

---

## Fahrmodul (Ausbaustufe)

Das Fahrgestell „Wanderkiesel“, in das dein Tafflyn eingeklipst wird. Alles steckbar, kein Löten.

| # | Teil | Wo bestellen | Preis (ca.) | Worauf achten |
|---|---|---|---|---|
| F1 | **Waveshare General Driver for Robots** (SKU 23730) | [Waveshare](https://www.waveshare.com/product/robotics/drivers-sensors/general-driver-for-robots.htm) | 28 $ | ESP32-Board mit Motortreiber, IMU und Strommessung, Akku-Eingang 7–13 V (XH2.54) |
| F2 | **2 × N20-Motor 12 V mit Encoder, 200 U/min** (DCGM-N20-12V-EN-200RPM, SKU 26377) | [Waveshare](https://www.waveshare.com/product/robotics/motors-servos/dcgm-n20-12v-en-200rpm.htm) · [Wiki](https://waveshare.com/wiki/DCGM-N20-12V-EN-200RPM) | 2 × 7 $ | **Kabel zum Board (PH2.0 6-polig) bei Waveshare mitbestellen bzw. nachfragen**, die Produktseite nennt keins |
| F3 | **Li-Ion-Akku 2S 7,4 V, ca. 2600 mAh, mit BMS und XH2.54-Stecker** | [eBay – 7,4 V 2600 mAh mit XH 2,54](https://www.ebay.de/itm/295969238462) | ~15 € | Maße ≤ 72 × 39 × 21 mm. Am besten **mit USB-Ladekabel (8,4 V, XH2.54)** im Set. **Polarität am Board-Aufdruck prüfen!** |
| F4 | 2 × **TCRT5000-Modul** (Linien-/Abgrund-Sensor, mit Stiftleiste) | [Amazon-Suche „TCRT5000 Modul“](https://www.amazon.de/s?k=TCRT5000+Modul) | ~5 € (5er) | Stiftleiste muss schon angelötet sein (fast immer so) |
| F5 | 2 × **FC-51 IR-Hindernissensor** (mit Stiftleiste) | [Amazon-Suche „FC-51 Hindernis Sensor“](https://www.amazon.de/s?k=FC-51+IR+Hindernis+Sensor) | ~5 € (5er) | wie F4 |
| F6 | **Dupont-Kabel Buchse–Buchse**, 10–20 cm | [Amazon-Suche](https://www.amazon.de/s?k=dupont+kabel+buchse+buchse+20cm) | ~4 € | verbinden Sensoren mit dem PCF8574-Modul und der 40-Pin-Leiste (Strom) |
| F6b | **PCF8574 IO-Erweiterung** (I2C, mit Stiftleisten) | [Waveshare PCF8574 IO Expansion Board](https://www.waveshare.com/pcf8574-io-expansion-board.htm) | ~4 € | **Pflicht:** daran hängen die vier Sensoren, Adresse 0x20 |
| F7 | 2 × **Stahlkugel Ø 16 mm** (oder Glasmurmel 16 mm) | [Amazon-Suche „Stahlkugel 16 mm“](https://www.amazon.de/s?k=stahlkugel+16mm) | ~3 € | Kugelrollen vorne/hinten |
| F8 | 2 × **O-Ring 44 × 3 mm, NBR** | [Amazon-Suche „O-Ring 44x3“](https://www.amazon.de/s?k=o-ring+44x3+nbr) | ~3 € | Reifen; 45 × 3 geht auch |
| F9 | optional: **VL53L1X ToF-Sensor mit STEMMA QT** + **STEMMA-QT-Kabel mit Buchsen** | [Adafruit VL53L1X](https://www.adafruit.com/product/3967) · [Kabel](https://www.adafruit.com/product/4397) | ~20 € | bessere Karte, kein Muss |

**Summe Fahrmodul:** ca. 70–80 € (ohne optionalen ToF-Sensor).

**Zum Drucken:** `wanne.stl` (PETG, Stützen nur in den Radkästen), `deckel.stl` (PETG, Sattel nach oben, ohne Stützen), 2 × `rad.stl`, 2 × `kugelhalter.stl`, 2 × `sensorhalter.stl`. Zuerst `testteil.stl` drucken: prüft Motorkanal, Radnabe und Board-Stift. Zusammen ca. 150 g Filament. Dateien: [Ordner „fahrmodul“](../druck/fahrmodul).
