**Funkbrücke fest am Kabel**

- **Sechs Leitungen statt WLAN:** Das runde ESP32-C6 kann jetzt direkt an der Stiftleiste sitzen, am Raspberry Pi (Zero W bis 5), Banana Pi M2 Zero und Orange Pi Zero 2. Es verbindet sich von selbst, ohne Zahlenvergleich. Fällt das Kabel aus, geht es ohne Unterbrechung über das WLAN weiter.
- **Neues Board ohne PC einrichten:** Hängt ein leeres ESP32-C6 am Kabel, spielt TafflynOS ihm auf Knopfdruck die Firmware der Funkbrücke auf.
- **Updates von der SD-Karte:** Am Kabel holt sich die Brücke neue Firmware für sich und die Tafflyns zuerst aus dem Archiv von TafflynOS, erst danach aus dem Internet.
- **Rettung:** Startet die Brücke gar nicht mehr, setzt TafflynOS sie zurück und spielt notfalls ihre Firmware neu auf. WLAN und Kopplung bleiben.
- Verkabelung und Schritte stehen im Handbuch unter „Funkbrücke fest am Kabel“. Wer seine Brücke im WLAN lässt, muss nichts ändern.
- **Raspberry Pi 4:** Der Funkchip fürs Bluetooth wird jetzt so eingeschaltet wie unter Linux, damit Badges gefunden werden.

Geprüft am PC mit nachgebautem ESP32-C6, an echter Hardware noch nicht.
