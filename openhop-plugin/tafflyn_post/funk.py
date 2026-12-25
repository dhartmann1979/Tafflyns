# Copyright (c) 2026 Daniel (GitHub: dhartmann1979). Alle Rechte vorbehalten. Siehe LICENSE.
"""Verbindung zu einem Companion von openHop (MeshCore-Companion-Protokoll über TCP). Nur, was die Post braucht.

Jedes Päckchen reist als Textnachricht an einen Kontakt: MeshCore verschlüsselt sie, bestätigt den Empfang und lernt den
Weg. Text: „TP1:“ und dann Base64, für ein Probepäckchen „TP0:“.
"""
import asyncio
import base64
import struct

INHALT_MAX = 117   # 160 Byte Text je Nachricht, abzüglich „TP1:“, davon drei Viertel
ANTWORT = 10
TEXT_V3 = 16       # Kopf einer empfangenen Nachricht
NAME_MAX = 24      # Byte, so viel zeigt die Basis


class FunkFehler(Exception):
    pass


def knoten_lesen(k):
    """Kontakt, wie openHop ihn beschreibt -> Angaben für die Karte, None = unbrauchbar"""
    if len(k) < 143:
        return None
    name = k[99:131].split(b"\0")[0].decode("utf-8", "ignore")
    name = "".join(z for z in name if z.isprintable()).encode()[:NAME_MAX].decode("utf-8", "ignore").strip()
    lat, lon = struct.unpack_from("<ii", k, 135)
    o = {"id": k[:32].hex(), "name": name, "typ": k[32]}
    if (lat, lon) != (0, 0) and abs(lat) <= 90_000_000 and abs(lon) <= 180_000_000:
        o |= {"lat": lat, "lon": lon}
    return o


class Funk:
    def __init__(self, bei_post, bei_bestaetigung, bei_vorstellung=lambda k: None):
        self.bei_post, self.bei_bestaetigung, self.bei_vorstellung = bei_post, bei_bestaetigung, bei_vorstellung
        self.schreiber = None
        self.knoten = self.name = ""
        self._antwort = None
        self._sperre = asyncio.Lock()

    async def verbinden(self, host, port):
        """Verbindet und meldet sich an. Die Rückgabe ist die Aufgabe, die liest: Endet sie, ist die Verbindung weg"""
        leser, self.schreiber = await asyncio.wait_for(asyncio.open_connection(host, port), ANTWORT)
        lesen = asyncio.create_task(self._lesen(leser))
        try:
            await self.frage(bytes([22, 11]), 13)                          # DEVICE_QUERY: Wir sprechen Fassung 11
            a = await self.frage(bytes([1]) + bytes(7) + b"tafflyn-post", 5)   # APP_START -> SELF_INFO
            if len(a) < 58:
                raise FunkFehler("openHop antwortet unverständlich")
            self.knoten, self.name = a[4:36].hex(), a[58:].decode("utf-8", "replace")
        except BaseException:
            lesen.cancel()
            self.trennen()
            raise
        return lesen

    def trennen(self):
        if self.schreiber:
            self.schreiber.close()
        self.schreiber = None

    async def _lesen(self, leser):
        try:
            while True:
                art, laenge = struct.unpack("<BH", await leser.readexactly(3))
                if art != 0x3E:
                    raise FunkFehler("openHop antwortet unverständlich")
                r = await leser.readexactly(laenge)
                if not r:
                    continue
                if r[0] == 0x82 and len(r) >= 5:       # SEND_CONFIRMED
                    self.bei_bestaetigung(r[1:5])
                elif r[0] == 0x83:                     # MSG_WAITING
                    self.bei_post()
                # Ein Knoten hat sich vorgestellt. openHop meldet das nur bei gültiger Unterschrift. 0x8A bringt alle
                # Angaben mit, 0x80 nur den Schlüssel, weil der Knoten schon als Kontakt gespeichert ist
                elif r[0] in (0x80, 0x8A) and len(r) >= 33:
                    self.bei_vorstellung(r[1:])
                # 9 (Uhrzeit) schickt openHop alle 15 s von selbst als Lebenszeichen, wir fragen nie danach
                elif r[0] < 0x80 and r[0] != 9 and self._antwort and not self._antwort.done():
                    self._antwort.set_result(r)
        finally:
            if self._antwort and not self._antwort.done():
                self._antwort.set_exception(FunkFehler("Verbindung zu openHop verloren"))

    async def frage(self, rahmen, *erwartet):
        async with self._sperre:
            if not self.schreiber:
                raise FunkFehler("Keine Verbindung zu openHop")
            self._antwort = asyncio.get_running_loop().create_future()
            self.schreiber.write(struct.pack("<BH", 0x3C, len(rahmen)) + rahmen)
            await self.schreiber.drain()
            try:
                a = await asyncio.wait_for(self._antwort, ANTWORT)
            except asyncio.TimeoutError:
                # Eine verspätete Antwort würde zur nächsten Frage passen: lieber neu verbinden
                self.trennen()
                raise FunkFehler("openHop antwortet nicht") from None
            if a[0] not in erwartet:
                raise FunkFehler(f"openHop lehnt ab (Fehler {a[1] if a[0] == 1 and len(a) > 1 else a[0]})")
            return a

    async def kontakt(self, knoten, name):
        """Freund als Kontakt anlegen, falls er fehlt. Ein vorhandener behält seinen gelernten Weg"""
        k = bytes.fromhex(knoten)
        if (await self.frage(bytes([30]) + k, 3, 1))[0] == 3:
            return
        n = name.encode()[:31].decode("utf-8", "ignore").encode()
        await self.frage(bytes([9]) + k + bytes([1, 0, 0xFF]) + bytes(64) + n.ljust(32, b"\0") + bytes(4), 0)

    async def vorgestellt(self, k):
        """Angaben zu einem Knoten, der sich gerade vorgestellt hat, None = unbrauchbar"""
        if len(k) < 143:
            a = await self.frage(bytes([30]) + k[:32], 3, 1)
            k = a[1:] if a[0] == 3 else b""
        o = knoten_lesen(k)
        if o:
            a = await self.frage(bytes([42, 0]) + k[:32], 22, 1)
            if a[0] == 22 and len(a) >= 6:
                o["stationen"] = a[5] & 63      # die oberen zwei Bit nennen nur die Länge je Station
        return o

    async def senden(self, knoten, kopf, d, zeit, versuch):
        """Übergibt ein Päckchen an openHop. Rückgabe: Kennung der Bestätigung, die später kommt"""
        text = kopf.encode() + base64.b64encode(d)
        a = await self.frage(struct.pack("<BBBI", 2, 0, versuch, zeit) + bytes.fromhex(knoten)[:6] + text, 6)
        return a[2:6]

    async def abholen(self):
        """Nächste Nachricht aus dem Briefkasten von openHop: (Anfang des Absenderschlüssels, Kopf, Inhalt), None = leer.
        Was keine Post ist, kommt mit leerem Kopf"""
        a = await self.frage(bytes([10]), 7, 8, 10, 16, 17, 27)
        if a[0] == 10:
            return None
        if a[0] != 16 or len(a) < TEXT_V3 or a[11] != 0:
            return "", "", b""
        von, text = a[4:10].hex(), a[TEXT_V3:].rstrip(b"\0")
        if text[:4] in (b"TP1:", b"TP0:"):
            try:
                d = base64.b64decode(text[4:], validate=True)
                if 0 < len(d) <= INHALT_MAX:
                    return von, text[:4].decode(), d
            except ValueError:
                pass
        return von, "", b""
