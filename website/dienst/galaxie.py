#!/usr/bin/env python3
# Copyright (c) 2026 Daniel (GitHub: dhartmann1979). Alle Rechte vorbehalten.
"""Die Galaxiekarte: nimmt Meldungen der Basen an und schreibt einmal am Tag die fertige Karte für die Website.
  galaxie.py                  der Dienst selbst, nur auf 127.0.0.1. Nach außen bringt ihn der Webserver als /galaxie/v1
  galaxie.py stand            wie viele Sterne es gibt
  galaxie.py sperren NAME     nimmt einen Stern herunter, seine Basis kann ihn nicht wieder anzünden

Was gespeichert wird: Fingerabdruck des Schlüssels, Gegend, Stufe der Anzahl, die Tage der ersten und letzten Meldung, Fassung der
Einwilligung und was der Server selbst auslost (Name, Wahrzeichen, Platz). Internetadressen nie, auch nicht im Protokoll."""
import datetime, hashlib, hmac, http.server, ipaddress, json, os, pathlib, random, re, sqlite3, sys, threading, time
from cryptography.exceptions import InvalidSignature
from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PublicKey

ORDNER = pathlib.Path(os.environ.get("GALAXIE_DATEN", "/var/lib/tafflyns-galaxie"))
KARTE = pathlib.Path(os.environ.get("GALAXIE_KARTE", "/var/www/tafflyns-website/galaxie")) / "galaxie.json"
PORT = 8438
GEGENDEN = "SH HH MV HB NI BE BB ST NW HE TH SN RP SL BW BY AT CH".split()
AB = 5                  # so viele Sterne braucht eine Gegend, bevor einzelne zu sehen sind
TAGE = 30               # ohne Meldung erlischt ein Stern
SPERRE = 365            # so lange bleibt der Fingerabdruck eines gesperrten Sterns
UHR = 600               # so weit darf die Uhr einer Basis danebenliegen, in Sekunden
MEHR = 20000            # mehr Sterne nimmt der Dienst nicht an
NEU_TAG = 500           # neue Sterne am Tag, von allen zusammen
NEU_ADRESSE = 3         # und von einer Internetadresse
WESEN = 18              # 0 Tafflyn, sonst Tierart + 1 aus erbe.hpp
VORN = """Moos Farn Tau Mond Nebel Silber Honig Wald Wiesen Kiesel Bernstein Morgen Abend Winter Sommer Regen Wolken Birken Eichen Kupfer
Glimmer Samt Zimt Beeren Distel Efeu Feder Fluss Frost Garten Hasel Heide Himmel Kastanien Klee Laternen Linden Mohn Muschel Nacht
Perlen Pilz Quell Rosen Salbei Schilf Schnee Seiden Sonnen Stein Tannen Traum Veilchen Wander Weiden Wind Wurzel Zauber Zwielicht Ahorn""".split()
HINTEN = """funkel licht schein stern glanz blick hort nest traum winkel tal quell hauch klang tanz flug ruf pfad garten auge
feuer kern schimmer zauber wiege bogen fels grund heim lied perle spur steg teich tor ufer wacht werft wipfel zelt""".split()
FORM = re.compile(r"[0-9a-f]{64}"), re.compile(r"[0-9a-f]{128}")


def heute():
    return datetime.datetime.now(datetime.timezone.utc).date().toordinal()


def jahreszeit(tag):
    d = datetime.date.fromordinal(tag)
    j, z = d.year, (d.month % 12) // 3
    return f"{('Winter', 'Frühling', 'Sommer', 'Herbst')[z]} {j - (d.month < 3)}"  # der Januar gehört zum Winter des Vorjahrs


def auftrag(was, k, z, g="", n=0, e=0):
    """Das unterschreibt die Basis, siehe pi/module/galaxie.cpp"""
    return f"tafflyns-galaxie 1\n{was}\n{k}\n{z}\n{g}\n{n}\n{e}".encode()


class Fehler(Exception):
    def __init__(self, status, was):
        self.status, self.was = status, was


class Galaxie:
    def __init__(self):
        self.schloss = threading.Lock()
        self.db = sqlite3.connect(ORDNER / "galaxie.db", timeout=20, check_same_thread=False, isolation_level=None)
        self.db.execute("PRAGMA secure_delete=ON")  # Gelöschtes wird überschrieben
        # tag und zuletzt sind Tage, keine Uhrzeiten: Niemand soll sehen, wann bei wem etwas läuft
        self.db.execute("""CREATE TABLE IF NOT EXISTS stern(schluessel BLOB PRIMARY KEY, name TEXT UNIQUE, gegend TEXT, stufe INT, wesen INT,
            x REAL, y REAL, tag INT, zuletzt INT, einwilligung INT, sichtbar INT) WITHOUT ROWID""")
        self.db.execute("CREATE TABLE IF NOT EXISTS gesperrt(schluessel BLOB PRIMARY KEY, tag INT) WITHOUT ROWID")
        self.db.execute("CREATE TABLE IF NOT EXISTS stand(karte INT)")
        self.start = int(time.time())
        self.gehoert = {}  # letzte Meldung je Stern, nur solange sie noch einmal gelten könnte: Abgelauschtes zündet nichts wieder an
        self.salz, self.adressen, self.neu, self.tag = b"", {}, 0, 0

    # ---- Meldungen
    def tagwechsel(self):
        if self.tag != heute():
            self.tag, self.salz, self.adressen, self.neu = heute(), os.urandom(32), {}, 0

    def neuer(self, adresse):
        """Zählt neue Sterne. Die Adresse steht nur verfremdet im Arbeitsspeicher, einen Tag lang"""
        self.tagwechsel()
        if ":" in adresse:  # IPv6: Ein Anschluss hat viele Adressen
            try:
                adresse = str(ipaddress.ip_network((adresse, 56), strict=False))
            except ValueError:
                adresse = ""
        a = hmac.digest(self.salz, adresse.encode(), "sha256")[:8]
        if self.adressen.get(a, 0) >= NEU_ADRESSE or self.neu >= NEU_TAG:
            raise Fehler(429, "viele")
        if self.db.execute("SELECT count(*) FROM stern").fetchone()[0] >= MEHR:
            raise Fehler(503, "voll")
        return a

    def name(self):
        w = random.SystemRandom()
        for i in range(400):
            v, h = w.choice(VORN), w.choice(HINTEN)
            n = v + h + (f" {w.randint(2, 99)}" if i > 40 else "")
            if v.lower() != h and not self.db.execute("SELECT 1 FROM stern WHERE name=?", (n,)).fetchone():
                return n
        raise Fehler(503, "voll")

    def nimm(self, d, adresse):
        """Gibt zurück, was über den Stern gespeichert ist, None = nichts"""
        if not isinstance(d, dict) or set(d) != {"was", "k", "z", "g", "n", "e", "u"}:
            raise Fehler(400, "form")
        was, k, z, g, n, e, u = (d[x] for x in ("was", "k", "z", "g", "n", "e", "u"))
        if was not in ("melden", "loeschen") or type(z) is not int or type(n) is not int or type(e) is not int or not all(isinstance(x, str) for x in (k, g, u)):
            raise Fehler(400, "form")
        if not FORM[0].fullmatch(k) or not FORM[1].fullmatch(u):
            raise Fehler(400, "form")
        if was == "melden" and (g not in GEGENDEN or not 0 <= n <= 3 or not 1 <= e <= 99):
            raise Fehler(400, "form")
        jetzt = int(time.time())
        if abs(jetzt - z) > UHR:
            raise Fehler(409, "uhr")
        try:
            Ed25519PublicKey.from_public_bytes(bytes.fromhex(k)).verify(bytes.fromhex(u), auftrag(was, k, z, g, n, e))
        except (InvalidSignature, ValueError):
            raise Fehler(403, "schluessel")
        s = hashlib.sha256(bytes.fromhex(k)).digest()
        with self.schloss:
            self.gehoert = {a: b for a, b in self.gehoert.items() if jetzt - b <= UHR}
            if z <= self.gehoert.get(s, self.start):
                raise Fehler(409, "gleich")
            if was == "loeschen":
                self.gehoert[s] = z
                if self.db.execute("DELETE FROM stern WHERE schluessel=?", (s,)).rowcount:
                    self.schreibe()  # sofort, nicht erst morgen
                return None
            if self.db.execute("SELECT 1 FROM gesperrt WHERE schluessel=?", (s,)).fetchone():
                raise Fehler(403, "gesperrt")
            alt = self.db.execute("SELECT gegend FROM stern WHERE schluessel=?", (s,)).fetchone()
            if not alt:
                a, w = self.neuer(adresse), random.SystemRandom()
                self.db.execute("INSERT INTO stern VALUES(?,?,?,?,?,?,?,?,?,?,0)", (s, self.name(), g, n, w.randrange(WESEN), w.random(), w.random(), heute(), heute(), e))
                self.adressen[a] = self.adressen.get(a, 0) + 1
                self.neu += 1
            else:  # in einer anderen Gegend erscheint er wie ein neuer erst morgen
                self.db.execute("UPDATE stern SET gegend=?, stufe=?, zuletzt=?, einwilligung=?, sichtbar=sichtbar AND gegend=? WHERE schluessel=?", (g, n, heute(), e, g, s))
                if alt[0] != g:
                    self.schreibe()
            self.gehoert[s] = z
            return self.auskunft(s)

    def auskunft(self, s):
        name, g, n, w, tag, zuletzt, e, da = self.db.execute("SELECT name, gegend, stufe, wesen, tag, zuletzt, einwilligung, sichtbar FROM stern WHERE schluessel=?", (s,)).fetchone()
        t = lambda x: datetime.date.fromordinal(x).isoformat()
        return {"name": name, "gegend": g, "stufe": n, "wesen": w, "seit": t(tag), "zuletzt": t(zuletzt), "einwilligung": e, "sichtbar": bool(da)}

    # ---- Karte
    def schreibe(self):
        """Nur, was alle sehen dürfen. Die Reihenfolge ist die der Namen, sie verrät nicht, wer zuerst da war"""
        karte = {}
        for g, in self.db.execute("SELECT gegend FROM stern WHERE sichtbar GROUP BY gegend HAVING count(*)>=?", (AB,)).fetchall():
            l = self.db.execute("SELECT name, stufe, wesen, tag, x, y FROM stern WHERE sichtbar AND gegend=? ORDER BY name", (g,))
            karte[g] = [[n, s, w, jahreszeit(t), round(x, 3), round(y, 3)] for n, s, w, t, x, y in l]
        neu = KARTE.with_suffix(".neu")
        neu.write_text(json.dumps({"stand": datetime.date.fromordinal(heute()).isoformat(), "gegenden": karte}, ensure_ascii=False, separators=(",", ":")), encoding="utf-8")
        os.chmod(neu, 0o644)
        os.replace(neu, KARTE)

    def taeglich(self):
        with self.schloss:
            self.tagwechsel()
            t = heute()
            if KARTE.exists() and (self.db.execute("SELECT karte FROM stand").fetchone() or [0])[0] == t:
                return
            self.db.execute("DELETE FROM stern WHERE zuletzt<?", (t - TAGE,))
            self.db.execute("DELETE FROM gesperrt WHERE tag<?", (t - SPERRE,))
            self.db.execute("UPDATE stern SET sichtbar=1")
            self.schreibe()
            self.db.execute("DELETE FROM stand")
            self.db.execute("INSERT INTO stand VALUES(?)", (t,))

    def sperren(self, name):
        with self.schloss:
            r = self.db.execute("SELECT schluessel FROM stern WHERE name=? COLLATE NOCASE", (name,)).fetchone()
            if not r:
                return False
            self.db.execute("INSERT OR REPLACE INTO gesperrt VALUES(?,?)", (r[0], heute()))
            self.db.execute("DELETE FROM stern WHERE schluessel=?", r)
            self.schreibe()
            return True


class Anfrage(http.server.BaseHTTPRequestHandler):
    timeout = 10
    plaetze = threading.BoundedSemaphore(24)
    server_version, sys_version = "galaxie", ""

    def log_message(self, *a):
        pass

    def antworte(self, status, d):
        b = json.dumps(d, ensure_ascii=False).encode()
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(b)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(b)

    def do_POST(self):
        if not self.plaetze.acquire(timeout=5):
            return self.antworte(503, {"fehler": "voll"})
        try:
            if self.path != "/galaxie/v1" or self.headers.get("Origin"):  # nur Basen, keine fremden Webseiten
                raise Fehler(403, "browser")
            l = self.headers.get("Content-Length", "")
            if not l.isascii() or not l.isdigit() or not 0 < int(l) <= 1024:
                raise Fehler(400, "form")
            try:
                d = json.loads(self.rfile.read(int(l)))
            except (ValueError, RecursionError):
                raise Fehler(400, "form")
            # Der letzte Eintrag stammt vom eigenen Webserver, alles davor kann erfunden sein
            adresse = self.headers.get("X-Forwarded-For", "").split(",")[-1].strip()
            self.antworte(200, {"stern": self.server.galaxie.nimm(d, adresse)})
        except Fehler as f:
            self.antworte(f.status, {"fehler": f.was})
        except OSError:
            self.close_connection = True
        finally:
            self.plaetze.release()


class Server(http.server.ThreadingHTTPServer):
    daemon_threads, request_queue_size = True, 64

    def handle_error(self, anfrage, adresse):  # ohne Adresse und Inhalt
        print("Fehler:", sys.exc_info()[0].__name__, file=sys.stderr, flush=True)


def dienst():
    s = Server(("127.0.0.1", PORT), Anfrage)
    s.galaxie = Galaxie()
    s.galaxie.taeglich()

    def uhrwerk():
        while True:
            time.sleep(300)
            try:
                s.galaxie.taeglich()
            except (sqlite3.Error, OSError) as f:
                print("Karte nicht geschrieben:", type(f).__name__, file=sys.stderr, flush=True)
    threading.Thread(target=uhrwerk, daemon=True).start()
    s.serve_forever()


if __name__ == "__main__":
    os.umask(0o027)
    if sys.argv[1:] == ["stand"]:
        g = Galaxie()
        for n, z in g.db.execute("SELECT gegend, count(*) FROM stern GROUP BY gegend ORDER BY 2 DESC"):
            print(f"{n}  {z}")
        print("Sterne zusammen:", g.db.execute("SELECT count(*) FROM stern").fetchone()[0])
    elif sys.argv[1:2] == ["sperren"] and len(sys.argv) > 2:
        gut = Galaxie().sperren(" ".join(sys.argv[2:]))
        print("Der Stern ist weg und bleibt gesperrt." if gut else "Diesen Stern gibt es nicht.")
        sys.exit(not gut)
    elif sys.argv[1:]:
        sys.exit(__doc__)
    else:
        dienst()
