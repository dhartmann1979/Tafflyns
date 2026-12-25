# Copyright (c) 2026 Daniel (GitHub: dhartmann1979). Alle Rechte vorbehalten. Siehe LICENSE.
import json
import struct
import tempfile
import unittest
from pathlib import Path

from tafflyn_post import einstellungen
from tafflyn_post.funk import knoten_lesen
from tafflyn_post.lager import KNOTEN_ALT, KNOTEN_MAX, MERKEN, PLATZ, VERFALL, Lager

A, B = "aa" * 32, "bb" * 32


class LagerTest(unittest.TestCase):
    def setUp(self):
        self.t = 1_800_000_000.0
        self.l = Lager(":memory:", uhr=lambda: self.t)
        self.addCleanup(self.l.db.close)

    def auf(self, nr="1", an=A, d=b"x"):
        return self.l.aufgeben("TP1:", nr, 1, an, d)

    def test_knoten_begrenzt_und_vergessen(self):
        for i in range(KNOTEN_MAX + 5):
            self.t += 1
            self.l.knoten_merken({"id": str(i), "name": "x"})
        k = self.l.knoten()
        self.assertEqual((len(k), k[0]["id"], k[-1]["id"], k[0]["zeit"]), (KNOTEN_MAX, str(KNOTEN_MAX + 4), "5", int(self.t)))
        self.t += KNOTEN_ALT + 1
        self.assertEqual(self.l.knoten(), [])

    def test_knoten_lesen(self):
        def roh(name, lat=0, lon=0):
            return bytes(32) + bytes([2, 0, 0xFF]) + bytes(64) + name.ljust(32, b"\0") + bytes(4) + struct.pack("<ii", lat, lon) + bytes(4)
        self.assertEqual(knoten_lesen(roh("x".encode() * 23 + "ä".encode()))["name"], "x" * 23)
        self.assertEqual(knoten_lesen(roh(b"a\nb\x07"))["name"], "ab")
        self.assertNotIn("lat", knoten_lesen(roh(b"a", 91_000_000, 5)))
        self.assertIsNone(knoten_lesen(roh(b"a")[:100]))

    def test_doppelter_auftrag_wird_ein_paeckchen(self):
        self.auf(); self.auf()
        self.assertEqual(self.l.zahl_aus(), 1)

    def test_drei_versuche_mit_pausen(self):
        self.auf()
        for pause in (60, 300, None):
            p = self.l.naechstes()
            self.l.gesendet(p["id"]); self.l.ohne_antwort(p["id"])
            if pause:
                self.t += pause - 1
                self.assertIsNone(self.l.naechstes())
                self.t += 1
        self.assertIsNone(self.l.naechstes())
        self.assertEqual(self.l.zu_melden()[0]["stand"], "gescheitert")

    def test_stummer_freund_haelt_andere_nicht_auf(self):
        self.auf("1"); self.auf("2"); self.auf("3", B)
        p = self.l.naechstes()
        self.l.gesendet(p["id"]); self.l.ohne_antwort(p["id"])
        self.assertEqual(self.l.naechstes()["an"], B)

    def test_spaete_bestaetigung_gewinnt(self):
        self.auf()
        id = self.l.naechstes()["id"]
        self.l.gesendet(id); self.l.ohne_antwort(id); self.l.angekommen(id); self.l.ohne_antwort(id)
        self.t += 1000
        self.assertIsNone(self.l.naechstes())
        self.assertEqual(self.l.stand(id), "angekommen")

    def test_noch_einmal_erst_wenn_die_basis_den_ausgang_kennt(self):
        self.auf()
        id = self.l.naechstes()["id"]
        self.l.gesendet(id); self.l.angekommen(id)
        self.assertEqual(self.auf(), "angekommen")
        self.l.gemeldet(id, "angekommen")
        self.assertEqual(self.auf(), "wartet")

    def test_grenze_verfall_und_absage(self):
        for i in range(PLATZ):
            self.assertEqual(self.auf(str(i)), "wartet")
        self.assertIsNone(self.auf("zu viel"))
        self.l.freunde_abgleichen({B: "B"})
        self.assertEqual(self.l.zahl_aus(), 0)
        self.auf("neu")
        self.t += VERFALL + 1
        self.assertIsNone(self.l.naechstes())
        self.auf("noch eins"); self.l.alles_absagen()
        self.assertIsNone(self.l.naechstes())

    def test_empfang_nur_einmal(self):
        self.assertTrue(self.l.einlagern(A, b"x"))
        self.l.abgeholt(1)
        self.assertFalse(self.l.einlagern(A, b"x"))
        self.assertTrue(self.l.einlagern(B, b"x"))
        self.t += MERKEN + 1
        self.l.aufraeumen()
        self.assertTrue(self.l.einlagern(A, b"x"))

    def test_zeit_steigt_immer(self):
        self.auf("1"); self.auf("2")
        a, b = [z[0] for z in self.l.db.execute("SELECT zeit FROM aus ORDER BY id")]
        self.assertGreater(b, a)


class EinstellungenTest(unittest.TestCase):
    def setUp(self):
        t = tempfile.TemporaryDirectory()
        self.addCleanup(t.cleanup)
        self.p = Path(t.name) / "config.json"

    def lesen(self, **c):
        self.p.write_text(json.dumps(c))
        return einstellungen.lesen(self.p)

    def test_code(self):
        k = bytes(range(32))
        c = einstellungen.code_bauen(0xA1B2C3D4, k)
        self.assertEqual(einstellungen.code_lesen(" " + c.lower() + "\n"), (0xA1B2C3D4, k))
        for falsch in (c[:-1], c[:-1] + ("A" if c[-1] != "A" else "B"), "TP1-", "hallo", c + "Ä"):
            with self.assertRaises(ValueError):
                einstellungen.code_lesen(falsch)

    def test_code_verschwindet_aus_den_einstellungen(self):
        e = self.lesen(code=einstellungen.code_bauen(7, bytes(32)), basis="1.2.3.4")
        einstellungen.kopplung_uebernehmen(e, self.p)
        self.assertEqual(json.loads(self.p.read_text()), {"code": "", "basis": "1.2.3.4"})
        ablage = self.p.with_name("kopplung.json")
        self.assertEqual(ablage.stat().st_mode & 0o777, 0o600)
        e = einstellungen.lesen(self.p)
        einstellungen.kopplung_uebernehmen(e, self.p)
        self.assertEqual(e.zugang, (7, bytes(32)))

    def test_falsches_wird_gemeldet_und_nicht_benutzt(self):
        e = self.lesen(companion_port="5000", je_stunde=True, senden="nein", code="quatsch", freunde=[{"knoten": "zz"}, 3, {"knoten": A}, {"knoten": A}], probe="b")
        self.assertEqual((e.companion_port, e.je_stunde, e.senden, e.zugang, e.probe), (5000, 60, False, None, ""))
        self.assertEqual(list(e.freunde), [A])
        self.assertEqual(len(e.fehler), 7)
        self.p.write_text("{kaputt")
        self.assertFalse(einstellungen.lesen(self.p).senden)
