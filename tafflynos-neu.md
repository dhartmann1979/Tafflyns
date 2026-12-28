0.5.44
**Neu**

- **Ältere NAS:** Musik und Kino lesen jetzt auch von einer NAS, die nur SMB 1 kann. SMB 2 und 3 gehen immer vor, und im Fenster „NAS“ steht, wenn SMB 1 benutzt wird. Geprüft gegen einen Samba-Server, der nur SMB 1 spricht, noch nicht mit einer echten alten NAS.

**Behoben**

- **Absturz beim Funk-Update:** TafflynOS konnte abstürzen, während ein Tafflyn sein Update per Funk lud, gemeldet am Raspberry Pi Zero W. Der WLAN-Treiber verträgt jetzt vollen Funk, wartet nicht mehr endlos auf den Funkchip und erholt sich nach Fehlern. Antwortet der Funkchip zwei Minuten lang nicht, startet TafflynOS neu.

Der WLAN-Treiber ist am PC mit einem nachgebauten Funkchip geprüft, noch nicht an einem echten Raspberry Pi Zero W.
