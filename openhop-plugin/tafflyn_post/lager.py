# Copyright (c) 2026 Daniel (GitHub: dhartmann1979). Alle Rechte vorbehalten. Siehe LICENSE.
"""Das Lager: Päckchen liegen in einer SQLite-Datei und überstehen Neustart und Stromausfall."""
import hashlib
import json
import sqlite3
import time

PLATZ = 500             # je Richtung
VERSUCHE = 3            # danach entscheidet die Basis, ob sie es später noch einmal gibt
PAUSEN = (60, 300)      # Sekunden nach dem ersten und zweiten Fehlversuch
VERFALL = 24 * 3600     # so lange wartet ein Päckchen höchstens auf den Versand
KNOTEN_MAX = 64         # MeshCore-Knoten für die Karte der Basis
KNOTEN_ALT = 14 * 24 * 3600
MERKEN = 8 * 24 * 3600  # Nummern und Prüfwerte gegen Doppeltes: länger als die 7 Tage, die die Basis es versucht

TABELLEN = """
CREATE TABLE IF NOT EXISTS aus(
  id INTEGER PRIMARY KEY AUTOINCREMENT, kopf TEXT, nr TEXT, teil INTEGER, an TEXT, d BLOB, zeit INTEGER,
  stand TEXT DEFAULT 'wartet', gemeldet INTEGER DEFAULT 0, versuche INTEGER DEFAULT 0,
  faellig REAL DEFAULT 0, erstellt REAL, UNIQUE(kopf, nr, teil));
CREATE TABLE IF NOT EXISTS ein(lnr INTEGER PRIMARY KEY AUTOINCREMENT, von TEXT, d BLOB, erstellt REAL);
CREATE TABLE IF NOT EXISTS gesehen(wert BLOB PRIMARY KEY, erstellt REAL);
CREATE TABLE IF NOT EXISTS sendungen(erstellt REAL);
CREATE TABLE IF NOT EXISTS knoten(id TEXT PRIMARY KEY, zeit INTEGER, o TEXT);
CREATE TABLE IF NOT EXISTS merkzettel(k TEXT PRIMARY KEY, w TEXT);
"""


class Lager:
    def __init__(self, pfad, uhr=time.time):
        self.uhr = uhr
        self.db = sqlite3.connect(pfad, isolation_level=None)
        self.db.row_factory = sqlite3.Row
        self.db.execute("PRAGMA synchronous=FULL")
        self.db.executescript(TABELLEN)

    def _eins(self, sql, *w):
        return self.db.execute(sql, w).fetchone()

    # ---- ausgehend

    def aufgeben(self, kopf, nr, teil, an, d):
        """Legt ein Päckchen zum Versand. Rückgabe: sein Stand, oder None, wenn das Lager voll ist"""
        alt = self._eins("SELECT id, stand, an, d, gemeldet FROM aus WHERE kopf=? AND nr=? AND teil=?", kopf, nr, teil)
        # Kennt die Basis den Ausgang schon und fragt trotzdem wieder, will sie das Päckchen wirklich noch einmal senden
        fertig = alt and alt["stand"] in ("angekommen", "gescheitert") and alt["gemeldet"]
        if alt and not fertig and (alt["an"], alt["d"]) == (an, d):
            return alt["stand"]
        if self.zahl_aus() >= PLATZ:
            return None
        if alt:
            self.db.execute("DELETE FROM aus WHERE id=?", (alt["id"],))
        # MeshCore verwirft Nachrichten, deren Zeit nicht neuer ist als die letzte
        zeit = max(int(self.uhr()), int(self.merke("zeit") or 0) + 1)
        self.merke("zeit", zeit)
        self.db.execute("INSERT INTO aus(kopf,nr,teil,an,d,zeit,erstellt) VALUES(?,?,?,?,?,?,?)", (kopf, nr, teil, an, d, zeit, self.uhr()))
        return "wartet"

    def zahl_aus(self):
        return self._eins("SELECT count(*) FROM aus WHERE stand IN ('wartet','gesendet')")[0]

    def naechstes(self):
        self.db.execute("UPDATE aus SET stand='gescheitert', gemeldet=0 WHERE stand IN ('wartet','gesendet') AND erstellt<?", (self.uhr() - VERFALL,))
        return self._eins("SELECT * FROM aus WHERE stand IN ('wartet','gesendet') AND faellig<=? ORDER BY id LIMIT 1", self.uhr())

    def gesendet(self, id):
        self.db.execute("UPDATE aus SET stand='gesendet', gemeldet=0, versuche=versuche+1 WHERE id=? AND stand!='angekommen'", (id,))
        self.db.execute("INSERT INTO sendungen VALUES(?)", (self.uhr(),))

    def angekommen(self, id):
        self.db.execute("UPDATE aus SET stand='angekommen', gemeldet=0 WHERE id=? AND stand!='angekommen'", (id,))

    def ohne_antwort(self, id):
        p = self._eins("SELECT * FROM aus WHERE id=?", id)
        if p is None or p["stand"] == "angekommen":
            return
        if p["versuche"] >= VERSUCHE:
            self.db.execute("UPDATE aus SET stand='gescheitert', gemeldet=0 WHERE id=?", (id,))
            return
        # Wer gerade nicht antwortet, bekommt auch die übrigen Päckchen erst später: spart Sendezeit
        wann = self.uhr() + PAUSEN[p["versuche"] - 1]
        self.db.execute("UPDATE aus SET faellig=max(faellig,?) WHERE an=? AND stand IN ('wartet','gesendet')", (wann, p["an"]))

    def alles_absagen(self):
        self.db.execute("UPDATE aus SET stand='gescheitert', gemeldet=0 WHERE stand IN ('wartet','gesendet')")

    def freunde_abgleichen(self, freunde):
        """Päckchen an gelöschte Freunde gehen nicht mehr hinaus"""
        for (an,) in self.db.execute("SELECT DISTINCT an FROM aus WHERE stand IN ('wartet','gesendet')").fetchall():
            if an not in freunde:
                self.db.execute("UPDATE aus SET stand='gescheitert', gemeldet=0 WHERE an=? AND stand IN ('wartet','gesendet')", (an,))

    def zu_melden(self):
        return self.db.execute("SELECT id, nr, teil, stand FROM aus WHERE gemeldet=0 AND kopf='TP1:' ORDER BY id LIMIT 50").fetchall()

    def gemeldet(self, id, stand):
        self.db.execute("UPDATE aus SET gemeldet=1 WHERE id=? AND stand=?", (id, stand))

    def letzte_stunde(self):
        return self._eins("SELECT count(*) FROM sendungen WHERE erstellt>?", self.uhr() - 3600)[0]

    def letzte_sendung(self):
        return self._eins("SELECT max(erstellt) FROM sendungen")[0] or 0

    def stand(self, id):
        z = self._eins("SELECT stand FROM aus WHERE id=?", id)
        return z[0] if z else "gescheitert"

    # ---- eingehend

    def zahl_ein(self):
        return self._eins("SELECT count(*) FROM ein")[0]

    def ist_neu(self, von, d):
        """Dasselbe Päckchen kommt mehrfach, wenn unterwegs nur die Bestätigung verloren ging"""
        wert = hashlib.sha256(von.encode() + d).digest()
        return self.db.execute("INSERT OR IGNORE INTO gesehen VALUES(?,?)", (wert, self.uhr())).rowcount == 1

    def einlagern(self, von, d):
        self.db.execute("BEGIN")
        try:
            neu = self.ist_neu(von, d)
            if neu:
                self.db.execute("INSERT INTO ein(von,d,erstellt) VALUES(?,?,?)", (von, d, self.uhr()))
            self.db.execute("COMMIT")
            return neu
        except BaseException:
            self.db.execute("ROLLBACK")
            raise

    def abzuholen(self, nach, anzahl):
        return self.db.execute("SELECT * FROM ein WHERE lnr>? ORDER BY lnr LIMIT ?", (nach, anzahl)).fetchall()

    def abgeholt(self, lnr):
        self.db.execute("DELETE FROM ein WHERE lnr=?", (lnr,))

    # ---- MeshCore-Knoten

    def knoten_merken(self, o):
        self.db.execute("INSERT OR REPLACE INTO knoten VALUES(?,?,?)", (o["id"], int(self.uhr()), json.dumps(o)))
        self.db.execute("DELETE FROM knoten WHERE id NOT IN (SELECT id FROM knoten ORDER BY zeit DESC, rowid DESC LIMIT ?)", (KNOTEN_MAX,))

    def knoten(self):
        """Zuletzt gehörte zuerst"""
        return [json.loads(z["o"]) | {"zeit": z["zeit"]} for z in
                self.db.execute("SELECT * FROM knoten WHERE zeit>? ORDER BY zeit DESC, rowid DESC", (self.uhr() - KNOTEN_ALT,))]

    # ---- Sonstiges

    def merke(self, k, w=None):
        if w is None:
            z = self._eins("SELECT w FROM merkzettel WHERE k=?", k)
            return z[0] if z else None
        self.db.execute("INSERT OR REPLACE INTO merkzettel VALUES(?,?)", (k, str(w)))

    def aufraeumen(self):
        alt = self.uhr() - MERKEN
        self.db.execute("DELETE FROM aus WHERE stand IN ('angekommen','gescheitert') AND erstellt<?", (alt,))
        self.db.execute("DELETE FROM gesehen WHERE erstellt<?", (alt,))
        self.db.execute("DELETE FROM knoten WHERE zeit<?", (self.uhr() - KNOTEN_ALT,))
        self.db.execute("DELETE FROM sendungen WHERE erstellt<?", (self.uhr() - 3600,))
