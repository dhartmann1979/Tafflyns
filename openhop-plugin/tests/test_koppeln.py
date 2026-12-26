# Copyright (c) 2026 Daniel (GitHub: dhartmann1979). Alle Rechte vorbehalten. Siehe LICENSE.
import asyncio
import hashlib
import ipaddress
import os
import unittest

from tafflyn_post import basis, suche
from tafflyn_post.x25519 import x25519


class NachbauBasis:
    """Spricht beim Koppeln wie die Firmware (components/tafflyn_web/src/module.cpp)"""

    def __init__(self, ja="JA", alt=False):
        self.ja, self.alt, self.zahl = ja, alt, None

    async def start(self):
        s = await asyncio.start_server(self._einer, "127.0.0.1", 0)
        return s, s.sockets[0].getsockname()[1]

    async def _einer(self, l, s):
        s.write(b"ALFB1 " + os.urandom(16).hex().encode() + b"\n")
        t = (await l.readline()).split()
        if self.alt or not t:
            s.write(b"NEIN unbekannt\n")
        elif t[0] == b"ALFW1":
            s.write(b"WER tafflyns-tv 1.0.110\n")
        elif t[0] == b"ALFK1":
            g = os.urandom(32)
            meins = x25519(g)
            s.write(b"SCHLUESSEL " + meins.hex().encode() + b"\n")
            pub = bytes.fromhex((await l.readline()).split()[1].decode())
            assert hashlib.sha256(pub).hexdigest().encode() == t[2]
            self.k = basis.mac(x25519(g, pub), b"ALF-POSTWEG" + int(t[1], 16).to_bytes(4, "big") + pub + meins)
            self.zahl = f"{int.from_bytes(basis.mac(self.k, b'zahl')[:4], 'big') % 1000000:06d}"
            self.name = bytes.fromhex(t[3].decode()).decode()
            s.write(self.ja.encode() + b"\n")
        s.close()


class Koppeln(unittest.IsolatedAsyncioTestCase):
    def test_x25519_nach_rfc7748(self):
        k = bytes.fromhex("a546e36bf0527c9d3b16154b82465edd62144c0ac1fc5a18506a2244ba449ac4")
        u = bytes.fromhex("e6db6867583030db3594c1a424b15f7c726624ec26b3353b10a903a6d0ab1c4c")
        self.assertEqual(x25519(k, u).hex(), "c3da55379de9c6908e94ea4df28d084f32eccf03491c71f754b4075577a28552")

    async def test_zahl_und_schluessel_gleich(self):
        b = NachbauBasis()
        s, port = await b.start()
        async with s:
            zahlen = []
            _, k = await basis.anklopfen("127.0.0.1", "openHop auf küche", zahlen.append, port)
        self.assertEqual((k, zahlen, b.name), (b.k, [b.zahl], "openHop auf küche"))

    async def test_gruende(self):
        for ja, alt, text in (("NEIN abgelehnt", False, "Ablehnen"), ("NEIN zeit", False, "Niemand"), ("", True, "Kopplungscode")):
            s, port = await NachbauBasis(ja, alt).start()
            async with s:
                with self.assertRaisesRegex(basis.Abgelehnt, text):
                    await basis.anklopfen("127.0.0.1", "x", lambda z: None, port)

    async def test_suche(self):
        for alt, name in ((False, "tafflyns-tv"), (True, "")):
            s, port = await NachbauBasis(alt=alt).start()
            async with s:
                l = await suche.suchen([ipaddress.ip_network("127.0.0.0/30")], port)
            self.assertEqual([(b["adresse"], b["name"], b["zahl"]) for b in l if b["adresse"] == "127.0.0.1"], [("127.0.0.1", name, not alt)])

    def test_dns_antwort(self):
        kopf = b"\0\0\x84\0\0\0\0\1\0\0\0\0"
        d = kopf + b"\x0btafflyns-tv\5local\0" + b"\0\1\x80\1\0\0\0\x78\0\4" + bytes([192, 168, 1, 7])
        self.assertEqual(suche._antwort(d, "tafflyns-tv.local"), "192.168.1.7")
        self.assertIsNone(suche._antwort(d, "tafflyns.local"))
        self.assertIsNone(suche._antwort(d[:-3], "tafflyns-tv.local"))
        self.assertIsNone(suche._antwort(b"\0" * 5, "x.local"))
