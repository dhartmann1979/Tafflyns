# Copyright (c) 2026 Daniel (GitHub: dhartmann1979). Alle Rechte vorbehalten. Siehe LICENSE.
"""Zwei Plugins an zwei echten openHop-Companions (openhop_core), dazwischen eine nachgebildete Funkstrecke, an jedem
Ende eine nachgebaute Basis."""
import asyncio
import base64
import json
import os
import tempfile
import unittest
from pathlib import Path

from nachbau import Basis
from openhop_core.companion import CompanionBridge, CompanionFrameServer
from openhop_core.protocol import LocalIdentity, Packet, PacketBuilder
from tafflyn_post import dienst as dienst_modul
from tafflyn_post import lager as lager_modul
from tafflyn_post.dienst import Dienst
from tafflyn_post.einstellungen import code_bauen
from tafflyn_post.funk import INHALT_MAX


class Luft:
    """Überträgt jedes Paket als Bytes an alle anderen, wie LoRa. taub = Knoten, die nichts empfangen"""
    def __init__(self):
        self.bruecken, self.gesendet, self.taub = [], [], set()

    def knoten(self, name):
        i = len(self.bruecken)

        async def senden(paket, *_, **__):
            roh = paket.write_to()
            self.gesendet.append((i, paket.get_payload_type(), len(roh)))
            for j, b in enumerate(self.bruecken):
                if j != i and j not in self.taub:
                    p = Packet()
                    p.read_from(roh)
                    asyncio.get_running_loop().call_later(0.01, lambda b=b, p=p: asyncio.ensure_future(b.process_received_packet(p)))
            return True

        self.bruecken.append(CompanionBridge(LocalIdentity(), senden, node_name=name))
        return self.bruecken[-1]

    def texte(self, i):
        return sum(1 for a, art, _ in self.gesendet if a == i and art == 2)


async def bis(bedingung, sekunden=15):
    for _ in range(int(sekunden * 50)):
        if bedingung():
            return
        await asyncio.sleep(0.02)
    raise AssertionError("nicht rechtzeitig")


class Ende:
    def __init__(self, luft, name):
        self.t = tempfile.TemporaryDirectory()
        self.ordner = Path(self.t.name)
        self.bruecke = luft.knoten(name)
        self.key = self.bruecke.get_public_key().hex()
        self.k = os.urandom(32)
        self.basis = Basis(self.k)
        self.server = CompanionFrameServer(self.bruecke, name, port=0, bind_address="127.0.0.1", heartbeat_interval=1)
        self.aufgabe = None

    async def starten(self, freunde, **mehr):
        await self.basis.starten()
        await self.server.start()
        self.port = self.server._server.sockets[0].getsockname()[1]
        self.config = {"companion_port": self.port, "basis": "127.0.0.1", "code": code_bauen(1, self.k),
                       "freunde": [{"name": "Freund", "knoten": f} for f in freunde]} | mehr
        await self.neu()

    async def neu(self, **mehr):
        await self.halt()
        self.config |= mehr
        (self.ordner / "config.json").write_text(json.dumps(self.config))
        self.d = Dienst(self.ordner, basis_port=self.basis.port)
        self.aufgabe = asyncio.create_task(self.d.laufen())

    async def halt(self):
        if self.aufgabe:
            self.aufgabe.cancel()
            await asyncio.gather(self.aufgabe, return_exceptions=True)
            self.d.lager.db.close()

    async def ende(self):
        await self.halt()
        await self.server.stop()
        self.basis.server.close()
        self.t.cleanup()

    def bereit(self):
        return self.d.funk_da and self.d.basis_da

    def auf(self, nr, an, d, teil=1):
        self.basis.senden({"t": "post_ab", "nr": nr, "teil": teil, "von": 1, "an": an, "d": base64.b64encode(d).decode()})

    def stand(self, nr):
        return [s["stand"] for s in self.basis.staende if s["nr"] == nr]


class OpenHopTest(unittest.IsolatedAsyncioTestCase):
    async def asyncSetUp(self):
        for modul, name, wert in ((dienst_modul, "ABSTAND", 0.02), (dienst_modul, "BESTAETIGUNG", 0.5), (dienst_modul, "NACHSEHEN", 0.1), (dienst_modul, "KNOTEN_ABSTAND", 0.05), (lager_modul, "PAUSEN", (0.1, 0.1))):
            alt = getattr(modul, name)
            setattr(modul, name, wert)
            self.addCleanup(setattr, modul, name, alt)
        self.luft = Luft()
        self.a, self.b = Ende(self.luft, "A"), Ende(self.luft, "B")

    async def asyncTearDown(self):
        await self.a.ende()
        await self.b.ende()

    async def los(self, **mehr):
        await self.a.starten([self.b.key], **mehr)
        await self.b.starten([self.a.key])
        await bis(lambda: self.a.bereit() and self.b.bereit())

    async def test_brief_in_fuenf_paeckchen_hin_und_zurueck(self):
        await self.los()
        teile = [os.urandom(INHALT_MAX) for _ in range(5)]
        for i, d in enumerate(teile, 1):
            self.a.auf("brief", self.b.key, d, i)
        await bis(lambda: len(self.b.basis.da) == 5 and self.a.stand("brief").count("angekommen") == 5)
        self.assertEqual([base64.b64decode(p["d"]) for p in self.b.basis.da], teile)
        self.assertEqual({p["von"] for p in self.b.basis.da}, {self.a.key})
        await bis(lambda: self.b.d.lager.zahl_ein() == 0)
        self.b.auf("antwort", self.a.key, b"zurueck")
        await bis(lambda: self.b.stand("antwort")[-1:] == ["angekommen"] and self.a.basis.da)
        self.assertEqual(self.luft.texte(0), 5)
        self.assertLessEqual(max(n for *_, n in self.luft.gesendet), 255)
        m = [o for o in self.a.basis.andere if o["t"] == "modul"][-1]
        self.assertEqual((m["t"], m["kann"], m["post"]["paket"], m["post"]["knoten"]), ("modul", ["post"], INHALT_MAX, self.a.key))

    async def test_freund_weg_dann_gescheitert_und_kein_sturm(self):
        await self.los()
        self.luft.taub.add(1)
        self.a.auf("x", self.b.key, b"hallo")
        await bis(lambda: self.a.stand("x")[-1:] == ["gescheitert"])
        self.assertEqual(self.luft.texte(0), 3)
        self.luft.taub.clear()
        self.a.auf("x", self.b.key, b"hallo")    # die Basis versucht es später wieder
        await bis(lambda: self.a.stand("x")[-1:] == ["angekommen"])
        self.assertEqual(len(self.b.basis.da), 1)

    async def test_verlorene_bestaetigung_macht_nichts_doppelt(self):
        await self.los()
        self.luft.taub.add(0)
        self.a.auf("x", self.b.key, b"hallo")
        await bis(lambda: self.luft.texte(0) == 2)
        self.luft.taub.clear()
        await bis(lambda: self.a.stand("x")[-1:] == ["angekommen"])
        await asyncio.sleep(0.3)
        self.assertEqual(len(self.b.basis.da), 1)

    async def test_abgelehnt_wird_ohne_zu_funken(self):
        await self.los()
        self.a.auf("fremd", "cc" * 32, b"x")
        self.a.auf("lang", self.b.key, bytes(INHALT_MAX + 1))
        self.a.auf("leer", self.b.key, b"")
        await bis(lambda: len(self.a.basis.staende) == 3)
        self.assertTrue(all(s["stand"] == "gescheitert" and s["grund"] for s in self.a.basis.staende))
        self.assertEqual(self.luft.texte(0), 0)

    async def test_grenze_je_stunde_auch_nach_neustart(self):
        await self.los(je_stunde=3)
        for i in range(6):
            self.a.auf(str(i), self.b.key, bytes([i]))
        await bis(lambda: self.a.d.lager.zahl_aus() == 3)
        await self.a.neu(code="")                 # Kopplung liegt in kopplung.json
        await bis(self.a.bereit)
        await asyncio.sleep(0.5)
        self.assertEqual(self.luft.texte(0), 3)
        self.assertEqual(self.a.d.lager.zahl_aus(), 3)

    async def test_ausschalten_sagt_wartendes_ab(self):
        await self.los()
        self.luft.taub.add(1)
        for i in range(4):
            self.a.auf(str(i), self.b.key, bytes([i]))
        await bis(lambda: self.luft.texte(0) == 1)
        self.a.basis.senden({"t": "setze", "e": {"senden": False}})
        await bis(lambda: all(self.a.stand(str(i))[-1:] == ["gescheitert"] for i in range(4)))
        self.a.auf("danach", self.b.key, b"x")
        await bis(lambda: self.a.stand("danach") == ["gescheitert"])
        await asyncio.sleep(1)
        self.assertEqual(self.luft.texte(0), 1)
        self.assertFalse(json.loads((self.a.ordner / "config.json").read_text())["senden"])

    async def test_basis_weg_post_wird_aufgehoben(self):
        await self.los()
        self.b.basis.quittieren = False
        for i in range(6):
            self.a.auf(str(i), self.b.key, bytes([i]))
        await bis(lambda: self.b.d.lager.zahl_ein() == 6 and len(self.b.basis.da) == 4)   # Fenster: vier ohne Quittung
        self.b.basis.quittieren = True
        await self.b.neu(code="")
        await bis(lambda: self.b.d.lager.zahl_ein() == 0)
        self.assertEqual({base64.b64decode(p["d"]) for p in self.b.basis.da}, {bytes([i]) for i in range(6)})

    async def test_fremde_nachrichten_kommen_nicht_zur_basis(self):
        await self.los()
        fremd = self.luft.knoten("Fremd")
        from openhop_core.companion import Contact
        self.b.bruecke.contacts.add(Contact(public_key=fremd.get_public_key(), name="Fremd"))
        fremd.contacts.add(Contact(public_key=self.b.bruecke.get_public_key(), name="B"))
        await fremd.send_text_message(self.b.bruecke.get_public_key(), "TP1:aGFsbG8=", wait_for_ack=False)
        await bis(lambda: self.b.d.fremde == 1)
        self.assertEqual(self.b.d.lager.zahl_ein(), 0)

    async def test_probe_geht_einmal_auch_nach_neustart(self):
        await self.los(probe=self.b.key)
        await bis(lambda: "angekommen" in self.a.d.probe_text and "angekommen" in self.b.d.probe_text)
        await self.a.neu(code="")
        await bis(self.a.bereit)
        await asyncio.sleep(0.5)
        self.assertEqual(self.luft.texte(0), 1)
        self.assertEqual((self.b.basis.da, self.a.basis.staende), ([], []))

    async def test_freunde_kommen_von_der_basis(self):
        await self.a.starten([])
        await self.b.starten([])
        await bis(lambda: self.a.bereit() and self.b.bereit())
        self.a.auf("frueh", self.b.key, b"x")
        await bis(lambda: self.a.stand("frueh") == ["gescheitert"])
        self.a.basis.senden({"t": "post_freunde", "knoten": [self.b.key, "quatsch", 3], "zeit": 1})
        self.b.basis.senden({"t": "post_freunde", "knoten": [self.a.key.upper(), self.b.key], "zeit": 1})
        await bis(lambda: self.a.d.kontakte and self.b.d.kontakte)
        self.a.auf("x", self.b.key, b"hallo")
        await bis(lambda: self.a.stand("x")[-1:] == ["angekommen"] and self.b.basis.da)
        await self.a.neu(code="")                 # auch ohne neue Meldung der Basis noch bekannt
        await bis(self.a.bereit)
        self.a.auf("y", self.b.key, b"nochmal")
        await bis(lambda: self.a.stand("y")[-1:] == ["angekommen"])
        self.luft.taub.add(1)
        self.a.auf("z", self.b.key, b"z")
        await bis(lambda: self.a.stand("z"))
        self.a.basis.senden({"t": "post_freunde", "knoten": [], "zeit": 1})   # auf der Basis gelöscht
        await bis(lambda: self.a.stand("z")[-1:] == ["gescheitert"])
        self.a.auf("danach", self.b.key, b"x")
        await bis(lambda: self.a.stand("danach") == ["gescheitert"])
        self.assertEqual(json.loads((self.a.ordner / "config.json").read_text())["freunde"], [])

    async def test_knoten_fuer_die_karte(self):
        await self.los()
        berg = self.luft.knoten("Bergstation mit sehr langem Namen é")
        berg.set_advert_latlon(47.123456, -11.5)
        berg.prefs.advert_loc_policy = 1
        still = self.luft.knoten("Ohne Ort")
        await berg.advertise()
        await still.advertise()
        await bis(lambda: len(self.a.d.lager.knoten()) == 2)
        await asyncio.sleep(0.5)
        gemeldet = lambda: [o for o in self.a.basis.andere if o["t"] == "post_knoten"]
        self.assertEqual(gemeldet(), [])          # eine ältere Basis fragt nicht danach
        self.a.basis.senden({"t": "post_freunde", "knoten": [self.b.key], "zeit": 1, "karte": True})
        await bis(lambda: len(gemeldet()) == 2)
        k = {o["id"]: o for o in gemeldet()}
        o = k[berg.get_public_key().hex()]
        self.assertEqual((o["name"], o["lat"], o["lon"], o["stationen"], o["typ"]), ("Bergstation mit sehr la", 47123456, -11500000, 0, 1))
        self.assertNotIn("lat", k[still.get_public_key().hex()])
        await asyncio.sleep(0.6)
        self.assertEqual(len(gemeldet()), 2)      # nichts Neues, nichts gemeldet
        self.a.basis.senden({"t": "post_freunde", "knoten": [self.b.key], "zeit": 1})
        self.a.basis.senden({"t": "post_freunde", "knoten": [self.b.key], "zeit": 1, "karte": True})
        await bis(lambda: len(gemeldet()) == 4)   # ein neuer Postkasten: noch einmal alle
        await self.a.neu(code="")
        await bis(self.a.bereit)
        self.a.basis.senden({"t": "post_freunde", "knoten": [self.b.key], "zeit": 1, "karte": True})
        await bis(lambda: len(gemeldet()) == 6)   # nach dem Verbinden wieder alle

    async def test_gefaelschte_vorstellung_zaehlt_nicht(self):
        await self.los()
        paket = PacketBuilder.create_flood_advert(LocalIdentity(), "Echt")
        for letztes, da in ((ord("s"), 0), (ord("t"), 1)):   # der Name passt erst nicht zur Unterschrift, dann schon
            p = Packet()
            p.read_from(paket.write_to()[:-1] + bytes([letztes]))
            await self.a.bruecke.process_received_packet(p)
            await asyncio.sleep(0.5)
            self.assertEqual(len(self.a.d.lager.knoten()), da)

    async def test_entfernen_und_falscher_code(self):
        await self.los()
        self.a.basis.senden({"t": "vergessen"})
        await bis(lambda: not self.a.d.basis_da)
        self.assertFalse((self.a.ordner / "kopplung.json").exists())
        await self.a.neu(code=code_bauen(1, bytes(32)))
        await bis(lambda: "kennt diesen Kopplungscode nicht" in self.a.d.basis_fehler)
        await bis(lambda: self.a.d.funk_da)      # openHop läuft davon unberührt weiter
        zustand = json.dumps(self.a.d.zustand())
        self.assertNotIn("TP1-", zustand)

    async def test_companion_startet_neu(self):
        await self.los()
        await self.a.server.stop()
        await bis(lambda: not self.a.d.funk_da)
        self.a.auf("x", self.b.key, b"hallo")
        self.a.server = CompanionFrameServer(self.a.bruecke, "A", port=self.a.port, bind_address="127.0.0.1")
        await self.a.server.start()
        await bis(lambda: self.a.stand("x")[-1:] == ["angekommen"])
