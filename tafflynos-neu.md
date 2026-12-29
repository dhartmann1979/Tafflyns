0.5.64
**Rundes Badge über das eigene Bluetooth des Rechners**

- **Badges ohne Funkbrücke:** Raspberry Pi und Banana Pi M2 Zero sprechen das runde Badge jetzt mit ihrem eigenen Bluetooth an. Über die Funkbrücke kam nie eine Antwort zurück, daher „Das Badge antwortet nicht“. Leg das Badge neben den Rechner, sein Bildschirm muss leuchten.
- **Beim ersten Mal** holt TafflynOS noch eine kleine Datei für den Bluetooth-Chip aus dem Internet. Das dauert nach dem Update ein paar Minuten.
- **Orange Pi Zero 2:** TafflynOS läuft jetzt ohne Linux darunter. Auf einer echten Platine ist das noch nicht geprüft. Startet die neue Fassung nach dem Update nicht oder findet sie kein Netz, soll die vorherige von selbst zurückkommen. WLAN und Bluetooth fehlen dort noch, es braucht ein Netzwerkkabel, und Badges kann er noch nicht ansprechen.
- **Funkbrücke mit rundem Display:** Ihr Programm ist ohne Bluetooth kleiner, es braucht dafür niemand mehr.
- **Weiches Blinzeln:** Auf den Seiten von TafflynOS schließen die Tafflyns ihre Augen jetzt sanft.

Am Raspberry Pi 4 und älter endet das Protokoll an den Stiften 14 und 15, sobald Bluetooth angeht. Das in der Weboberfläche läuft weiter.

Geprüft am PC mit nachgebautem Funkchip, Badge und Orange Pi, noch nicht mit echten Geräten.
