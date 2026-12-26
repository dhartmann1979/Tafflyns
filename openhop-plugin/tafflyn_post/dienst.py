# Copyright (c) 2026 Daniel (GitHub: dhartmann1979). Alle Rechte vorbehalten. Siehe LICENSE.
"""Der Dienst: nimmt Päckchen von der Basis an, sendet sie sparsam über openHop und hebt Empfangenes auf, bis die Basis
es quittiert. Den Inhalt kann er nicht lesen, die Basis versiegelt ihn vorher."""
import asyncio
import base64
import json
import os
import re
import signal
import socket
import time
from pathlib import Path

from . import __version__, einstellungen, suche
from .basis import Abgelehnt, BasisFehler, Leitung, anklopfen
from .funk import INHALT_MAX, Funk, FunkFehler
from .einstellungen import KNOTEN
from .lager import PLATZ, Lager

ABSTAND = 3          # Sekunden zwischen zwei Sendungen
BESTAETIGUNG = 30    # so lange warten wir auf die Empfangsbestätigung
NACHSEHEN = 15       # so oft schauen wir, ob ein neuer Versuch fällig ist
FENSTER = 4          # so viele Päckchen gehen ohne Quittung an die Basis
FREUNDE_MAX = 16     # so viele Freunde kennt eine Basis
KNOTEN_ABSTAND = 1   # Sekunden zwischen zwei Knoten für die Karte
RUHE_NACH_NEIN = 180  # Sekunden: So lange klopfen wir nach einem Ruf derselben Basis nicht noch einmal an
KENNUNG = re.compile(r"[\x21-\x7e]{1,40}")


def melde(*t):
    print(time.strftime("%H:%M:%S"), *t, flush=True)


class Dienst:
    def __init__(self, ordner, basis_port=4280):
        self.ordner = Path(ordner)
        self.pfad = self.ordner / "config.json"
        self.e = einstellungen.lesen(self.pfad)
        einstellungen.kopplung_uebernehmen(self.e, self.pfad)
        self.lager = Lager(self.ordner / "lager.sqlite3")
        self.basis_port = basis_port
        self.post_da = asyncio.Event()      # im Briefkasten von openHop liegt etwas
        self.zu_senden = asyncio.Event()
        self.fuer_basis = asyncio.Event()
        self.bestaetigt = asyncio.Event()
        self.offen = {}                     # Kennung der Bestätigung -> Päckchen
        # Freunde, die auf der Basis eingetragen sind. Sie gelten auch, solange die Basis gerade weg ist
        self.von_basis = json.loads(self.lager.merke("freunde_basis") or "[]")
        self.kontakte = set()               # stehen seit dem Verbinden sicher in openHop
        self.frueh = set()                  # Bestätigungen, die vor der Antwort auf das Senden kamen
        self.vorgestellt = asyncio.Queue(100)
        self.funk = Funk(self.post_da.set, self._bestaetigung, self._vorstellung)
        self.funk_da = self.basis_da = False
        self.funk_fehler = self.basis_fehler = ""
        self.probe_text = self.lager.merke("probe_text") or ""
        self.fremde = 0
        self.karte = False                  # die Basis will MeshCore-Knoten haben
        self.gemeldet = {}                  # Knoten -> gehört um, so weit weiß es die Basis
        self.neu_gekoppelt = asyncio.Event()
        self.suche = {"laeuft": False, "gefunden": None, "hinweis": ""}
        self.klopfen = {"adresse": "", "zahl": "", "fehler": ""}   # Koppeln mit einer Zahl
        self.auftrag = None                 # die laufende Suche oder Kopplung
        self.letztes_nein = {}              # Adresse -> wann
        self.netze = None                   # für Tests, sonst die eigenen Heimnetze

    @property
    def freunde(self):
        """Schlüssel -> Name: die Freunde der Basis und die hier eingetragenen"""
        return {k: f"Tafflyn-Post {k[:8]}" for k in self.von_basis if k != self.funk.knoten} | self.e.freunde

    def _bestaetigung(self, kennung):
        id = self.offen.pop(kennung, None)
        if id is None:
            self.frueh.add(kennung)
        else:
            self.lager.angekommen(id)
            self.bestaetigt.set()
            self.fuer_basis.set()

    def _vorstellung(self, k):
        if not self.vorgestellt.full():     # sonst kommt der Knoten bei seiner nächsten Vorstellung dran
            self.vorgestellt.put_nowait(k)

    # ---------------------------------------------------------------- openHop

    async def funk_schleife(self):
        pause = 5
        while True:
            lesen = None
            try:
                lesen = await self.funk.verbinden(self.e.companion_host, self.e.companion_port)
                if self.funk.knoten in self.e.freunde:
                    raise FunkFehler("Unter Freunde steht der eigene Schlüssel")
                self.kontakte.clear()
                await self._kontakte_anlegen()
                self.funk_da, self.funk_fehler, pause = True, "", 5
                self.offen.clear()
                melde("Mit openHop verbunden als", self.funk.knoten[:12])
                arbeit = [lesen, asyncio.create_task(self._empfangen()), asyncio.create_task(self._knoten_merken()), asyncio.create_task(self._versenden())]
                try:
                    fertig, _ = await asyncio.wait(arbeit, return_when=asyncio.FIRST_COMPLETED)
                    for t in fertig:
                        t.result()
                finally:
                    for t in arbeit:
                        t.cancel()
                    await asyncio.gather(*arbeit, return_exceptions=True)
            except (OSError, EOFError, asyncio.TimeoutError, FunkFehler) as x:
                neu = str(x) if isinstance(x, FunkFehler) else f"Unter {self.e.companion_host}, Port {self.e.companion_port}, antwortet kein Companion von openHop."
                if neu != self.funk_fehler:
                    melde("openHop:", neu)
                self.funk_fehler = neu
            finally:
                if lesen:
                    lesen.cancel()
                self.funk_da = False
                self.funk.trennen()
            await asyncio.sleep(pause)
            pause = min(pause * 2, 120)

    async def _kontakte_anlegen(self):
        """openHop nimmt Nachrichten nur von Kontakten an, darum gleich und nicht erst beim ersten Brief"""
        for k, name in self.freunde.items():
            if k not in self.kontakte:
                await self.funk.kontakt(k, name)
                self.kontakte.add(k)

    async def _knoten_merken(self):
        while True:
            o = await self.funk.vorgestellt(await self.vorgestellt.get())
            if o and o["id"] != self.funk.knoten:
                self.lager.knoten_merken(o)

    async def _empfangen(self):
        while True:
            self.post_da.clear()
            # Ist unser Lager voll, bleibt die Post im Briefkasten von openHop
            while self.lager.zahl_ein() < PLATZ:
                p = await self.funk.abholen()
                if p is None:
                    break
                self._annehmen(*p)
            try:
                await asyncio.wait_for(self.post_da.wait(), 60)   # hält zugleich die Verbindung wach
            except asyncio.TimeoutError:
                pass

    def _annehmen(self, anfang, kopf, d):
        von = next((k for k in self.freunde if k.startswith(anfang)), None) if kopf else None
        if von is None:
            self.fremde += 1
            melde("Eine Nachricht verworfen, die keine Post von einem Freund ist")
        elif kopf == "TP0:":
            if self.lager.ist_neu(von, d):
                self._probe(f"Probepäckchen von {self.freunde[von]} angekommen")
        elif self.lager.einlagern(von, d):
            self.fuer_basis.set()

    def _probe(self, text):
        self.probe_text = time.strftime("%d.%m.%Y %H:%M: ") + text
        self.lager.merke("probe_text", self.probe_text)
        melde(text)

    async def _versenden(self):
        while True:
            self.zu_senden.clear()
            await self._kontakte_anlegen()
            await asyncio.sleep(min(ABSTAND, max(0, self.lager.letzte_sendung() + ABSTAND - time.time())))
            p = self.lager.naechstes()
            self.fuer_basis.set()   # naechstes() lässt Verfallenes scheitern
            if p is None or self.lager.letzte_stunde() >= self.e.je_stunde:
                try:
                    await asyncio.wait_for(self.zu_senden.wait(), NACHSEHEN)
                except asyncio.TimeoutError:
                    pass
                continue
            self.frueh.clear()
            # Vor dem Senden zählen: Lieber einmal zu viel gezählt als nach einem Absturz unbegrenzt gesendet
            self.lager.gesendet(p["id"])
            try:
                kennung = await self.funk.senden(p["an"], p["kopf"], p["d"], p["zeit"], p["versuche"])
                self.offen[kennung] = p["id"]
                while len(self.offen) > 200:
                    self.offen.pop(next(iter(self.offen)))
                if kennung in self.frueh:
                    self._bestaetigung(kennung)
                self.fuer_basis.set()
                ende = time.monotonic() + BESTAETIGUNG
                while self.lager.stand(p["id"]) == "gesendet" and (rest := ende - time.monotonic()) > 0:
                    self.bestaetigt.clear()
                    await asyncio.wait_for(self.bestaetigt.wait(), rest)
            except asyncio.TimeoutError:
                pass
            finally:
                self.lager.ohne_antwort(p["id"])   # tut nichts, wenn es angekommen ist
                self.fuer_basis.set()
            stand = self.lager.stand(p["id"])
            if p["kopf"] == "TP0:" and stand in ("angekommen", "gescheitert"):
                self._probe(f"Probepäckchen an {self.freunde.get(p['an'], '?')} {stand}")

    # ---------------------------------------------------------------- Basis

    async def _wo(self):
        """Adresse der Basis. Hat sie im Heimnetz eine neue IP bekommen, hilft ihr Name"""
        name = self.lager.merke("rechner") or ""
        try:
            socket.inet_aton(self.e.basis)
            if self.basis_fehler and name and (ip := await suche.adresse(name + ".local")):
                return ip
            return self.e.basis
        except OSError:
            ip = await suche.adresse(self.e.basis)
        if ip is None:
            raise BasisFehler(f"Den Namen {self.e.basis} kennt hier niemand. Such die Basis oder trag ihre IP-Adresse ein.")
        return ip

    async def basis_schleife(self):
        pause = 5
        while True:
            self.neu_gekoppelt.clear()
            if not self.e.zugang:
                self.basis_fehler = ""
                await self.neu_gekoppelt.wait()
                pause = 5
                continue
            l, ip = None, self.e.basis
            try:
                ip = await self._wo()
                l = await Leitung.oeffnen(ip, self.e.zugang, self.basis_port)
                self.basis_da, self.basis_fehler, pause = True, "", 5
                self.karte, self.gemeldet = False, {}
                melde("Mit der Basis verbunden")
                await l.senden(self.beschreibung())
                await l.senden({"t": "stand", "e": {"senden": self.e.senden, "je_stunde": self.e.je_stunde}})
                arbeit = [asyncio.create_task(self._basis_hoeren(l)), asyncio.create_task(self._basis_beliefern(l)), asyncio.create_task(self._knoten_melden(l))]
                try:
                    fertig, _ = await asyncio.wait(arbeit, return_when=asyncio.FIRST_COMPLETED)
                    for t in fertig:
                        t.result()
                finally:
                    for t in arbeit:
                        t.cancel()
                    await asyncio.gather(*arbeit, return_exceptions=True)
            except (OSError, EOFError, asyncio.TimeoutError, BasisFehler) as x:
                neu = str(x) if isinstance(x, BasisFehler) else f"Unter {ip} antwortet keine Tafflyn-Basis. Ist sie an und im selben Netz?" if not self.basis_da else "Die Verbindung zur Basis ist abgerissen"
                if neu != self.basis_fehler:
                    melde("Basis:", neu)
                self.basis_fehler = neu
                if isinstance(x, Abgelehnt):
                    pause = 300
            finally:
                self.basis_da = False
                if l:
                    l.schliessen()
            try:
                await asyncio.wait_for(self.neu_gekoppelt.wait(), pause)
                pause = 5
            except asyncio.TimeoutError:
                pause = min(pause * 2, 300)

    # ---------------------------------------------------------------- Suchen und Koppeln

    async def _suchen(self):
        self.suche = {"laeuft": True, "gefunden": None, "hinweis": ""}
        try:
            wo = suche.netze() if self.netze is None else self.netze
            l = await suche.suchen(wo, self.basis_port)
            hinweis = ""
            if not l:
                hinweis = "Hier antwortet keine Tafflyn-Basis. Ist sie an und im selben WLAN?"
                if suche.im_container():
                    hinweis = "openHop läuft in einem Container und sieht dein Heimnetz nicht. Trag unten die IP-Adresse der Basis ein oder starte den Container mit „network_mode: host“."
                elif not wo:
                    hinweis = "Dieser Rechner hat keine Adresse im Heimnetz. Trag unten die IP-Adresse der Basis ein."
            self.suche = {"laeuft": False, "gefunden": l, "hinweis": hinweis}
            melde("Suche im Netzwerk:", len(l), "Basis" if len(l) == 1 else "Basen")
        finally:
            self.suche["laeuft"] = False

    async def _koppeln(self, ip):
        self.klopfen = {"adresse": ip, "zahl": "", "fehler": ""}

        def zahl(z):
            self.klopfen["zahl"] = z
            melde("Die Basis", ip, "wartet auf die Bestätigung der Zahl")

        try:
            zugang = await anklopfen(ip, f"openHop auf {socket.gethostname()}", zahl, self.basis_port)
        except (OSError, EOFError, asyncio.TimeoutError, BasisFehler) as x:
            self.klopfen["fehler"] = str(x) if isinstance(x, BasisFehler) else f"Unter {ip} antwortet keine Tafflyn-Basis."
            self.letztes_nein[ip] = time.monotonic()
            melde("Koppeln:", self.klopfen["fehler"])
            return
        finally:
            self.klopfen["zahl"] = ""
        self.e.zugang, self.e.basis = zugang, ip
        einstellungen.aendern(self.pfad, basis=ip)
        einstellungen.kopplung_merken(zugang, self.pfad)
        self.lager.merke("rechner", next((b["name"] for b in self.suche["gefunden"] or [] if b["adresse"] == ip), ""))
        self.klopfen = {"adresse": "", "zahl": "", "fehler": ""}
        self.basis_fehler = ""
        melde("Gekoppelt mit der Basis", ip)
        self.neu_gekoppelt.set()

    def _beginne(self, was):
        if self.auftrag and not self.auftrag.done():
            self.auftrag.cancel()
        self.auftrag = asyncio.create_task(was)

    def _ruf(self, ip):
        """Eine Basis sucht gerade Module. Entscheiden muss ein Mensch, darum dürfen wir uns ungefragt melden"""
        if self.basis_da or (self.auftrag and not self.auftrag.done()) or time.monotonic() - self.letztes_nein.get(ip, -1e9) < RUHE_NACH_NEIN:
            return
        self._beginne(self._koppeln(ip))

    async def auftrag_schleife(self):
        """Die Seite des Plugins kann nur Einstellungen schreiben: Was sie will, steht dort unter „auftrag“"""
        alt = None
        while True:
            a = einstellungen.auftrag(self.pfad)
            if a and str(a["nr"]) != (self.lager.merke("auftrag") or ""):
                self.lager.merke("auftrag", a["nr"])
                # Nach dem Start gilt nur, was gerade erst angetippt wurde
                if alt is not None or abs(time.time() - a["nr"] / 1000) < 60:
                    if a["tu"] == "suchen":
                        self.klopfen = {"adresse": "", "zahl": "", "fehler": ""}
                        self._beginne(self._suchen())
                    elif a["tu"] == "koppeln":
                        self._beginne(self._koppeln(a["basis"]))
                    elif self.auftrag:
                        self.auftrag.cancel()
                        self.letztes_nein[self.klopfen["adresse"]] = time.monotonic()   # sonst holte uns der nächste Ruf zurück
                        self.klopfen = {"adresse": "", "zahl": "", "fehler": ""}
            alt = a or {}
            await asyncio.sleep(1)

    def beschreibung(self):
        return {
            "t": "modul", "v": 1, "art": "postweg", "name": "openHop-Post", "fw": __version__, "symbol": "brief",
            "kann": ["post"], "post": {"paket": INHALT_MAX, "lager": PLATZ, "knoten": self.funk.knoten},
            "felder": [
                {"k": "funk", "name": "openHop verbunden", "typ": "ja"},
                {"k": "aus", "name": "Wartet auf Versand", "typ": "zahl"},
                {"k": "ein", "name": "Wartet auf Abholung", "typ": "zahl"},
                {"k": "stunde", "name": "Gesendet, letzte Stunde", "typ": "zahl", "verlauf": True}],
            "einstellungen": [
                {"k": "senden", "name": "Über LoRa senden", "typ": "ja", "hilfe": "Aus sagt auch wartende Päckchen ab."},
                {"k": "je_stunde", "name": "Höchstens je Stunde", "typ": "zahl", "min": 1, "max": 200, "schritt": 1}]}

    def werte(self):
        return {"funk": self.funk_da, "aus": self.lager.zahl_aus(), "ein": self.lager.zahl_ein(), "stunde": self.lager.letzte_stunde()}

    async def _basis_beliefern(self, l):
        geschickt, werte, knoten = [], None, self.funk.knoten
        while True:
            self.fuer_basis.clear()
            if self.funk.knoten != knoten:      # openHop kam erst nach der Basis dazu
                knoten = self.funk.knoten
                await l.senden(self.beschreibung())
            for p in self.lager.zu_melden():
                await l.senden({"t": "post_stand", "nr": p["nr"], "teil": p["teil"], "stand": p["stand"]})
                self.lager.gemeldet(p["id"], p["stand"])
            # Was die Basis quittiert hat, ist aus dem Lager verschwunden und macht im Fenster Platz
            da = {p["lnr"] for p in self.lager.abzuholen(0, PLATZ)}
            geschickt = [n for n in geschickt if n in da]
            for p in self.lager.abzuholen(geschickt[-1] if geschickt else 0, FENSTER - len(geschickt)):
                await l.senden({"t": "post_da", "lnr": p["lnr"], "von": p["von"], "d": base64.b64encode(p["d"]).decode()})
                geschickt.append(p["lnr"])
            neu = self.werte()
            await l.senden({"t": "werte", "w": neu} if neu != werte else {"t": "lebt"})
            werte = neu
            await asyncio.sleep(0.5)
            try:
                await asyncio.wait_for(self.fuer_basis.wait(), 9)
            except asyncio.TimeoutError:
                pass

    async def _knoten_melden(self, l):
        """Knoten für die Karte: erst alle, dann nur wieder gehörte. Ältere Basen fragen nicht danach"""
        while True:
            o = next((o for o in self.lager.knoten() if self.gemeldet.get(o["id"]) != o["zeit"]), None) if self.karte else None
            if o:
                self.gemeldet[o["id"]] = o["zeit"]
                await l.senden({"t": "post_knoten"} | o)
            await asyncio.sleep(KNOTEN_ABSTAND)

    async def _basis_hoeren(self, l):
        while True:
            o = await l.lesen()
            t = o.get("t")
            if t == "post_ab":
                grund = self._auftrag(o)
                if grund:
                    await l.senden({"t": "post_stand", "nr": o.get("nr"), "teil": o.get("teil"), "stand": "gescheitert", "grund": grund})
            elif t == "post_ok" and type(o.get("lnr")) is int:
                self.lager.abgeholt(o["lnr"])
                self.fuer_basis.set()
                self.post_da.set()          # im Lager ist wieder Platz
            elif t == "post_freunde" and isinstance(o.get("knoten"), list):
                self._freunde_der_basis(o["knoten"])
                self.karte = o.get("karte") is True
                if not self.karte:          # fragt sie wieder, ist ein neuer Postkasten da und braucht alle
                    self.gemeldet = {}
            elif t == "setze" and isinstance(o.get("e"), dict):
                self._setze(o["e"])
                await l.senden({"t": "stand", "e": {"senden": self.e.senden, "je_stunde": self.e.je_stunde}})
            elif t == "rechner" and re.fullmatch(r"[a-z0-9-]{1,63}", str(o.get("rechner"))):
                self.lager.merke("rechner", o["rechner"])
                if self.e.basis.endswith(".local"):
                    self.e.basis = o["rechner"] + ".local"
                    einstellungen.aendern(self.pfad, basis=self.e.basis)
            elif t == "vergessen":
                melde("Die Basis hat das Plugin entfernt")
                self.e.zugang = None
                (self.ordner / "kopplung.json").unlink(missing_ok=True)
                self._freunde_der_basis([])
                return

    def _freunde_der_basis(self, liste):
        """Die Basis nennt immer alle ihre Freunde. Wer dort gelöscht ist, bekommt nichts mehr"""
        neu = sorted({k.lower() for k in liste if isinstance(k, str) and KNOTEN.fullmatch(k.lower())})[:FREUNDE_MAX]
        if neu == self.von_basis:
            return
        self.von_basis = neu
        self.lager.merke("freunde_basis", json.dumps(neu))
        self.lager.freunde_abgleichen(self.freunde)
        melde("Freunde der Basis:", len(neu))
        self.fuer_basis.set()
        self.zu_senden.set()                # legt neue Kontakte an

    def _auftrag(self, o):
        """Prüft und lagert ein Päckchen der Basis. Rückgabe: Grund der Ablehnung, leer = angenommen"""
        nr, teil, an = o.get("nr"), o.get("teil"), o.get("an")
        if not isinstance(nr, str) or not KENNUNG.fullmatch(nr) or type(teil) is not int or not 1 <= teil <= 99:
            return "Nummer fehlt"
        if not self.e.senden:
            return "Senden ist aus"
        if an not in self.freunde:
            return "Empfänger steht nicht unter Freunde"
        try:
            d = base64.b64decode(o.get("d") or "", validate=True)
        except (ValueError, TypeError):
            d = b""
        if not 0 < len(d) <= INHALT_MAX:
            return f"Inhalt muss 1 bis {INHALT_MAX} Byte haben"
        stand = self.lager.aufgeben("TP1:", nr, teil, an, d)
        if stand is None:
            return "Lager voll"
        self.lager.db.execute("UPDATE aus SET gemeldet=0 WHERE kopf='TP1:' AND nr=? AND teil=?", (nr, teil))
        self.fuer_basis.set()
        self.zu_senden.set()
        return ""

    def _setze(self, neu):
        gut = {}
        if type(neu.get("senden")) is bool:
            gut["senden"] = neu["senden"]
        if type(neu.get("je_stunde")) is int and 1 <= neu["je_stunde"] <= 200:
            gut["je_stunde"] = neu["je_stunde"]
        for k, w in gut.items():
            setattr(self.e, k, w)
        if gut:
            einstellungen.aendern(self.pfad, **gut)
        if not self.e.senden:
            self.lager.alles_absagen()
        self.fuer_basis.set()

    # ---------------------------------------------------------------- Ablauf

    def zustand(self):
        """Für die Statusseite. Ohne Kopplungscode und ohne Inhalte"""
        return {
            "version": __version__, "fehler": self.e.fehler, "senden": self.e.senden,
            "funk": {"verbunden": self.funk_da, "fehler": self.funk_fehler, "knoten": self.funk.knoten, "name": self.funk.name},
            "basis": {"gekoppelt": bool(self.e.zugang), "verbunden": self.basis_da, "fehler": self.basis_fehler,
                      "adresse": self.e.basis, "name": self.lager.merke("rechner") or ""},
            "suche": dict(self.suche), "koppeln": dict(self.klopfen),
            "wartet_versand": self.lager.zahl_aus(), "wartet_abholung": self.lager.zahl_ein(),
            "letzte_stunde": self.lager.letzte_stunde(), "je_stunde": self.e.je_stunde,
            "probe": self.probe_text, "verworfen": self.fremde, "freunde_basis": self.von_basis,
            "knoten": len(self.lager.knoten())}

    async def zustand_schleife(self):
        alt, runde = None, 0
        while True:
            neu = self.zustand()
            if neu != alt:
                einstellungen.schreiben(self.ordner / "runtime.json", neu)
                alt = neu
            if runde % 3600 == 0:
                self.lager.aufraeumen()
            runde += 1
            await asyncio.sleep(1)

    async def laufen(self):
        melde("Tafflyn-Post", __version__)
        for f in self.e.fehler:
            melde("Einstellungen:", f)
        if not self.e.senden:
            self.lager.alles_absagen()
        self.lager.freunde_abgleichen(self.freunde)
        if self.e.probe and self.e.probe not in self.freunde:
            self.e.fehler.append("Ein Probepäckchen geht nur an einen eingetragenen Freund")
            self.e.probe = ""
        # Je Eintrag unter „probe“ genau ein Probepäckchen, auch nach Neustarts
        if self.e.probe != (self.lager.merke("probe") or ""):
            self.lager.merke("probe", self.e.probe)
            if self.e.probe and self.e.senden:
                self.lager.aufgeben("TP0:", str(time.time_ns()), 1, self.e.probe, os.urandom(8))
        rufe = await suche.auf_rufe_hoeren(self._ruf)
        try:
            await asyncio.gather(self.zustand_schleife(), self.funk_schleife(), self.basis_schleife(), self.auftrag_schleife())
        finally:
            if self.auftrag:
                self.auftrag.cancel()
            if rufe:
                rufe.close()


async def _los(ordner):
    aufgabe = asyncio.create_task(Dienst(ordner).laufen())
    for s in (signal.SIGTERM, signal.SIGINT):
        asyncio.get_running_loop().add_signal_handler(s, aufgabe.cancel)
    try:
        await aufgabe
    except asyncio.CancelledError:
        melde("Beendet")


def main():
    asyncio.run(_los(os.environ["OPENHOP_PLUGIN_DATA"]))


if __name__ == "__main__":
    main()
