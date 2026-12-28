#!/usr/bin/env python3
"""Sammelt für ganz Deutschland, was es in der Umgebung einer Basis gibt: umgebung.py <Ziel.txt>
Jede Basis lädt die ganze Liste und sucht selbst heraus, was in ihrer Nähe liegt. So erfährt niemand, wo sie steht.

Quellen: Wochenmärkte aus OpenStreetMap (© OpenStreetMap-Mitwirkende, ODbL). Adressen der Gemeinden und Zeitungen aus Wikidata (CC0).
Auf den Seiten der Gemeinden sucht der Ablauf nach Feeds und Kalendern und merkt sich von Festen nur Name, Ort und Zeit. robots.txt gilt.

Zeilen, mit Tabulator getrennt, Breite und Länge auf 0,01 Grad:
  m Breite Länge Name Ort Regeln        Wochenmarkt. Regeln: „Wochentage,Wochen im Monat,ab MMTT,bis MMTT,von,bis[,von,bis]“ mit ; getrennt.
                                        Wochentage als Bits ab Montag, Wochen als Bits (1. bis 5., letzte = 32, 0 = jede), Zeiten in Minuten
  f Breite Länge Name Ort von bis       Stadtfest, Kirmes, Schützenfest … Zeiten in Sekunden seit 1970
  u Breite Länge Name Ort von bis       Karnevalsumzug
  g Breite Länge Name Adresse           Feed einer Gemeinde
  z Breite Länge Name Adresse           Feed einer Zeitung"""
import concurrent.futures, datetime, gzip, html, html.parser, json, re, sys, threading, time, urllib.error, urllib.parse, urllib.request, urllib.robotparser, xml.etree.ElementTree as ET, zoneinfo

AGENT = "umgebung-sammler/1.0"
B = zoneinfo.ZoneInfo("Europe/Berlin")
JETZT = datetime.datetime.now(B)
GRENZE = 1_500_000


def hole(url, daten=None, frist=15, max_=GRENZE):
    """(Adresse nach Umleitungen, Text) oder None"""
    try:
        r = urllib.request.Request(urllib.parse.quote(url, safe=":/?#[]@!$&'()*+,;=%~"), daten, {"User-Agent": AGENT, "Accept-Encoding": "gzip"})
        with urllib.request.urlopen(r, timeout=frist) as a:
            d = a.read(max_ + 1)
            if len(d) > max_:
                return None
            if a.headers.get("Content-Encoding") == "gzip":
                d = gzip.decompress(d)
            satz = a.headers.get_content_charset()
            if not satz:
                k = re.search(rb"""(?:charset|encoding)=["']?([\w-]+)""", d[:2000])
                satz = k.group(1).decode() if k else "utf-8"
            try:
                return a.url, d.decode(satz, "replace")
            except LookupError:
                return a.url, d.decode("utf-8", "replace")
    except (OSError, ValueError, EOFError, urllib.error.URLError, __import__("http.client").client.HTTPException):
        return None


def sauber(t, n=60):
    t = re.sub(r"\s+", " ", html.unescape(re.sub(r"<[^>]*>", " ", html.unescape(t or "")))).strip()
    t = "".join(c for c in t if c.isprintable())
    return t if len(t.encode()) <= n else t.encode()[:n].decode("utf-8", "ignore").rsplit(" ", 1)[0].rstrip(" ,;:-–(")


# ---------------------------------------------------------------- Öffnungszeiten aus OpenStreetMap
TAGE = {t: i for i, t in enumerate(("mo", "tu", "we", "th", "fr", "sa", "su"))}
MONATE = {m: i + 1 for i, m in enumerate(("jan", "feb", "mar", "apr", "may", "jun", "jul", "aug", "sep", "oct", "nov", "dec"))}
MON = "(?:" + "|".join(MONATE) + ")"
TAG = "(?:mo|tu|we|th|fr|sa|su)"
ZEIT = r"\d{1,2}:\d{2}\s*-\s*\d{1,2}:\d{2}"
REGEL = re.compile(rf"(?:({MON})(?:\s+(\d{{1,2}}))?(?:\s*-\s*({MON})(?:\s+(\d{{1,2}}))?)?\s*:?\s+)?({TAG}(?:\[[-\d,]+\])?(?:\s*[-,]\s*{TAG}(?:\[[-\d,]+\])?)*)\s+({ZEIT}(?:\s*,\s*{ZEIT})*)")


def regeln(t):
    """Öffnungszeiten in unsere Kurzform, None = nicht verstanden. Lieber weglassen als raten"""
    aus = []
    # „Mo 08:00-12:00, Sa 07:00-13:00“ meint dasselbe wie mit Strichpunkt
    t = re.sub(rf"(\d:\d\d)\s*,\s*(?={TAG}\b|{MON}\b)", r"\1; ", re.sub(r'"[^"]*"', "", t.lower()).replace("–", "-"))
    for r in filter(None, (x.strip() for x in t.split(";"))):
        if re.fullmatch(r"(ph|sh|ph,sh)(\s+(off|closed))", r):
            continue
        r = re.sub(r"\s*,\s*ph\b|\bph\s*,\s*", "", r)
        m = REGEL.fullmatch(r)
        if not m:
            return None
        a, at, b, bt, tage, zeiten = m.groups()
        von = MONATE[a] * 100 + int(at or 1) if a else 101
        bis = (MONATE[b] * 100 + int(bt or 31) if b else MONATE[a] * 100 + int(at or 31)) if a else 1231
        maske = wochen = 0
        for teil in re.split(r"\s*,\s*(?![-\d])", tage):
            k = re.fullmatch(rf"({TAG})(?:\[([-\d,]+)\])?(?:\s*-\s*({TAG}))?", teil)
            if not k or k[2] and k[3]:
                return None
            i = TAGE[k[1]]
            ende = TAGE[k[3]] if k[3] else i
            while True:
                maske |= 1 << i
                if i == ende:
                    break
                i = (i + 1) % 7
            w = 0
            for x in filter(None, (k[2] or "").split(",")):
                for y in range(int(x.split("-")[0]), int(x.split("-")[1]) + 1) if re.fullmatch(r"[1-5]-[1-5]", x) else [int(x)]:
                    if y != -1 and not 1 <= y <= 5:
                        return None
                    w |= 32 if y == -1 else 1 << y - 1
            if wochen and w != wochen or w and teil != tage and not wochen and maske != 1 << TAGE[k[1]]:
                return None
            wochen = w
        z = []
        for s in re.findall(r"(\d{1,2}):(\d{2})\s*-\s*(\d{1,2}):(\d{2})", zeiten):
            v, e = int(s[0]) * 60 + int(s[1]), int(s[2]) * 60 + int(s[3])
            if not v < e <= 1440:
                return None
            z += [v, e]
        if len(z) > 4:
            return None
        aus.append(",".join(map(str, [maske, wochen, von, bis, *z])))
    # Was fast täglich offen hat, ist eine Halle oder ein Laden und kein Wochenmarkt
    if not aus or len(aus) > 6 or bin(__import__("functools").reduce(lambda x, y: x | int(y.split(",")[0]), aus, 0)).count("1") > 4:
        return None
    return ";".join(aus)


OVERPASS = ("https://overpass-api.de/api/interpreter", "https://overpass.private.coffee/api/interpreter")
FRAGE = '[out:json][timeout:300];area["ISO3166-1"="DE"][admin_level=2]->.d;nwr(area.d)[amenity=marketplace][opening_hours];out center tags;'


def maerkte():
    for versuch in range(4):
        a = hole(OVERPASS[versuch % 2], urllib.parse.urlencode({"data": FRAGE}).encode(), 400, 40_000_000)
        if a and a[1].lstrip().startswith("{") and (e := json.loads(a[1]).get("elements")):
            break
        time.sleep(60)
    else:
        return None
    aus = []
    for x in e:
        t, p = x["tags"], x.get("center", x)
        r = regeln(t["opening_hours"])
        name = sauber(t.get("name"), 40)
        if not r or re.search(r"halle|floh|trödel|weihnacht|supermarkt|großmarkt", name, re.I):
            continue
        # „Marktplatz“ heißt der Ort, nicht der Markt
        if not re.search(r"markt(tag)?$", name, re.I):
            name = "Wochenmarkt"
        aus.append(("m", p["lat"], p["lon"], name, sauber(t.get("addr:city") or t.get("addr:suburb"), 40), r))
    return aus


# ---------------------------------------------------------------- Seiten der Gemeinden und Zeitungen
def wikidata(frage):
    for _ in range(4):
        a = hole("https://query.wikidata.org/sparql?" + urllib.parse.urlencode({"format": "json", "query": frage}), None, 90, 60_000_000)
        if a and a[1].lstrip().startswith("{"):
            aus = {}
            for z in json.loads(a[1])["results"]["bindings"]:
                m = re.fullmatch(r"Point\((-?[\d.]+) (-?[\d.]+)\)", z["ort"]["value"])
                if m and z["url"]["value"].startswith("http"):
                    aus.setdefault(z["url"]["value"], (float(m[2]), float(m[1]), sauber(z["name"]["value"], 50)))
            return aus
        time.sleep(30)
    return None


GEMEINDEN = """SELECT ?name ?ort ?url WHERE { ?g wdt:P439 ?k; wdt:P625 ?ort; wdt:P856 ?url; rdfs:label ?name. FILTER(LANG(?name)="de") FILTER NOT EXISTS { ?g wdt:P576 ?x } }"""
# Von selbst kommt nur in die Zeitung einer Basis, was über eine Gegend berichtet. Überregionales, Politik, Boulevard und Fachblätter gehören nicht in
# eine Welt für Kinder. Neue Namen trägt hier jemand ein, nachdem er sie gelesen hat
REGIONAL = set("""fuessenaktuell.de nordbayern.de nn.de saarbruecker-zeitung.de blick.de freiepresse.de wz.de wp.de waz.de ruhrnachrichten.de harzkurier.de maerkischer-bote.de
leineblitz.de braunschweiger-zeitung.de morgenpost.de weser-kurier.de abendblatt.de schwerin-lokal.de rendsburger.news kieler.news kronshagen.news eckernfoerder.news""".split())
ZEITUNGEN = """SELECT ?name ?ort ?url WHERE { ?z wdt:P31/wdt:P279* wd:Q11032; wdt:P17 wd:Q183; wdt:P856 ?url; rdfs:label ?name. { ?z wdt:P159 ?s } UNION { ?z wdt:P291 ?s }
 ?s wdt:P625 ?ort. FILTER(LANG(?name)="de") FILTER NOT EXISTS { ?z wdt:P576 ?x } FILTER NOT EXISTS { ?z wdt:P582 ?y } }"""


class Verweise(html.parser.HTMLParser):
    def __init__(self):
        super().__init__()
        self.feeds, self.links, self.ld, self.a, self.im = [], [], [], None, False

    def handle_starttag(self, tag, attr):
        a = dict(attr)
        if tag == "link" and "alternate" in (a.get("rel") or "") and re.search("rss|atom", a.get("type") or "") and a.get("href"):
            self.feeds.append((a["href"], a.get("title") or ""))
        elif tag == "a" and a.get("href"):
            self.a = [a["href"], a.get("title") or ""]
        elif tag == "script":
            self.im = a.get("type") == "application/ld+json"

    def handle_data(self, d):
        if self.a:
            self.a[1] += " " + d
        if self.im:
            self.ld.append(d)

    def handle_endtag(self, tag):
        if tag == "a" and self.a:
            self.links.append(tuple(self.a))
            self.a = None
        elif tag == "script":
            self.im = False


def verweise(seite):
    v = Verweise()
    try:
        v.feed(seite)
    except (AssertionError, ValueError):
        pass
    return v


FEST = re.compile(r"(stadt|altstadt|dorf|volks|schützen|straßen|strassen|stadtteil|wein|hafen|bürger|heimat|frühlings|herbst|markt|brunnen|park|orts|gemeinde|see|ufer|lichter)fest(e|es|tage|woche)?\b|\bkirmes|kirmes\b|kirchweih|\bkerwe|\bkerb\b|\bkärwa|\bkirtag|jahrmarkt|\brummel\b|schützen- und volksfest|\bdult\b|freimarkt|krammarkt", re.I)
ZUG = re.compile(r"(karneval|fasching|fastnacht|fasnacht|fasnet|rosenmontag|narren|tulpensonntag|nelkendienstag|veilchendienstag|kinderkarneval)[\w -]*(um)?zug\b|\bnarrensprung", re.I)
KEIN = re.compile(r"abgesagt|entfällt|sitzung|versammlung|anmeld|helfer|vorverkauf|ausschuss|sperrung|gesperrt|verkehr|rückblick|fotos|bilder|vorbereitung|treffen|ausstellung|vortrag|führung|gottesdienst|senioren|bewerb|ausschreibung|probe|workshop|absag|verschoben|ausflug|\bfahrt|planung|aufruf|auftritt|ratsch|schießen|gottesdienst|frühschoppen|gasthof|gasthaus|gaststätte|verein\b|vereins\b|kirchengemeinde|\bev\.|teilnahme|übung|andacht|\bspiel|spiel\b|spiele\b|feuerwehr|\bffw?\b|verkaufsoffen|auf- und abbau|aufbau|abbau", re.I)


def fest(name, von, bis, ganztags):
    """Zeile ohne Ort oder None. Von Festen bleiben nur Name und Zeit"""
    name = re.sub(r"\s*[\[(].*?[\])]", "", sauber((name or "").replace("\\", ""), 200))
    if len(name) > 36:
        name = re.split(r"\s+(?:mit|anschl\.?|um|am|in|durch|des|der|-|–|/|\|)\s", name)[0]
    name = re.sub(r"[\s,:–-]*\b(am|vom|von|bis|ab|den|der|ist)?[\s,:–-]*$", "", sauber(name, 48))
    art = "u" if ZUG.search(name) else "f" if FEST.search(name) else None
    if not art or KEIN.search(name) or not von:
        return None
    if von.tzinfo is None:
        von = von.replace(tzinfo=B)
    if bis is not None and bis.tzinfo is None:
        bis = bis.replace(tzinfo=B)
    von, bis = von.astimezone(B), bis and bis.astimezone(B)
    # Beginn um Mitternacht heißt: ohne Uhrzeit eingetragen
    if not ganztags and von.hour == von.minute == 0:
        ganztags = True
        if bis and bis.hour == bis.minute == 0 and bis > von:
            bis -= datetime.timedelta(days=1)
    if ganztags:
        von = von.replace(hour=10, minute=0)
        bis = (bis or von).replace(hour=23, minute=0)
    if bis is None or bis - von < datetime.timedelta(hours=2):
        bis = von + datetime.timedelta(hours=4)
        if bis.date() != von.date():
            bis = von.replace(hour=23, minute=59)
    # Dauerkalender und längst Vergangenes
    if bis < JETZT or von > JETZT + datetime.timedelta(days=400) or bis - von > datetime.timedelta(days=17 if art == "f" else 1):
        return None
    return art, name, int(von.timestamp()), int(bis.timestamp())


def icszeit(kopf, w):
    m = re.match(r"(\d{4})(\d\d)(\d\d)(?:T(\d\d)(\d\d)\d*(Z?))?", w)
    if not m:
        return None, True
    try:
        d = datetime.datetime(*map(int, m.group(1, 2, 3)), int(m[4] or 0), int(m[5] or 0), tzinfo=datetime.timezone.utc if m[6] else B)
    except ValueError:
        return None, True
    return d.astimezone(B), not m[4]


def ausIcs(t):
    aus = []
    for e in re.findall(r"BEGIN:VEVENT(.*?)END:VEVENT", re.sub(r"\r?\n[ \t]", "", t), re.S):
        f = {}
        for z in e.splitlines():
            k, _, w = z.partition(":")
            f.setdefault(k.split(";")[0].upper(), (k, w))
        if "SUMMARY" not in f or "DTSTART" not in f:
            continue
        von, ganz = icszeit(*f["DTSTART"])
        bis = icszeit(*f["DTEND"])[0] if "DTEND" in f else None
        if ganz and bis:
            bis -= datetime.timedelta(days=1)  # das Ende zählt bei ganzen Tagen nicht mit
        aus.append(fest(re.sub(r"\\([,;\\])", r"\1", f["SUMMARY"][1]), von, bis, ganz))
    return [x for x in aus if x]


DATUM = re.compile(r"\b(\d{1,2})\.(\d{1,2})\.(\d{4})\b(?:\D{0,12}?(\d{1,2})[:.](\d{2})\s*Uhr)?")


def deutsch(t):
    """Erstes und, bei „1.5.2027 bis 3.5.2027“, letztes Datum aus einem Text"""
    m = DATUM.search(t)
    if not m:
        return None, None, True
    try:
        von = datetime.datetime(int(m[3]), int(m[2]), int(m[1]), int(m[4] or 0), int(m[5] or 0))
        k = re.match(r"\s*(?:Uhr)?\s*(?:-|–|bis)\s*(?:zum\s*)?(\d{1,2})\.(\d{1,2})\.(\d{4})", t[m.end():])
        return von, datetime.datetime(int(k[3]), int(k[2]), int(k[1])) if k else None, not m[4] or bool(k)
    except ValueError:
        return None, None, True


def ausFeed(t):
    """(Alter des neuesten Eintrags in Tagen, Feste) oder None, wenn es kein Feed ist"""
    try:
        if "<!ENTITY" in t:
            return None
        w = ET.fromstring(t.encode() if not t.lstrip().startswith("<?xml") else re.sub(r"^\s*<\?xml.*?\?>", "", t, flags=re.S).encode())
    except ET.ParseError:
        return None
    if w.tag.rsplit("}")[-1].lower() not in ("rss", "feed", "rdf"):
        return None
    neu, aus = None, []
    for e in w.iter():
        if e.tag.rsplit("}")[-1] not in ("item", "entry"):
            continue
        f = {}
        for k in e:
            f.setdefault(k.tag.rsplit("}")[-1].lower(), k.text or "")
        z = f.get("pubdate") or f.get("updated") or f.get("published") or f.get("date") or ""
        try:
            d = datetime.datetime.fromisoformat(z.strip()) if z[:4].isdigit() else __import__("email.utils").utils.parsedate_to_datetime(z)
            d = d if d.tzinfo else d.replace(tzinfo=B)
            if d < JETZT + datetime.timedelta(days=1):
                neu = max(neu, d) if neu else d
        except (ValueError, TypeError, IndexError):
            pass
        von, bis, ganz = None, None, True
        try:
            if f.get("startdate"):
                von, ganz = datetime.datetime.fromisoformat(f["startdate"].strip()), len(f["startdate"].strip()) < 11
                bis = datetime.datetime.fromisoformat(f["enddate"].strip()) if f.get("enddate") else None
        except ValueError:
            von = None
        if not von:
            # Nur ein Datum im Titel ist sicher das des Festes. Im Text kann auch das Datum einer Meldung stehen
            von, bis, ganz = deutsch(sauber(f.get("title"), 400))
        aus.append(fest(DATUM.sub("", f.get("title", "")).strip(" ,:-–"), von, bis, ganz))
    return (JETZT - neu).days if neu else None, [x for x in aus if x]


def ausLd(teile):
    aus = []

    def geh(x):
        if isinstance(x, list):
            for y in x:
                geh(y)
        elif isinstance(x, dict):
            a = x.get("@type")
            if any(isinstance(y, str) and re.fullmatch(r"\w*(Event|Festival)", y) for y in (a if isinstance(a, list) else [a])) and isinstance(x.get("name"), str):
                try:
                    v = str(x.get("startDate") or "")
                    e = str(x.get("endDate") or "")
                    aus.append(fest(x["name"], datetime.datetime.fromisoformat(v), datetime.datetime.fromisoformat(e) if e else None, len(v) < 11))
                except ValueError:
                    pass
            for y in x.values():
                if isinstance(y, (list, dict)):
                    geh(y)

    for t in teile:
        try:
            geh(json.loads(t, strict=False))
        except (ValueError, RecursionError):
            pass
    return [x for x in aus if x]


def erlaubt(basis):
    r = urllib.robotparser.RobotFileParser()
    a = hole(urllib.parse.urljoin(basis, "/robots.txt"), None, 8, 200_000)
    r.parse(a[1].splitlines() if a and "<html" not in a[1][:500].lower() else [])
    return lambda u: r.can_fetch(AGENT, u)


def seite(url, gemeinde):
    """(Feed oder None, Feste) einer Webseite. Höchstens acht Abrufe"""
    darf = erlaubt(url)
    if not darf(url) or not (a := hole(url)):
        return None, []
    heim, text = a
    v = verweise(text)
    haus = urllib.parse.urlsplit(heim).hostname or ""
    voll = lambda h: urllib.parse.urldefrag(urllib.parse.urljoin(heim, h.strip().replace("webcal://", "https://")))[0]
    eigen = lambda u: u.startswith("http") and (urllib.parse.urlsplit(u).hostname or "").removeprefix("www.").endswith(haus.removeprefix("www."))
    feeds = [voll(h) for h, t in v.feeds if not re.search("kommentar|comment", t + h, re.I)]
    kalender, feste = [], []

    def sammle(v):
        feste.extend(ausLd(v.ld))
        for h, t in v.links:
            if re.search(r"^webcal:|\.ics\b|[?&/]ical\b|format=ical", h, re.I):
                kalender.append(voll(h))
            elif re.search(r"\brss\b|\.rss|/feed/?$|rss\.xml", h, re.I):
                feeds.append(voll(h))

    sammle(v)
    if gemeinde:
        for h, t in v.links:
            u = voll(h)
            if re.search(r"veranstaltung|termine|kalender|events?\b", t, re.I) and not re.search(r"müll|abfall|sitzung|rats", t, re.I) and eigen(u) and u != heim and darf(u):
                if b := hole(u):
                    w = verweise(b[1])
                    feeds += [urllib.parse.urljoin(b[0], h) for h, _ in w.feeds]
                    sammle(w)
                break
    gut = None
    for u in list(dict.fromkeys(feeds))[:3]:
        if eigen(u) and darf(u) and (b := hole(u)) and (f := ausFeed(b[1])):
            feste.extend(f[1])
            # In die Zeitung kommt nur, was verschlüsselt ist und noch gepflegt wird
            if not gut and f[0] is not None and f[0] < 60 and len(b[0]) < 200 and b[0].isascii() and not re.search(r"[\s\"<>\\]", b[0]) and not re.search("veranstaltung|termin|event|kalender", u, re.I):
                gut = re.sub("^http:", "https:", b[0]) if b[0].startswith("https:") or hole(re.sub("^http:", "https:", b[0])) else None
    if gemeinde:
        for u in list(dict.fromkeys(kalender))[:2]:
            if eigen(u) and darf(u) and (b := hole(u)):
                feste.extend(ausIcs(b[1]))
    return gut, feste


def ordne(feste):
    """[(Seite, Lage, Gemeinde, Art, Name, von, bis)] -> Zeilen. Mehrere Tage am Stück sind ein Fest, und mehrere Gemeinden teilen sich oft einen Kalender"""
    gruppen = {}
    for haus, lage, ort, a, n, v, b in feste:
        gruppen.setdefault((haus, a, n, v, b), set()).add((ort, lage))
    einzeln = {}
    for (haus, a, n, v, b), orte in sorted(gruppen.items()):
        eigene = [o for o in sorted(orte) if o[0] in n]
        ort, lage = (eigene or sorted(orte))[0]
        einzeln.setdefault((a, n, ort if eigene or len(orte) == 1 else "", lage), []).append((v, b))
    aus = set()
    for (a, n, ort, lage), zeiten in einzeln.items():
        l = []
        for v, b in sorted(zeiten):
            if a == "f" and l and v - l[-1][1] < 86400 and b - l[-1][0] < 17 * 86400:
                l[-1][1] = max(b, l[-1][1])
            else:
                l.append([v, b])
        aus |= {(a, *lage, n, ort, str(v), str(b)) for v, b in l}
    return aus


def main(ziel):
    m = maerkte()
    g, z = wikidata(GEMEINDEN), wikidata(ZEITUNGEN)
    print("Märkte", len(m or ()), "Gemeinden", len(g or ()), "Zeitungen", len(z or ()), flush=True)
    if not m or not g or not z:
        sys.exit("Eine Quelle antwortet nicht. Die alte Liste bleibt.")
    zeilen, feste_, fertig, schloss = [(*x[:1], f"{x[1]:.2f}", f"{x[2]:.2f}", *x[3:]) for x in m], [], [0], threading.Lock()

    def eine(x):
        art, url, (lat, lon, name) = x
        try:
            feed, feste = seite(url, art == "g")
        except Exception as e:  # eine kaputte Seite darf die anderen nicht aufhalten
            print("übersprungen:", type(e).__name__, flush=True)
            return
        with schloss:
            fertig[0] += 1
            if fertig[0] % 1000 == 0:
                print(fertig[0], "Seiten", flush=True)
            o = f"{lat:.2f}", f"{lon:.2f}"
            if feed:
                zeilen.append((art, *o, name, feed))
            if art == "g":
                feste_.extend((urllib.parse.urlsplit(url).hostname, o, name, *f) for f in set(feste))

    with concurrent.futures.ThreadPoolExecutor(96) as p:
        list(p.map(eine, [("z", u, w) for u, w in z.items() if (urllib.parse.urlsplit(u).hostname or "").removeprefix("www.") in REGIONAL] + [("g", u, w) for u, w in g.items()]))
    zeilen = sorted(set(zeilen) | ordne(feste_))
    with open(ziel, "w", encoding="utf-8") as f:
        f.write(f"Umgebung 1 {int(JETZT.timestamp())}\n# Märkte: OpenStreetMap-Mitwirkende, ODbL 1.0, openstreetmap.org/copyright. Adressen: Wikidata, CC0\n")
        f.writelines("\t".join(x) + "\n" for x in zeilen)
    print({a: sum(x[0] == a for x in zeilen) for a in "mfugz"})


if __name__ == "__main__":
    main(sys.argv[1])
