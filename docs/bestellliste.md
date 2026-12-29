# Bestellliste

> Alles, was du für die Geräte aus der [Bauanleitung](bauanleitung.md) brauchst. Preise ändern sich, das Datum steht über jeder Liste. Die Links sind Vorschläge, keine Werbung.

**Erst lesen, dann bestellen:** Mehrere Geräte liefen noch nie auf echter Hardware, und keines der Gehäuse wurde bisher gedruckt. Was schon läuft, steht in der Spalte „Stand“. Bestell bei allem anderen höchstens die Teile für ein Gerät.

## Überblick

| | Gerät | Aufgabe | Ungefähr | Stand |
|---|---|---|---|---|
| <img src="bilder/geraete/t-embed.png" width="40" alt=""> | [T-Embed CC1101](#t-embed-cc1101) | Tafflyn | 58 bis 72 € | **läuft** |
| <img src="bilder/geraete/t-deck.png" width="40" alt=""> | [T-Deck Plus](#t-deck-und-t-deck-plus) | Tafflyn mit Tastatur | 120 € | **läuft** |
| <img src="bilder/geraete/rundes-geraet.png" width="40" alt=""> | [Rundes Gerät mit Gehäuse](#rundes-gerät-mit-gehäuse) | Tafflyn | 50 bis 65 € | ungetestet |
|  | [Sprachstation](#sprachstation) | Tafflyn mit Ohren und Stimme | Board und rund 25 € | ungetestet |
| <img src="bilder/geraete/basis.png" width="40" alt=""> | [Einfache Basis](#einfache-basis) | Basis | Board, Kabel und Netzteil | **läuft** |
|  | [Mini-Basis mit Display und Sprache](#mini-basis-mit-display-und-sprache) | Basis mit Gesicht, Ohren und Stimme | einfache Basis und Zubehör | ungetestet |
| <img src="bilder/geraete/display-basis.png" width="40" alt=""> | [Display-Basis](#display-basis-35-zoll) | Basis mit Touch und Akku | 98 € | ungetestet |
| <img src="bilder/marke/tafflynos-icon.png" width="40" alt=""> | [TafflynOS mit Funkbrücke](#tafflynos-mit-funkbrücke) | Basis auf dem Raspberry Pi | wechselt | **läuft** auf dem Pi 4 |
|  | [Brücke mit rundem Auge](#brücke-mit-rundem-auge) | Funkbrücke mit rundem Display, Licht und Stimme | nicht geprüft | ungetestet |
| <img src="bilder/geraete/poststelle.png" width="40" alt=""> | [Poststelle](#poststelle-heltec-e290) | Modul: Briefe über LoRa | 45 bis 81 € | als Modul ungetestet |
| <img src="bilder/geraete/postkasten.png" width="40" alt=""> | [Postkasten](#postkasten) | Modul: leuchtet bei Post | 21 oder 59 € | ungetestet |
| <img src="bilder/geraete/speicherbasis.png" width="40" alt=""> | [Speicherbasis](#speicherbasis) | Modul: Lager auf microSD | 39 € | ungetestet |

**Der einfachste Anfang:** ein T-Embed und eine einfache Basis. Zum Ausprobieren ohne alles reicht die [Tafflyns-App](handbuch.md#14-tafflyns-app-ausprobieren-ohne-hardware).

**Für jedes Board** brauchst du ein USB-Kabel **mit Datenleitungen**. Reine Ladekabel können keine Firmware aufspielen.

---

# Tafflyns

## T-Embed CC1101

<img src="bilder/geraete/t-embed.png" width="88" align="right" alt="">

> Preis vom 26.12.2026.

| Teil | Wo bestellen | Preis (ca.) | Worauf achten |
|---|---|---|---|
| **LilyGO T-Embed CC1101** | [OpenELAB](https://openelab.io/de/products/lilygo-t-embed-cc1101) (zuletzt ausverkauft) | 57,96 €, sonst 72,45 € | Die Fassung **mit CC1101** und ESP32-S3. Gehäuse, Akku und Drehrad sind dran |

## T-Deck und T-Deck Plus

<img src="bilder/geraete/t-deck.png" width="88" align="right" alt="">

> Preise vom 26.12.2026.

| Teil | Wo bestellen | Preis (ca.) | Worauf achten |
|---|---|---|---|
| **LilyGO T-Deck Plus, 868 MHz** | [Berrybase](https://www.berrybase.de/lilygo-t-deck-plus-esp32-s3-sx1262-lora-868-mhz-meshtastic-meshcore-gps-2-8-lcd-2000-mah) · [LilyGO](https://lilygo.cc/products/t-deck-plus) (70,99 $, dazu Zoll und Einfuhrumsatzsteuer) | 119,90 € | Gehäuse, Tastatur, Akku 2.000 mAh und GPS sind dran. LoRa und GPS nutzt dein Tafflyn noch nicht |

## Tafflyn ohne Display

<img src="bilder/geraete/ohne-display.png" width="88" align="right" alt="">

Dasselbe Board wie bei der [einfachen Basis](#einfache-basis), N16R8 oder N8R8.

## Sprachstation

> Preise und Lieferbarkeit vom 28.12.2026.

| Teil | Wo bestellen | Preis (ca.) | Worauf achten |
|---|---|---|---|
| ESP32-S3-Entwicklerboard | wie bei der [einfachen Basis](#einfache-basis) | | N16R8 oder N8R8, nicht N8 oder N16 |
| Mikrofon **INMP441** | [Roboter-Bausatz, 5 Stück](https://www.roboter-bausatz.de/p/5x-inmp441-mikrofonmodul-i2s-mems-mikrofon-24-bit-fuer-esp32) · einzeln bei [Makeroo](https://makeroo.de/products/inmp441-mems-mikrofon-modul-i2s-omnidirektional-digital-fur-esp32-arduino-raspberry-pi) (zuletzt ausverkauft) | 13,94 € für 5, einzeln 2,49 € | Stiftleiste liegt oft nur lose dabei |
| Verstärker **MAX98357A** | [Roboter-Bausatz](https://www.roboter-bausatz.de/p/max98357a-i2s-verstaerker) | 3,55 € | Stiftleiste liegt oft nur lose dabei |
| Lautsprecher, 4 oder 8 Ohm, 2 bis 3 W | [BerryBase, 3 W mit Gehäuse](https://www.berrybase.de/en/mono-cabinet-speaker-3w-4-ohm) (zuletzt ausverkauft) | 5,50 € | jeder andere mit diesen Werten geht auch |
| Steckbrett und Kabel | | | rund 15 Kabel |

## Sprach-Brücke

Board, Mikrofon, Verstärker und Lautsprecher wie bei der [Sprachstation](#sprachstation), aber nur mit **N16R8**, zwei USB-C-Buchsen und angelöteten Stiftleisten. Ins Gehäuse passt der flache Lautsprecher **Waveshare 2030 Typ B** (20 × 30 × 6,8 mm, Link bei der [Brücke mit rundem Auge](#brücke-mit-rundem-auge)) oder ein runder mit 40 mm Durchmesser und höchstens 20 mm Höhe. Dazu:

| Teil | Worauf achten |
|---|---|
| Display 1,14 Zoll, 135 × 240, ST7789V, 8 Anschlüsse | Platine ZJY_114_IPS_LCD_8P, rund 31 × 28 mm |
| LED-Streifen WS2812, 5 V, 5 mm breit, 166 LEDs je Meter | gebraucht werden 8 LEDs, ohne Silikonhülle |
| Widerstand 330 Ohm | in die Datenleitung des Streifens |
| 5-V-Netzteil mit Kabel, höchstens 6 mm dick | nur für den Streifen, 1 A genügt |

## Brücke mit rundem Auge

> Links vom 29.12.2026 aus der Suche bei Amazon.de. **Preis, Lieferbarkeit, Prime und Maße sind nicht geprüft**, sieh vor dem Kauf selbst nach.

Für den [Kopf mit rundem Display](bauanleitung.md#brücke-mit-rundem-auge). Alles ungetestet.

| Teil | Wo bestellen | Worauf achten |
|---|---|---|
| Board **ESP32-C6-LCD-1.28** | [Amazon, diymore](https://www.amazon.de/dp/B0HL847ZVY) | **ohne** Metallgehäuse und mit 14-poligem Kabel (SH1.0). Ob das Kabel beiliegt, steht im Angebot |
| Lautsprecher **Waveshare 2030 Typ B**, 8 Ohm, 2 W | [Amazon](https://www.amazon.de/Waveshare-Speaker-2W-Compact-Connector/dp/B0D9B7LQHK) | 20 × 30 × 6,8 mm. Den Stecker schneidest du ab |
| Mikrofon **INMP441** | [Amazon, 3 Stück](https://www.amazon.de/dp/B09G4RNT3G) | runde Platine, 14 mm |
| Verstärker **MAX98357A** | [Amazon, 3 Stück](https://www.amazon.de/AZDelivery-I2S-Class-Amplifier-Breakout/dp/B09PL8XKPX) | höchstens 21 × 21 mm |
| LED-Streifen **WS2812**, 5 V, 5 mm breit, 160 oder 166 LEDs je Meter | [Amazon, 1 m](https://www.amazon.de/dp/B0G1T5MJTF) | gebraucht werden 17 LEDs, rund 11 cm. Ohne Silikonhülle |
| USB-C-Buchse auf Platine, 6-polig | [Amazon, 10 Stück](https://www.amazon.de/dp/B0H49CC9PY) | mit Pull-down-Widerständen, mit D+ und D−, höchstens 15 mm breit |
| USB-C-Winkelstecker mit 4 offenen Adern | [Amazon, 2 Stück](https://www.amazon.de/dp/B0D8KL1V4Y) | 90 Grad, **mit Datenadern**. Steht höchstens 12 mm über die Buchse hinaus |
| Taster 6 × 6 × 4,3 mm | [Amazon](https://www.amazon.de/Momentary-Touch-Button-Switches-6x6x4-3mm/dp/B0D6G43ZGC) | genau 4,3 mm hoch |
| Widerstand 330 Ohm | | in die Datenleitung des LED-Rings |
| USB-C-Netzteil, 5 V, mindestens 1 A | | versorgt alles |

Dazu dünne Litze, Schaumstoffklebeband, ein Kabelbinder und PETG in Lila, Creme, Gold, Weiß und einer dunklen Farbe.

## Rundes Gerät mit Gehäuse

<img src="bilder/geraete/rundes-geraet.png" width="88" align="right" alt="">

> Preise vom 20.12.2026. Alles nur stecken, nichts löten, nichts schrauben.

| # | Teil | Wo bestellen | Preis (ca.) | Worauf achten |
|---|---|---|---|---|
| 1 | **Waveshare ESP32-S3-Touch-AMOLED-1.75** (Standard, SKU 31261) | [openelab.de](https://openelab.de/products/display-entwicklungsboard-466-46-qspi) → Variante „Ohne Gehäuse, ohne GPS“ · oder direkt bei [Waveshare](https://www.waveshare.com/esp32-s3-touch-amoled-1.75.htm?sku=31261) | 34,60 € (openelab) | **Nicht** die Variante 1.75**C** (Alu-Gehäuse) – unser Gehäuse ist für das Standard-Board |
| 2 | **Lautsprecher Waveshare „2030 Cavity Speaker Type B“** (8 Ω, 2 W, 20 × 30 × 6,8 mm, Stecker PH1.25 **2-polig**) | [Waveshare](https://www.waveshare.com/product/8ohm-2w-speaker-b.htm) (gleich mit dem Board bestellen) · oder [Eckstein](https://eckstein-shop.de/2030-cavity-speaker-8ohm-2w_1) | ~2 $ | **Type B** (2 Pins). Die Version ohne „B“ hat 4 Pins und passt nicht |
| 3 | **LiPo-Akku 3,7 V, 2000 mAh, Bauform 103450** (max. 50 × 34 × 10 mm) **mit 1,25-mm-Stecker (2-polig) und Schutzschaltung** | [Amazon.de – Seamuing 4er-Pack 2000 mAh, Micro-JST 1.25, für ESP32](https://www.amazon.de/Seamuing-Schutzplatine-Isolierband-1-25-Stecker-ESP32-Entwicklungsplatine/dp/B08TQSC5G9) · oder [eBay – 103450 2000 mAh JST 1,25 2-Pin](https://www.ebay.at/itm/124445060828) | ~15 € (4 Stück) | Maße auf der Produktseite prüfen (≤ 50 × 34 × 10 mm). **Polarität prüfen, siehe unten!** |
| 4 | **microSD 32 GB „High Endurance“** | [Berrybase – SanDisk High Endurance 32 GB](https://www.berrybase.de/en/sandisk-high-endurance-microsdhc-uhs-i-u3-memory-card-adapter-32gb) · [Alternate](https://www.alternate.de/SanDisk/High-Endurance-32-GB-microSDHC-Speicherkarte/html/product/1560222) | 26,90 € | Für Dauerschreiben gebaut (Gedächtnis) |
| 5 | USB-C-Kabel **mit Datenleitungen** | vorhanden? | – | Reine Ladekabel können nicht flashen |

**Summe:** 50 bis 65 €, je nach Speicherkarte. Das Akku-Paket reicht für vier Geräte.

### Zum Drucken

Rund 35 g PETG für Front, Rückschale, Taster, Werkzeug und Aufsätze, auf Wunsch 5 g in einer zweiten Farbe. PLA geht auch, die Rasthaken brechen aber leichter. Dateien: [Ordner „gehaeuse“](../druck/gehaeuse).

### Akku-Polarität prüfen (wichtig!)

Bei 1,25-mm-Akkus gibt es beide Steckerbelegungen. Ein falsch herum gepolter Akku kann das Board zerstören.

Das gilt für jedes Gerät mit Akku, hier am Beispiel des runden Boards:

1. Board umdrehen (Rückseite). Oben stehen die zwei Buchsen **SPK** und **BAT**.
2. Neben der BAT-Buchse ist **„+“** und **„−“** aufgedruckt.
3. Akku-Stecker davor halten (nicht einstecken): Das **rote Kabel muss auf der „+“-Seite** liegen.
4. Passt es nicht: **nicht einstecken!** Die Kontakte lassen sich ohne Löten tauschen (mit einer Nadel die kleinen Plastiknasen am Stecker anheben, Kontakte herausziehen, vertauscht wieder einschieben) oder einen anderen Akku nehmen.

---

# Basen

<a id="homestation"></a>

## Einfache Basis

<img src="bilder/geraete/basis.png" width="88" align="right" alt="">

| Teil | Wo bestellen | Preis (ca.) | Worauf achten |
|---|---|---|---|
| **ESP32-S3-DevKitC-1 N16R8** oder ein baugleiches Board | [TinyTronics](https://www.tinytronics.nl/en/development-boards/microcontroller-boards/with-wi-fi/espressif-esp32-s3-devkitc-1-n16r8-16mb-flash-8mb-psram) | im Shop prüfen | **N16R8**: 16 MB Flash und 8 MB PSRAM. Kleinere Fassungen reichen nicht |
| **USB-Netzteil 5 V, ab 1 A** | vorhanden? | – | Die Basis läuft dauernd |

Hast du schon ein ESP32-Entwicklerboard oder einen MINI D1 ESP32 mit 4 MB, geht auch das als Basis, mit [weniger Funktionen](bauanleitung.md#einfache-basis). Neu kaufen würden wir es dafür nicht.

Kein Akku, kein Löten, kein Gehäuse nötig.

## Mini-Basis mit Display und Sprache

Zur [einfachen Basis](#einfache-basis) mit **N16R8** kommt dazu, was du davon möchtest. Mikrofon, Verstärker und Lautsprecher sind dieselben wie bei der [Sprachstation](#sprachstation), dort stehen Händler und Preise.

| Teil | Worauf achten |
|---|---|
| Mikrofon **INMP441** | nur für Sprachbefehle, dazu brauchst du TafflynOS |
| Verstärker **MAX98357A** und Lautsprecher, 4 oder 8 Ohm, 2 bis 3 W | für Klänge, Stundengong und Antworten |
| Display 1,14 Zoll, 135 × 240, ST7789V, 8 Anschlüsse | SPI, für 3,3 Volt |
| LED-Streifen WS2812, 5 V | höchstens 8 LEDs |
| Widerstand 330 Ohm | in die Datenleitung des Streifens |
| 5-V-Netzteil, 1 A | nur für den Streifen |

Soll alles ins [gedruckte Gehäuse](bauanleitung.md#kopf-auf-dem-haus), nimm den flachen Lautsprecher mit 20 × 30 × 6,8 mm oder einen runden mit 40 mm Durchmesser und höchstens 20 mm Höhe. Es gibt Platz für acht LEDs auf 5 mm breitem Streifen mit 166 LEDs je Meter.

## Display-Basis (3,5 Zoll)

<img src="bilder/geraete/display-basis.png" width="88" align="right" alt="">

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
| D8 | entfällt, die Füße sind gedruckt und werden gesteckt | – | – | |
| D9 | **microSD-Karte, mindestens 16 GB, empfohlen 32 GB (microSDHC)** | [Berrybase, Verbatim 32 GB](https://www.berrybase.de/en/verbatim-microsdhc-class-10-speicherkarte-32gb) · [Verbatim 16 GB](https://www.berrybase.de/en/verbatim-microsdhc-class-10-speicherkarte-16gb) (8,90 €) | 9,90 € | **Noch nicht nötig,** die Firmware nutzt den Kartenleser noch nicht. Das Archiv übernimmt die [Speicherbasis](#speicherbasis). Karten bis 32 GB sind ab Werk in FAT32. Auf Wunsch dauerfest: [SanDisk High Endurance 32 GB](https://www.berrybase.de/en/sandisk-high-endurance-microsdhc-uhs-i-u3-memory-card-adapter-32gb), 26,90 € |

**Summe:** rund 98 € plus Versand, mit Speicherkarte rund 108 €.

**Zum Drucken:** rund 205 g PETG, davon etwa 10 g weiß oder transparent für Lichtscheibe und Lichtträger, alles ohne Stützen. Dateien: [Ordner „displaybasis“](../druck/displaybasis).

## TafflynOS mit Funkbrücke

<img src="bilder/marke/tafflynos-icon.png" width="88" align="right" alt="">

Vieles davon liegt vielleicht schon in der Schublade. Feste Preise stehen hier nicht, sie wechseln je nach Modell stark.

| Teil | Worauf achten |
|---|---|
| **Raspberry Pi** Zero W, Zero 2 W, 3A+, 3B, 3B+, 4B oder 5 | Beim Zero unbedingt mit **W**. Auf echter Hardware läuft bisher der Pi 4. Der Pi 5 braucht einen Kühlkörper |
| **Netzteil für genau dieses Modell** | Ein zu schwaches bremst den Pi |
| **microSD-Karte** | Für eigene Musik eine größere |
| **Board für die Funkbrücke** | ein [ESP32-S3-Board](#einfache-basis), es läuft auf echter Hardware. Oder das runde Display ESP32-C6-LCD-1.28, noch ungetestet. |
| **USB-Netzteil 5 V, ab 1 A** | für die Funkbrücke |
| auf Wunsch: Netzwerkkabel | bei Modellen mit Buchse der einfachste Weg ins Heimnetz |

So geht es weiter: [Handbuch, Kapitel 22](handbuch.md#22-tafflynos-die-basis-auf-dem-raspberry-pi).

---

# Module

## Poststelle (Heltec E290)

<img src="bilder/geraete/poststelle.png" width="88" align="right" alt="">

> **Nur noch für vorhandene Geräte:** Die Mini-Basis nimmt seit Tafflyns 1.24.0 keine Poststelle mehr an. Für Briefe trägst du dort einen [MQTT-Server](handbuch.md#tafflynmesh-über-mqtt) ein. Das Heltec läuft im selben Gehäuse als [TafflynMesh-Modem](handbuch.md#funkland-auf-dem-raspberry-pi) an TafflynOS.

Modul für die Basis mit E-Ink-Display und LoRa, für Post zwischen befreundeten Tafflyns über größere Entfernung. Stecken und klipsen, kein Löten. **Das Gehäuse wurde noch nie gedruckt, und über echtes LoRa ging noch kein Brief.**

> Preise vom 24.12.2026, bitte beim Bestellen prüfen.

| # | Teil | Wo bestellen | Preis (ca.) | Worauf achten |
|---|---|---|---|---|
| E1 | **Heltec Vision Master E290, HT-VME290-HF (868 MHz)** | [TinyTronics](https://www.tinytronics.nl/en/development-boards/microcontroller-boards/with-lora/heltec-vision-master-e290-esp32-s3-sx1262-lora-868mhz-with-2.9-inch-e-paper-display) · [OpenELAB](https://openelab.io/de/products/heltec-esp32s3-paper-2-9) (27,25 €, zuletzt ausverkauft) | 23,50 € | **HF** = 868 MHz. Nicht „LF“ und nicht die Fassung ohne LoRa. Eine einfache LoRa-Antenne und ein Akkukabel liegen bei |
| E2 | **LiPo-Akku 3,7 V, 3.000 mAh, Bauform 103665 oder 104060, mit Schutzschaltung**, höchstens 66 × 41 × 10,5 mm | [OpenELAB 103665](https://openelab.io/de/products/openelab-103665-3000mah-polymer-lithium-battery) (Stecker JST 2,0 mm, zuletzt ausverkauft) | ~18 € | OpenELAB nennt keine Schutzschaltung: vor dem Kauf nachfragen. **Ohne Schutzschaltung nicht kaufen.** Drohnen-Akkus („3C“) haben oft keine |
| E2b | statt E2: **LiPo 103450, 2.000 mAh** | Nr. 3 beim [runden Gerät](#rundes-gerät-mit-gehäuse) | – | passt direkt in die Buchse, läuft kürzer. Fach mit Schaumstoff auffüllen |
| E3 | **Adapterkabel PH2.0 auf 1,25 mm**, nur für E2 mit 2,0-mm-Stecker | wie D3 bei der [Display-Basis](#display-basis-35-zoll) | 0,99 € | Polarität messen |
| E4 | **USB-C-Netzteil 5 V, mindestens 1 A** | vorhandenes oder wie D5 dort | bis 11,90 € | Kunststoff am Stecker höchstens 12 × 8 mm |
| E5 | entfällt, die Füße sind gedruckt und werden gesteckt | – | – | |
| E6 | für mehr Reichweite: **Antenne 868 MHz, SMA-Stecker, mit Kippgelenk** | [Berrybase](https://www.berrybase.de/fr/lora-868-mhz-antenne-sma-stecker-3-dbi-omnidirektional-mit-kippgelenk-schwarz) | 19,90 € | SMA, **nicht RP-SMA** |
| E7 | zu E6: **Kabel U.FL/IPEX auf SMA-Einbaubuchse, 10 cm** | [Alternate, DeLOCK](https://www.alternate.de/DeLOCK/Antennenkabel-SMA-Buchse-zum-Einbau-MHF-Stecker-/html/product/1454909) | 4,79 € | IPEX der ersten Bauart (MHF I), nicht MHF 4 |

**Summe:** rund 45 € ohne Netzteil und große Antenne, mit beidem rund 81 €, plus Versand.

**Zum Drucken:** rund 118 g PETG, ohne Stützen. Dateien: [Ordner „poststelle“](../druck/poststelle).

### Andere Platine statt des E290

Dasselbe Gehäuse passt auch für Heltec V3, V4 und T190. **Akku, Adapterkabel, Netzteil und Antenne (E2 bis E7) bleiben gleich**, nur E1 wird ersetzt. Alle in der Ausführung für **868 MHz** (bei Heltec „HF“ oder „863–928 MHz“).

| # | Teil statt E1 | Wo bestellen | Preis (ca.) | Worauf achten |
|---|---|---|---|---|
| E1a | **Heltec WiFi LoRa 32 V3** | [OpenELAB](https://openelab.io/de/products/heltec-wifi-lora-esp32-v3) (zuletzt ausverkauft) | 24,10 € | Stiftleisten **nicht** anlöten, sie passen nicht ins Gehäuse. Akkubuchse 1,25 mm |
| E1b | **Heltec WiFi LoRa 32 V4** mit OLED | [OpenELAB, Heltec](https://openelab.io/de/collections/heltec) | 23 bis 34 € | wie V3. **Zwei gleiche Buchsen: Akku und Solar**, siehe Bauanleitung |
| E1c | **Heltec Vision Master T190, HT-VMT190-HF** | [OpenELAB](https://openelab.io/de/products/heltec-esp32s3-sx1262-1-9) (zuletzt Vorbestellung) | 22,00 € | Farbdisplay 1,9 Zoll. Antenne und Akkustecker liegen laut Händler bei |

**Zum Drucken:** Front, Zwischenwand und Taste je Platine, der Rest wie beim E290, zusammen rund 116 g PETG.

Welche nehmen? Für ein Gerät im Regal das E290. Für den Postkasten das V3.

## Postkasten

<img src="bilder/geraete/postkasten.png" width="88" align="right" alt="">

Kleiner Briefkasten, der leuchtet, wenn ein Tafflyn oder ein Freund geschrieben hat. Stecken und klipsen, kein Löten. **Die Firmware ist gebaut, aber nicht am echten Gerät erprobt.**

> Preise vom 24.12.2026, bitte beim Bestellen prüfen.

**Ausführung 1: Leuchtbrief.** Leuchtet, wenn an der Basis ein Brief ungelesen ist.

| # | Teil | Wo bestellen | Preis (ca.) | Worauf achten |
|---|---|---|---|---|
| P1 | **M5Stack AtomS3 Lite** | [Berrybase](https://www.berrybase.de/en/m5stack-atoms3-lite-esp32s3-dev-kit) (zuletzt nicht verfügbar) | 12,90 € | „S3 **Lite**“, nicht „AtomS3“ mit Display und nicht „Atom Lite“ |
| P2 | **USB-C-Kabel**, 1 m, und Netzteil 5 V ab 1 A | vorhanden? | ~8 € | Stecker höchstens 14 × 9 mm, er muss durch die Öffnung hinten |

**Ausführung 2: Postkasten und Poststelle in einem.**

| # | Teil | Wo bestellen | Preis (ca.) | Worauf achten |
|---|---|---|---|---|
| P3 | **Heltec V3** oder **V4** | E1a oder E1b oben | ~24 € | 868 MHz |
| P4 | **LiPo 103450, 3,7 V, 2.000 mAh, mit Schutzschaltung**, höchstens 34,5 × 51 × 10,5 mm | Nr. 3 beim [runden Gerät](#rundes-gerät-mit-gehäuse) | – | Ohne Schutzschaltung nicht kaufen. Polarität messen |
| P5 | **Antenne 868 MHz und Kabel auf SMA** | E6 und E7 oben | 24,69 € | ohne Antenne nie einschalten |
| P6 | **USB-C-Kabel mit Winkelstecker** und Netzteil 5 V ab 1 A | Elektronikhandel | ~10 € | unter der Platine sind nur rund 28 mm Platz |

**Summe:** Ausführung 1 rund 21 €, Ausführung 2 rund 59 € plus Akku, jeweils plus Versand.

**Zum Drucken:** rund 100 g PETG, davon 5 g weiß oder transparent für den Leuchtbrief, ohne Stützen. Dateien: [Ordner „postkasten“](../druck/postkasten).

## Speicherbasis

<img src="bilder/geraete/speicherbasis.png" width="88" align="right" alt="">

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

# Zubehör

## Nest-Sockel

Hält zwei runde Geräte im Kiesel-Gehäuse, die Kabel laufen in Kanälen nach hinten. Nur drucken: `nest_sockel.stl`, 176 × 108 × 15 mm, rund 70 bis 90 g PETG oder PLA, 10 bis 15 % Füllung, Druckbett ab 180 × 180 mm. Dateien: [Ordner „homestation“](../druck/homestation). Dazu ein USB-Netzteil mit zwei Anschlüssen und zwei USB-C-Kabel.
