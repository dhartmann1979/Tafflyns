# Copyright (c) 2026 Daniel (GitHub: dhartmann1979). Alle Rechte vorbehalten. Siehe LICENSE.
"""Nachgebaute Basis für die Tests. Eigene Umsetzung des Protokolls, sie benutzt nichts aus tafflyn_post."""
import asyncio
import hashlib
import hmac
import json
import os
import struct


def mac(k, d):
    return hmac.new(k, d, hashlib.sha256).digest()


class Basis:
    def __init__(self, k, quittieren=True):
        self.k, self.quittieren = k, quittieren
        self.da, self.staende, self.andere = [], [], []
        self.w = None

    async def starten(self):
        self.server = await asyncio.start_server(self._gast, "127.0.0.1", 0)
        self.port = self.server.sockets[0].getsockname()[1]

    async def _gast(self, r, w):
        zb = os.urandom(16)
        w.write(b"ALFB1 " + zb.hex().encode() + b"\n")
        _, _, zm, beweis = (await r.readline()).decode().split()
        zm = bytes.fromhex(zm)
        if beweis != mac(self.k, b"modul" + zb + zm)[:16].hex():
            w.write(b"NEIN unbekannt\n")
            w.close()
            return
        w.write(b"OK " + mac(self.k, b"basis" + zm + zb)[:16].hex().encode() + b"\n")
        s = mac(self.k, b"sitzung" + zb + zm)
        self.her, self.hin, self.n, m, self.w = mac(s, b"m"), mac(s, b"b"), 0, 0, w
        while z := await r.readline():
            assert len(z) <= 4096
            nr, pw, j = z.rstrip(b"\n").split(b" ", 2)
            m += 1
            assert int(nr) == m and pw.decode() == mac(self.her, struct.pack("<Q", m) + j)[:8].hex()
            o = json.loads(j)
            if o["t"] == "post_da":
                self.da.append(o)
                if self.quittieren:
                    self.senden({"t": "post_ok", "lnr": o["lnr"]})
            elif o["t"] == "post_stand":
                self.staende.append(o)
            else:
                self.andere.append(o)

    def senden(self, o):
        j = json.dumps(o).encode()
        self.n += 1
        self.w.write(b"%d %s %s\n" % (self.n, mac(self.hin, struct.pack("<Q", self.n) + j)[:8].hex().encode(), j))
