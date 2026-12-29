0.5.69
**Funk und Leistung auf allen Einplatinenrechnern**

- **Zero 2 W:** Ältere Baujahre haben einen anderen Funkchip und bekommen jetzt ihre eigene Firmware für WLAN und Bluetooth, wie in Raspberry Pi OS.
- **WLAN:** Die Leitung zum Funkchip läuft am Raspberry Pi bis zum 4, am Banana Pi M2 Zero und am Orange Pi Zero 2 mit doppeltem Tempo. Bis zum Raspberry Pi 4 und am Banana Pi prüft TafflynOS sie beim Start und schaltet bei Fehlern zurück.
- **Raspberry Pi 5:** Ein Lüfter am eigenen Anschluss läuft nach Temperatur, unter 50 Grad steht er still.
- **Banana Pi und Orange Pi:** Der Prozessortakt folgt der Last genauer. Der Orange Pi braucht weniger Spannung.
- **Orange Pi Zero 2:** Der Funkchip startet sich nach einem Hänger selbst neu, und die Funkbrücke lässt sich auch hier suchen und einrichten.

Geprüft am PC, an echten Geräten noch nicht.
