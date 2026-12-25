# Bestellliste (pro Kreatur)

> Stand: 20.12.2026 · **Alles nur stecken, nichts löten, nichts schrauben.** 3D-Drucker und Filament sind vorhanden.
> Preise ändern sich, bitte beim Bestellen prüfen. Links sind Vorschläge, keine Werbung.

## Pflicht

| # | Teil | Wo bestellen | Preis (ca.) | Worauf achten |
|---|---|---|---|---|
| 1 | **Waveshare ESP32-S3-Touch-AMOLED-1.75** (Standard, SKU 31261) | [openelab.de](https://openelab.de/products/display-entwicklungsboard-466-46-qspi) → Variante „Ohne Gehäuse, ohne GPS“ · oder direkt bei [Waveshare](https://www.waveshare.com/esp32-s3-touch-amoled-1.75.htm?sku=31261) | 34,60 € (openelab) | **Nicht** die Variante 1.75**C** (Alu-Gehäuse) – unser Gehäuse ist für das Standard-Board |
| 2 | **Lautsprecher Waveshare „2030 Cavity Speaker Type B“** (8 Ω, 2 W, 20 × 30 × 6,8 mm, Stecker PH1.25 **2-polig**) | [Waveshare](https://www.waveshare.com/product/8ohm-2w-speaker-b.htm) (gleich mit dem Board bestellen) · oder [Eckstein](https://eckstein-shop.de/2030-cavity-speaker-8ohm-2w_1) | ~2 $ | **Type B** (2 Pins). Die Version ohne „B“ hat 4 Pins und passt nicht |
| 3 | **LiPo-Akku 3,7 V, 2000 mAh, Bauform 103450** (max. 50 × 34 × 10 mm) **mit 1,25-mm-Stecker (2-polig) und Schutzschaltung** | [Amazon.de – Seamuing 4er-Pack 2000 mAh, Micro-JST 1.25, für ESP32](https://www.amazon.de/Seamuing-Schutzplatine-Isolierband-1-25-Stecker-ESP32-Entwicklungsplatine/dp/B08TQSC5G9) · oder [eBay – 103450 2000 mAh JST 1,25 2-Pin](https://www.ebay.at/itm/124445060828) | ~15 € (4 Stück) | Maße auf der Produktseite prüfen (≤ 50 × 34 × 10 mm). **Polarität prüfen, siehe unten!** |
| 4 | **microSD 32 GB „High Endurance“** | [Berrybase – SanDisk High Endurance 32 GB](https://www.berrybase.de/en/sandisk-high-endurance-microsdhc-uhs-i-u3-memory-card-adapter-32gb) · [Alternate](https://www.alternate.de/SanDisk/High-Endurance-32-GB-microSDHC-Speicherkarte/html/product/1560222) | 26,90 € | Für Dauerschreiben gebaut (Gedächtnis) |
| 5 | USB-C-Kabel **mit Datenleitungen** | vorhanden? | – | Reine Ladekabel können nicht flashen |

**Summe pro Kreatur:** ca. 50 bis 65 €, je nach Speicherkarte (Akku im 4er-Pack günstiger, reicht für 4 Kreaturen – praktisch fürs Mesh!).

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

---

## Display-Basis (3,5 Zoll)

Basis mit großem Touch-Display, Lichtleiste und Notstrom-Akku. Stecken und klemmen, kein Löten. **Firmware und Gehäuse sind noch nicht am echten Gerät erprobt.**

> Preise vom 24.12.2026, bitte beim Bestellen prüfen.

| # | Teil | Wo bestellen | Preis (ca.) | Worauf achten |
|---|---|---|---|---|
| D1 | **Waveshare ESP32-S3-Touch-LCD-3.5** (SKU 30733) | [Berrybase](https://www.berrybase.de/en/waveshare-esp32-s3-3-5-zoll-lcd-touchscreen-wi-fi-bluetooth-5-kameraanschluss-240mhz) | 39,90 € | **Nicht** „3.5B“ (anderer Displaychip) und nicht „-C“ (mit Gehäuse). Ein kleiner Lautsprecher liegt bei |
| D2 | **LiPo-Akku 1160100, 3,7 V, 10.000 mAh, mit Schutzschaltung**, höchstens 100 × 60 × 12 mm, Stecker JST-PH 2,0 mm | [Berrybase](https://www.berrybase.de/en/soldered-li-ion-akku-lithium-polymer-1160100-3-7v-10000mah-mit-2-pin-jst-stecker) (23,95 €, zuletzt ausverkauft) · [Amazon](https://www.amazon.de/2P-PH-Anschluss-Wiederaufladbarer-Bluetooth-Lautsprecher-Wearables-Elektronikger%C3%A4te/dp/B0GDTPRDZK) (Preis nicht geprüft) | ~24 € | Schutzschaltung ist Pflicht. **Polarität prüfen**, siehe Bauanleitung |
| D3 | **Adapterkabel PH2.0 auf Molex PicoBlade 1,25 mm**, 2-polig, 50 mm | [Eckstein](https://eckstein-shop.de/?a=24088&lang=eng) | 0,99 € | Der Shop nennt weder Stecker/Buchse noch die Belegung, vor dem Einstecken prüfen |
| D4 | **LED-Streifen WS2812B, 5 V, 144 LEDs/m, 10 mm breit, IP30** (gebraucht werden 15 LEDs) | [BTF-Lighting bei Amazon](https://www.amazon.de/BTF-LIGHTING-WS2812B-adressierbare-Streifen-NichtWasserdicht/dp/B01CDTEGGO) (Preis nicht geprüft) · [leds-and-more](https://leds-and-more.de/Pixel-LED-Stripe-RGB-WS2812-100cm-144LEDs-5V-steuerbar-schwarz) | ~16 € | **mit angelötetem Anschlusskabel**, beim Händler prüfen. Keine Silikonhülle, sie passt nicht in den Träger |
| D5 | **USB-C-Netzteil 5 V, 3 A** | [Berrybase](https://www.berrybase.de/usb-c-netzteil-5v-3-0a-schwarz) | 11,90 € | Kunststoff am Stecker höchstens 15 × 10 mm |
| D6 | 3 × **WAGO 221-412** | [Berrybase](https://www.berrybase.de/wago-221-415-verbindungsklemme-5-fach/inhalt-einzeln) (Variante „2-fach“) | 1,20 € | verbinden Streifen und Platine |
| D7 | 3 × **Dupont-Kabel mit Stecker (male)**, 10 cm | [Berrybase, Stecker–Buchse](https://www.berrybase.de/40pin-jumper-dupont-kabel-male-female-trennbar/laenge-0-10-m) | 1,60 € | am besten AWG 22 bis 26 |
| D8 | 4 × Klebefuß Ø 10 mm | Baumarkt | ~2 € | |
| D9 | **microSD-Karte, mindestens 16 GB, empfohlen 32 GB (microSDHC)** | [Berrybase, Verbatim 32 GB](https://www.berrybase.de/en/verbatim-microsdhc-class-10-speicherkarte-32gb) · [Verbatim 16 GB](https://www.berrybase.de/en/verbatim-microsdhc-class-10-speicherkarte-16gb) (8,90 €) | 9,90 € | **Nur nötig,** wenn diese Basis auch das Archiv aufbewahrt. Sonst übernimmt das die [Speicherbasis](#speicherbasis). Karten bis 32 GB sind ab Werk in FAT32. Auf Wunsch dauerfest: [SanDisk High Endurance 32 GB](https://www.berrybase.de/en/sandisk-high-endurance-microsdhc-uhs-i-u3-memory-card-adapter-32gb), 26,90 € |

**Summe:** rund 98 € plus Versand, mit Speicherkarte rund 108 €.

**Zum Drucken:** rund 205 g PETG, davon etwa 10 g weiß oder transparent für Lichtscheibe und Lichtträger, alles ohne Stützen. Dateien: [Ordner „displaybasis“](../druck/displaybasis).

---

## Poststelle (Heltec E290)

Kleines Gerät mit E-Ink-Display und LoRa, für Post zwischen befreundeten Tafflyns über größere Entfernung. Stecken und klipsen, kein Löten. **Firmware und Gehäuse sind noch nicht am echten Gerät erprobt.**

> Preise vom 24.12.2026, bitte beim Bestellen prüfen.

| # | Teil | Wo bestellen | Preis (ca.) | Worauf achten |
|---|---|---|---|---|
| E1 | **Heltec Vision Master E290, HT-VME290-HF (868 MHz)** | [TinyTronics](https://www.tinytronics.nl/en/development-boards/microcontroller-boards/with-lora/heltec-vision-master-e290-esp32-s3-sx1262-lora-868mhz-with-2.9-inch-e-paper-display) · [OpenELAB](https://openelab.io/de/products/heltec-esp32s3-paper-2-9) (27,25 €, zuletzt ausverkauft) | 23,50 € | **HF** = 868 MHz. Nicht „LF“ und nicht die Fassung ohne LoRa. Eine einfache LoRa-Antenne und ein Akkukabel liegen bei |
| E2 | **LiPo-Akku 3,7 V, 3.000 mAh, Bauform 103665 oder 104060, mit Schutzschaltung**, höchstens 66 × 41 × 10,5 mm | [OpenELAB 103665](https://openelab.io/de/products/openelab-103665-3000mah-polymer-lithium-battery) (Stecker JST 2,0 mm, zuletzt ausverkauft) | ~18 € | OpenELAB nennt keine Schutzschaltung: vor dem Kauf nachfragen. **Ohne Schutzschaltung nicht kaufen.** Drohnen-Akkus („3C“) haben oft keine |
| E2b | statt E2: **LiPo 103450, 2.000 mAh** aus der Liste ganz oben | siehe Nr. 3 oben | – | passt direkt in die Buchse, läuft kürzer. Fach mit Schaumstoff auffüllen |
| E3 | **Adapterkabel PH2.0 auf 1,25 mm**, nur für E2 mit 2,0-mm-Stecker | wie D3 oben | 0,99 € | Polarität messen |
| E4 | **USB-C-Netzteil 5 V, mindestens 1 A** | vorhandenes oder wie D5 oben | bis 11,90 € | Kunststoff am Stecker höchstens 12 × 8 mm |
| E5 | 4 × Klebefuß Ø 10 mm | Baumarkt | ~2 € | |
| E6 | für mehr Reichweite: **Antenne 868 MHz, SMA-Stecker, mit Kippgelenk** | [Berrybase](https://www.berrybase.de/fr/lora-868-mhz-antenne-sma-stecker-3-dbi-omnidirektional-mit-kippgelenk-schwarz) | 19,90 € | SMA, **nicht RP-SMA** |
| E7 | zu E6: **Kabel U.FL/IPEX auf SMA-Einbaubuchse, 10 cm** | [Alternate, DeLOCK](https://www.alternate.de/DeLOCK/Antennenkabel-SMA-Buchse-zum-Einbau-MHF-Stecker-/html/product/1454909) | 4,79 € | IPEX der ersten Bauart (MHF I), nicht MHF 4 |

**Summe:** rund 45 € ohne Netzteil und große Antenne, mit beidem rund 81 €, plus Versand.

**Zum Drucken:** rund 118 g PETG, ohne Stützen. Dateien: [Ordner „poststelle“](../druck/poststelle).

### Andere Platine statt des E290

Dasselbe Gehäuse passt auch für Heltec V3, V4 und T190. **Akku, Adapterkabel, Netzteil, Klebefüße und Antenne (E2 bis E7) bleiben gleich**, nur E1 wird ersetzt. Alle in der Ausführung für **868 MHz** (bei Heltec „HF“ oder „863–928 MHz“).

| # | Teil statt E1 | Wo bestellen | Preis (ca.) | Worauf achten |
|---|---|---|---|---|
| E1a | **Heltec WiFi LoRa 32 V3** | [OpenELAB](https://openelab.io/de/products/heltec-wifi-lora-esp32-v3) (zuletzt ausverkauft) | 24,10 € | Stiftleisten **nicht** anlöten, sie passen nicht ins Gehäuse. Akkubuchse 1,25 mm |
| E1b | **Heltec WiFi LoRa 32 V4** mit OLED | [OpenELAB, Heltec](https://openelab.io/de/collections/heltec) | 23 bis 34 € | wie V3. **Zwei gleiche Buchsen: Akku und Solar**, siehe Bauanleitung |
| E1c | **Heltec Vision Master T190, HT-VMT190-HF** | [OpenELAB](https://openelab.io/de/products/heltec-esp32s3-sx1262-1-9) (zuletzt Vorbestellung) | 22,00 € | Farbdisplay 1,9 Zoll. Antenne und Akkustecker liegen laut Händler bei |

**Zum Drucken:** Front, Zwischenwand und Taste je Platine, der Rest wie beim E290, zusammen rund 116 g PETG.

Welche nehmen? Für ein Gerät im Regal das E290. Für den Postkasten das V3.

---

## Postkasten

Kleiner Briefkasten, der leuchtet, wenn ein Tafflyn oder ein Freund geschrieben hat. Stecken und klipsen, kein Löten. **Die Firmware ist gebaut, aber nicht am echten Gerät erprobt.**

> Preise vom 24.12.2026, bitte beim Bestellen prüfen.

**Ausführung 1: Leuchtbrief.** Für alle, die schon eine Poststelle oder openHop haben.

| # | Teil | Wo bestellen | Preis (ca.) | Worauf achten |
|---|---|---|---|---|
| P1 | **M5Stack AtomS3 Lite** | [Berrybase](https://www.berrybase.de/en/m5stack-atoms3-lite-esp32s3-dev-kit) (zuletzt nicht verfügbar) | 12,90 € | „S3 **Lite**“, nicht „AtomS3“ mit Display und nicht „Atom Lite“ |
| P2 | **USB-C-Kabel**, 1 m, und Netzteil 5 V ab 1 A | vorhanden? | ~8 € | Stecker höchstens 14 × 9 mm, er muss durch die Öffnung hinten |

**Ausführung 2: Postkasten und Poststelle in einem.**

| # | Teil | Wo bestellen | Preis (ca.) | Worauf achten |
|---|---|---|---|---|
| P3 | **Heltec V3** oder **V4** | E1a oder E1b oben | ~24 € | 868 MHz |
| P4 | **LiPo 103450, 3,7 V, 2.000 mAh, mit Schutzschaltung**, höchstens 34,5 × 51 × 10,5 mm | Nr. 3 ganz oben | – | Ohne Schutzschaltung nicht kaufen. Polarität messen |
| P5 | **Antenne 868 MHz und Kabel auf SMA** | E6 und E7 oben | 24,69 € | ohne Antenne nie einschalten |
| P6 | **USB-C-Kabel mit Winkelstecker** und Netzteil 5 V ab 1 A | Elektronikhandel | ~10 € | unter der Platine sind nur rund 28 mm Platz |

**Summe:** Ausführung 1 rund 21 €, Ausführung 2 rund 59 € plus Akku, jeweils plus Versand.

**Zum Drucken:** rund 100 g PETG, davon 5 g weiß oder transparent für den Leuchtbrief, ohne Stützen. Dateien: [Ordner „postkasten“](../druck/postkasten).

---

## Speicherbasis

Kleine Kiste mit Speicherkarte, die Briefe, Tagebuch und ältere Sicherungen aufbewahrt. Stecken und klipsen, kein Löten. **Firmware und Gehäuse sind noch nicht am echten Gerät erprobt.**

> Preise vom 24.12.2026, bitte beim Bestellen prüfen.

| # | Teil | Wo bestellen | Preis (ca.) | Worauf achten |
|---|---|---|---|---|
| S1 | **Waveshare ESP32-S3-ETH mit angelöteten Stiftleisten** (ESP32-S3-ETH-M, SKU 34882) | [OpenELAB](https://openelab.de/products/waveshare-esp32-s3-eth-entwicklungsboard) (Versandpause bis 6.1.) | 18,85 € | Variante **„mit vorgelöteten Stiftleisten“**, sonst müsstest du löten. Kamera und PoE-Modul brauchst du nicht |
| S2 | **microSD-Karte, mindestens 16 GB, empfohlen 32 GB (microSDHC)** | [Berrybase, Verbatim 32 GB](https://www.berrybase.de/en/verbatim-microsdhc-class-10-speicherkarte-32gb) | 9,90 € | Karten bis 32 GB sind ab Werk in FAT32. Auf Wunsch dauerfest: [SanDisk High Endurance 32 GB](https://www.berrybase.de/en/sandisk-high-endurance-microsdhc-uhs-i-u3-memory-card-adapter-32gb), 26,90 € |
| S3 | **USB-C-Kabel** und Netzteil 5 V ab 1 A | vorhanden? | ~8 € | Kunststoff am Stecker höchstens 12 × 7 mm |
| S4 | 8 × **Dupont-Kabel Buchse auf Buchse**, 10 cm, nur mit Display | Elektronikhandel | ~2 € | für Displays mit Stiftleiste |
| S5 | Netzwerkkabel | nur auf Wunsch | – | die Speicherbasis kann auch WLAN |

**Summe:** rund 39 € plus Versand. Ein kleines TFT mit SPI passt dazu, ist aber nicht nötig und nicht eingerechnet.

**Zum Drucken:** rund 140 g PETG, ohne Stützen. Dateien: [Ordner „speicherbasis“](../druck/speicherbasis).

---

## T-Deck Plus als Tafflyn mit LoRa

**Noch nicht bestellen**, es gibt keine Firmware dafür.

| # | Teil | Wo bestellen | Preis (ca.) | Worauf achten |
|---|---|---|---|---|
| T1 | **LilyGO T-Deck Plus, 868 MHz** | [LilyGO](https://lilygo.cc/products/t-deck-plus) (868 MHz zuletzt ausverkauft) | 70,99 $ | Gehäuse, Tastatur, Akku 2.000 mAh und GPS sind drin. Aus China kommen Zoll und Einfuhrumsatzsteuer dazu |
