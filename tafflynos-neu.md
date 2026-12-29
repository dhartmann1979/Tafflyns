0.5.70
**SD-Karte schneller, Arbeitsspeicher sparsamer, auf allen Einplatinenrechnern**

- **SD-Karte:** TafflynOS liest und schreibt in großen Stücken statt in halben Kilobytes. Gerechnet dauert das Schreiben von 3 MB auf einer frischen Karte 0,9 statt 9,8 Sekunden. Geschrieben wird weiter sofort, nichts wartet im Arbeitsspeicher.
- **Datenbank:** Sie springt direkt an die richtige Stelle der Karte, statt sich vom Anfang der Datei durchzuhangeln.
- **Arbeitsspeicher:** Was nicht mehr gebraucht wird, ist sofort wieder am Stück frei. Sprache, Ansagen, Spotify, Funkradio und das Aufspielen aufs Badge belegen ihre großen Puffer nur noch bei Bedarf.
- **Protokoll:** Nach jedem Start steht dort, wie schnell die SD-Karte liest.

Geprüft am PC und im Emulator, an echten Geräten noch nicht.
