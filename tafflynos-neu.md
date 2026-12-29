0.5.67
**Bluetooth für die Badges: Startfehler am Raspberry Pi 4 behoben**

- **Pause nach dem Zurücksetzen:** Der Bluetooth-Chip startet nach diesem Befehl kurz neu. TafflynOS schickte den nächsten Befehl zu früh, danach antwortete der Chip nicht mehr. Jetzt wartet es, wie Linux auch.

Der Fehler von einem echten Raspberry Pi 4 ist am PC genau nachgestellt und dort behoben. Die Prüfung am Gerät steht noch aus.
