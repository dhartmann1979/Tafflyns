# Copyright (c) 2026 Daniel (GitHub: dhartmann1979). Alle Rechte vorbehalten. Siehe LICENSE.
"""Verbindung zur Tafflyn-Basis als Modul: TCP-Port 4280, beide weisen sich mit dem Kopplungsschlüssel nach."""
import asyncio
import hashlib
import hmac
import json
import os
import struct

PORT = 4280
ZEILE = 4096
STILLE = 30


class BasisFehler(Exception):
    pass


class Abgelehnt(BasisFehler):
    pass


def mac(k, d):
    return hmac.new(k, d, hashlib.sha256).digest()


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
                raise Abgelehnt("Die Basis kennt diesen Kopplungscode nicht")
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
