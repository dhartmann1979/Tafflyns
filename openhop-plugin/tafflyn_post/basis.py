# Copyright (c) 2026 Daniel (GitHub: dhartmann1979). Alle Rechte vorbehalten. Siehe LICENSE.
"""Verbindung zur Tafflyn-Basis als Modul: TCP-Port 4280, beide weisen sich mit dem Kopplungsschlüssel nach."""
import asyncio
import hashlib
import hmac
import json
import os
import struct

from .x25519 import x25519

PORT = 4280
ZEILE = 4096
STILLE = 30
BESTAETIGEN = 125   # so lange darf ein Mensch an der Basis für sein Ja brauchen


class BasisFehler(Exception):
    pass


class Abgelehnt(BasisFehler):
    pass


NEIN = {
    b"unbekannt": "Die Basis kennt diesen Kopplungscode nicht. Er gilt 10 Minuten und nur einmal, und nach einem Neustart der Basis ist er weg. "
                  "Such die Basis hier oder hol dir einen neuen Code.",
    b"abgelaufen": "Der Kopplungscode ist abgelaufen. Such die Basis hier oder hol dir einen neuen Code.",
    b"beweis": "Der Schlüssel passt nicht mehr zur Basis. Bitte neu koppeln.",
    b"abgelehnt": "An der Basis wurde „Ablehnen“ gewählt.",
    b"zeit": "Niemand hat die Zahl an der Basis bestätigt. Versuch es noch einmal.",
    b"besetzt": "An der Basis wartet schon eine andere Anfrage. Versuch es in zwei Minuten noch einmal.",
    b"voll": "Die Basis hat schon 8 Module. Entferne dort eins, das du nicht mehr brauchst.",
}


def mac(k, d):
    return hmac.new(k, d, hashlib.sha256).digest()


async def _hallo(host, port):
    leser, schreiber = await asyncio.wait_for(asyncio.open_connection(host, port, limit=ZEILE + 64), 10)
    try:
        gruss = (await asyncio.wait_for(leser.readline(), 5)).split()
        if len(gruss) != 2 or gruss[0] != b"ALFB1" or len(gruss[1]) != 32:
            raise BasisFehler("Dort antwortet keine Tafflyn-Basis")
    except BaseException:
        schreiber.close()
        raise
    return leser, schreiber


async def wer(host, port=PORT):
    """Fragt eine Basis nach Name und Firmware. Ältere kennen die Frage nicht: Dann geht nur der Kopplungscode"""
    leser, schreiber = await _hallo(host, port)
    try:
        schreiber.write(b"ALFW1\n")
        t = (await leser.readline()).split()
    finally:
        schreiber.close()
    if len(t) == 3 and t[0] == b"WER":
        return {"name": t[1].decode("ascii", "ignore")[:63], "stand": t[2].decode("ascii", "ignore")[:15], "zahl": True}
    return {"name": "", "stand": "", "zahl": False}


async def anklopfen(host, name, zeige_zahl, port=PORT):
    """Bittet eine Basis um Aufnahme. zeige_zahl bekommt die Zahl, die ein Mensch an der Basis vergleicht.
    Wir legen uns auf unseren Schlüssel fest, bevor wir den der Basis kennen: So kann niemand dazwischen passende Zahlen suchen.
    Rückgabe: (Modul-ID, Schlüssel)"""
    leser, schreiber = await _hallo(host, port)

    async def antwort(kopf, geduld):
        t = (await asyncio.wait_for(leser.readline(), geduld)).split()
        if t and t[0] == b"NEIN":
            grund = t[1] if len(t) > 1 else b""
            raise Abgelehnt("Diese Basis kann das Koppeln mit einer Zahl noch nicht. Nimm unten den Kopplungscode oder gib ihr neue Firmware."
                            if grund in (b"unbekannt", b"beweis") else NEIN.get(grund, "Die Basis hat abgelehnt."))
        if not t or t[0] != kopf:
            raise BasisFehler("Die Basis hat die Verbindung beendet. Versuch es noch einmal.")
        return t

    try:
        mid = int.from_bytes(os.urandom(4), "big") | 1
        geheim = os.urandom(32)
        pub = x25519(geheim)
        schreiber.write(f"ALFK1 {mid:08X} {hashlib.sha256(pub).hexdigest()} {name.encode()[:24].decode('utf-8', 'ignore').encode().hex()}\n".encode())
        t = await antwort(b"SCHLUESSEL", 10)
        dort = bytes.fromhex(t[1].decode())
        gemeinsam = x25519(geheim, dort)
        if len(dort) != 32 or not any(gemeinsam):
            raise BasisFehler("Unverständliche Antwort der Basis")
        schreiber.write(b"ALFP1 " + pub.hex().encode() + b"\n")
        k = mac(gemeinsam, b"ALF-POSTWEG" + mid.to_bytes(4, "big") + pub + dort)
        zeige_zahl(f"{int.from_bytes(mac(k, b'zahl')[:4], 'big') % 1000000:06d}")
        try:
            await antwort(b"JA", BESTAETIGEN)
        except asyncio.TimeoutError:
            raise Abgelehnt(NEIN[b"zeit"]) from None
        return mid, k
    except (ValueError, IndexError) as x:
        raise BasisFehler("Unverständliche Antwort der Basis") from x
    finally:
        schreiber.close()


class Leitung:
    @classmethod
    async def oeffnen(cls, host, zugang, port=PORT):
        mid, k = zugang
        l = cls()
        l.leser, l.schreiber = await asyncio.wait_for(asyncio.open_connection(host, port, limit=ZEILE + 64), 10)
        try:
            gruss = (await l._zeile()).split()
            if len(gruss) != 2 or gruss[0] != b"ALFB1" or len(gruss[1]) != 32:
                raise BasisFehler("Dort antwortet keine Tafflyn-Basis")
            zb, zm = bytes.fromhex(gruss[1].decode()), os.urandom(16)
            l.schreiber.write(f"ALFM1 {mid:08X} {zm.hex()} {mac(k, b'modul' + zb + zm)[:16].hex()}\n".encode())
            a = (await l._zeile()).strip()
            if a.startswith(b"NEIN"):
                raise Abgelehnt(NEIN.get(a[5:].strip(), NEIN[b"unbekannt"]))
            if not hmac.compare_digest(a, b"OK " + mac(k, b"basis" + zm + zb)[:16].hex().encode()):
                raise Abgelehnt("Die Basis konnte sich nicht ausweisen")
        except (ValueError, asyncio.IncompleteReadError) as x:
            l.schliessen()
            raise BasisFehler("Die Basis hat die Anmeldung abgebrochen") from x
        except BaseException:
            l.schliessen()
            raise
        r = mac(k, b"sitzung" + zb + zm)
        l.hin, l.her, l.n, l.m = mac(r, b"m"), mac(r, b"b"), 0, 0
        return l

    async def _zeile(self):
        try:
            return await asyncio.wait_for(self.leser.readuntil(b"\n"), STILLE)
        except asyncio.LimitOverrunError as x:
            raise BasisFehler("Zeile zu lang") from x

    def schliessen(self):
        self.schreiber.close()

    async def senden(self, o):
        j = json.dumps(o, ensure_ascii=False, separators=(",", ":")).encode()
        # Zählen und schreiben ohne Unterbrechung, sonst geriete die Reihenfolge durcheinander
        self.n += 1
        self.schreiber.write(b"%d %s %s\n" % (self.n, mac(self.hin, struct.pack("<Q", self.n) + j)[:8].hex().encode(), j))
        await self.schreiber.drain()

    async def lesen(self):
        teile = (await self._zeile()).rstrip(b"\r\n").split(b" ", 2)
        self.m += 1
        if len(teile) != 3 or teile[0] != str(self.m).encode() or \
                not hmac.compare_digest(teile[1], mac(self.her, struct.pack("<Q", self.m) + teile[2])[:8].hex().encode()):
            raise BasisFehler("Prüfwert der Basis stimmt nicht")
        try:
            o = json.loads(teile[2])
        except ValueError as x:
            raise BasisFehler("Unlesbare Nachricht der Basis") from x
        return o if isinstance(o, dict) else {}
