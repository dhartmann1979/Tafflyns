// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Füttert alles, was fremde Daten liest, mit Unsinn (libFuzzer). Nichts darf abstürzen, daneben schreiben oder hängen. Siehe unsinn.sh. ZIEL=<Name> wählt den Leser
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include "../mesh/aprs.h"
#include "../mesh/openhopsuche.h"
#include "../mesh/tafflynmesh.h"
#include "../sprache/ton.h"
#include "dlna.h"
#include "echo.h"
#include "etikett.h"
#include "filmbau.h"
#include "flugzeuge.h"
#include "galaxie.h"
#include "guss.h"
#include "highlights.h"
#include "radio.h"
#include "smb.h"
#include "streaming.h"
#include "tresor.h"
#include "umgebung.h"
#include "xmltext.h"
#include "nachschlagen.h"
#include "zeitung.h"

// Die Uhr läuft bei jedem Blick weiter, so enden auch alle Fristen. Sie steht hinter dem Überlauf von 32 Bit (49,7 Tage)
static unsigned long s_ms = 5000000000ul;
namespace plattform {
void zufall(uint8_t* z, size_t n) { static uint8_t v = 1; while (n--) *z++ = v = static_cast<uint8_t>(v * 5 + 3); }
uint32_t uhrzeit() { return 1798380000; }
unsigned long ms() { return s_ms += 7; }
void warte(uint32_t m) { s_ms += m; }
}  // namespace plattform
namespace tafflynmesh {
unsigned long ms() { return s_ms; }
uint32_t pakete() { return 0; }
size_t paketMelden(uint32_t, char*, size_t) { return 0; }
size_t zustandMelden(char*, size_t, bool) { return 0; }
const char* name() { return "Prüfer"; }
const char* kennung() { return "AABBCCDDEEFF00112233445566778899AABBCCDDEEFF00112233445566778899"; }
const char* kurz() { return "AABBCCDD"; }
bool unterschrift(const char*, char*, size_t) { return false; }
uint32_t sendedauer(int) { return 100; }
int stationen() { return 0; }
Station station(int) { return {}; }
Ich ich() { return {}; }
Tag tag(uint32_t) { return {}; }
}  // namespace tafflynmesh

struct Daten {
  const uint8_t* d; size_t n, i = 0;
  uint32_t zahl(int b) { uint32_t v = 0; while (b--) v = v << 8 | (i < n ? d[i++] : 0); return v; }
  size_t rest() const { return n - i; }
};
// Schickt die Daten in Happen, erst den festen Vorspann
struct Netz : Netzleitung {
  std::string s; size_t i = 0; bool auf = false; unsigned happen = 1;
  bool verbinde(const char*, uint16_t) override { return auf = true; }
  bool verbunden() override { return auf; }
  int lies(uint8_t* z, int max) override {
    if (i >= s.size()) return auf = false, 0;
    size_t k = 1 + (happen = happen * 13 + 7) % 900;
    if (k > s.size() - i) k = s.size() - i;
    if (k > static_cast<size_t>(max)) k = static_cast<size_t>(max);
    memcpy(z, s.data() + i, k), i += k;
    return static_cast<int>(k);
  }
  bool schreibe(const uint8_t*, int) override { return auf; }
  void trenne() override { auf = false; }
};
// Eine NAS: Kopf und Nummer stimmen immer, der Rest ist Unsinn. Je Antwort zwei Byte Länge, eins für den Status
struct Nas : Netzleitung {
  Daten& q; std::vector<uint8_t> a; size_t i = 0; bool auf = false;
  explicit Nas(Daten& d) : q(d) {}
  bool verbinde(const char*, uint16_t) override { a.clear(), i = 0; return auf = q.rest() > 0; }
  bool verbunden() override { return auf; }
  int lies(uint8_t* z, int max) override {
    if (i >= a.size()) return auf = false, 0;
    const size_t k = static_cast<size_t>(max) < a.size() - i ? static_cast<size_t>(max) : a.size() - i;
    memcpy(z, a.data() + i, k), i += k;
    return static_cast<int>(k);
  }
  bool schreibe(const uint8_t* d, int n) override {
    if (!auf || !q.rest()) return auf = false;
    static const uint32_t kStatus[] = {0, 0, 0, 0xC0000016, 0xC0000016, 0x80000006, 0xC0000011, 0xC0000022};
    if (d[0] == 0x81) { a.assign({0x82, 0, 0, 0}), i = 0; return true; }
    const bool alt = d[4] == 0xFF;
    size_t l = q.zahl(2) % 3000;
    const uint32_t st = kStatus[q.zahl(1) & 7];
    if (l > q.rest()) l = q.rest();
    const size_t kopf = alt ? 32 : 64;
    std::vector<uint8_t> p(d + 4, d + 4 + kopf);
    (void) n;
    for (int k = 0; k < 4; ++k) p[(alt ? 5u : 8u) + static_cast<size_t>(k)] = static_cast<uint8_t>(st >> 8 * k);
    if (alt) p[10] |= 0, p[11] |= 0x40;
    p.insert(p.end(), q.d + q.i, q.d + q.i + l), q.i += l;
    if (!(l % 5)) memcpy(&p[alt ? 28 : 40], "\1\2", 2);
    a.assign({0, static_cast<uint8_t>(p.size() >> 16), static_cast<uint8_t>(p.size() >> 8), static_cast<uint8_t>(p.size())});
    a.insert(a.end(), p.begin(), p.end()), i = 0;
    return true;
  }
  void trenne() override { auf = false; }
};
struct Rolle : Filmrolle { const uint8_t* d; Rolle(const uint8_t* p, size_t n) : d(p) { groesse = n; } size_t lies(uint64_t ab, void* z, size_t n) override { if (ab >= groesse) return 0; if (n > groesse - ab) n = static_cast<size_t>(groesse - ab); memcpy(z, d + ab, n); return n; } };
struct Lied : Quelle { const uint8_t* d; Lied(const uint8_t* p, size_t n) : d(p) { groesse = static_cast<uint32_t>(n); } size_t lies(uint32_t ab, void* z, size_t n) override { if (ab >= groesse) return 0; if (n > groesse - ab) n = groesse - ab; memcpy(z, d + ab, n); return n; } };

static char p[1 << 16], aus[1 << 17];
static const char kGut[] = "HTTP/1.1 200 OK\r\n\r\n";
static const Wetter::Ort& ort() { static Wetter::Ort o; strcpy(o.breite, "50.66"), strcpy(o.laenge, "6.79"), strcpy(o.name, "Euskirchen"); return o; }
static void alles(const Json& j, int tiefe) {
  char z[40];
  j.text(z, sizeof z), j.roh(z, sizeof z), j.name(z, sizeof z), j.zahl(), j.ist("a"), (void) j["a"], (void) j[3];
  if (tiefe > 6) return;
  int n = 0;
  for (Json k = j.erstes(); k && n < 30; k = k.weiter(), ++n) alles(k, tiefe + 1);
  for (Json k = j[0]; k && n < 60; k = k.weiter(), ++n) alles(k, tiefe + 1);
}
// Mehrere Antworten hintereinander: Jede Verbindung bekommt die nächste. Getrennt durch 0xFF
struct Antworten : Netz {
  const uint8_t* d; size_t n, o = 0;
  Antworten(const uint8_t* q, size_t l) : d(q), n(l) {}
  bool verbinde(const char*, uint16_t) override {
    s = kGut, i = 0;
    while (o < n && d[o] != 0xFF) s += static_cast<char>(d[o++]);
    if (o < n) ++o;
    return auf = true;
  }
};

static void text(const std::string& z, const uint8_t* d, size_t n) {
  std::vector<char> k(d, d + n);
  k.push_back(0);
  if (z == "json") alles(Json(k.data()), 0);
  else if (z == "zeitung") { static Zeitung zg; Zeitung::Quelle q; strcpy(q.url, "https://www.zeitung.example/seite/"); char f[Zeitung::kUrl]; zg.lies(q, k.data(), 1798380000, f); }
  else if (z == "artikel") {
    static Nachschlag na; char a[Nachschlag::kText + 1];
    for (uint8_t t = 0; t < Nachschlag::kThemen; ++t) { std::vector<char> c = k; if (Nachschlag::aus(t, n & 1 ? "Kochbuch/ Brot" : "Igel", c.data(), static_cast<uint32_t>(n), a) && strlen(a) > Nachschlag::kText) abort(); }
    na.lies(k.data()); Schreiber s{aus, sizeof aus}; na.json(s);
    if (n < Zeitung::kTitel) { Nachschlag::schlagzeile(k.data(), k.data(), a); if (strlen(a) > Nachschlag::kText) abort(); }
  }
  else if (z == "worte") {
    char a[Zeitung::kUrl], b[60];
    Zeitung::adresse(k.data(), a, sizeof a), Zeitung::zeit(k.data()), senderbild::taugt(k.data()), senderbild::art(k.data());
    zwischen(k.data(), "<a>", "</a>", b, sizeof b), YouTube::lies(k.data(), b, sizeof b), Wetter::gradzahl(k.data(), 90), kopiere(b, sizeof b, k.data()), lied(b, k.data());
    { SmbZiel s; s.lies(k.data()); }
    { Galaxie g; g.lies(k.data()); }
    { Flugzeuge g; g.lies(k.data()); }
    { Filmname f; filmname(k.data(), &f), staffelordner(k.data()), filmart(k.data()); }
    { static uint32_t i[64]; kennungen(k.data(), i, 64); }
    if (n < Zeitung::kTitel) Zeitung::fuerKinder(k.data());
    std::vector<char> c = k;
    entxml(c.data()), Zeitung::klartext(k.data());
  }
  else if (z == "umgebung") { static Umgebung u; u.lies(k.data(), ort(), 1798380000); Schreiber s{aus, sizeof aus}; u.json(s); }
  else if (z == "film") { Rolle r(d, n); Filmbau b; filmbau(r, "a.mkv", &b); formatname(b.bild); }
  else if (z == "blatt") { Filmblatt b; filmblatt(k.data(), n, &b); }
  else if (z == "lied") { Lied l(d, n); Etikett e; etikett(l, &e); Mp3Bau b; if (mp3bau(l, &b)) for (uint32_t i = 0; i < 200; ++i) b.stelle(b.rahmen / 200 * i); }
  else if (z == "tresor") {
    if (tresor::pruefe(d, n) == tresor::Was::Gut) for (tresor::Leser l{d}; l.naechste();) tresor::erlaubt(l.name);
  }
  else if (z == "ton") { static int16_t t[20000]; wavNach16k(d, n, t, 20000); }
  else if (z == "suche") {  // mDNS und SSDP
    char w[64]; Box b[8];
    openhopsuche::antwort(d, n, w, sizeof w), Guss::finde(d, n, "192.168.178.20", b, 8), Dlna::antwort(k.data(), aus, 128);
    Netz t; t.s.assign(k.data(), n);
    openhopsuche::istOpenHop(t, "192.168.178.9", w, sizeof w);
  }
}
static void netz(const std::string& z, const uint8_t* d, size_t n) {
  if (z == "http") { Netz t; t.s.assign(reinterpret_cast<const char*>(d), n); static Http* h; delete h; h = new Http(t); size_t l; char w[100]; h->ruf("GET", "http://a/b", "", nullptr, 0, p, 3000, &l, 30000, n & 1, w, sizeof w); return; }
  if (z == "ws") {
    Netz t; t.s = "HTTP/1.1 101 x\r\n\r\n", t.s.append(reinterpret_cast<const char*>(d), n), t.auf = true;
    WebSocket w(t); uint8_t b[700];
    if (w.beginne("a", "/")) for (int i = 0; i < 400 && w.verbunden(); ++i) if (w.bereit()) w.lies(b, sizeof b);
    return;
  }
  if (z == "mqtt") {
    Netz t; t.s.assign("\x20\x02\0\0", 4), t.s.append(reinterpret_cast<const char*>(d), n), t.auf = true;
    static Mqtt m; const Mqtt::Anmeldung a{"k", "n", "p", "w", "x", false};
    m.empfaenger([](void*, const char* th, const uint8_t* q, size_t l) { static volatile size_t s; s = s + strlen(th) + (l ? q[l - 1] : 0); }, nullptr);
    m.beginne(t, a, 1);
    for (uint32_t i = 0; i < 300 && t.auf; ++i) m.takt(i);
    m.beende();
    return;
  }
  if (z == "aprs") {
    Netz t; t.s = "# x\r\n# logresp AB1C verified, server\r\n", t.s.append(reinterpret_cast<const char*>(d), n);
    Aprs::Wahl w; strcpy(w.ruf, "AB1C"), strcpy(w.code, "12345");
    Aprs a(t, w);
    for (uint32_t i = 1; i < 60; ++i) a.takt(i, {});
    a.json(aus, sizeof aus);
    return;
  }
  if (z == "smb") {
    Daten q{d, n}; Nas t(q);
    Smb* s = new Smb(t);
    SmbZiel w; w.lies("//10.0.0.1/musik/a"), strcpy(w.nutzer, "ab\\cd"), strcpy(w.passwort, "geheim"), w.cifs = q.zahl(1) & 1;
    if (s->verbinde(w)) {
      { Smb::Liste l(*s); Smb::Eintrag e; if (l.oeffne("a")) for (int i = 0; i < 200 && l.naechster(&e); ++i) {} }
      Smb::Datei f;
      if (s->oeffne("a/b.mp3", &f)) { for (int i = 0; i < 5; ++i) if (s->lies(f, static_cast<uint64_t>(i) * 5000, p, 5000) <= 0) break; s->schliesse(f); }
    }
    s->meldung(aus, sizeof aus);
    delete s;
    return;
  }
  // Ab hier über das echte HTTP mit unverschlüsselten Adressen
  Antworten t(d, n);
  static Http* h;
  delete h, h = new Http(t);
  if (z == "sonos") { static Boxen* b; delete b, b = new Boxen(*h, p, sizeof p); if (b->lies("10.0.0.9")) b->lautLesen(0), b->klangLesen(0), b->schaue(0), b->schaue(b->n - 1), b->tauf(0, "Küche"); static Boxen::Favorit f[20]; strcpy(b->b[0].ip, "10.0.0.9"), b->favoriten(0, f, 20), b->favorit(0, "FV:2/1"); }
  else if (z == "dlna") { static Dlna* b; delete b, b = new Dlna(*h, p, sizeof p); if (b->kennen("http://10.0.0.9:80/x.xml")) { BoxStand s; bool f; b->schaue(0, b->g[0].b, s, &f), b->sender(0, "WDR", "http://a/b", ""), b->ansage(0, "http://a/c", 100, 20); } }
  else if (z == "radio") { static Radio* r; delete r, r = new Radio(*h, p, sizeof p); strcpy(r->sonos, "10.0.0.9"), r->n = 1, strcpy(r->sender[0].name, "WDR"), strcpy(r->sender[0].url, "http://a/b"); r->schaue(), r->spiele(0); Schreiber s{aus, sizeof aus}; r->json(s); }
}
// Ohne HTTP darunter: Was sonst verschlüsselt käme, kommt hier gleich als Antwort
static const uint8_t* s_d; static size_t s_n;
#ifdef FALSCHES_HTTP
int Http::ruf(const char*, const char*, const char*, const Teil*, int, char* z, size_t max, size_t* n, uint32_t, bool, char* ziel, size_t zmax) {
  size_t l = 0;
  if (zmax) *ziel = 0;
  if (!s_n) return *n = 0, 0;
  const int st = *s_d < 20 ? 404 : 200;
  while (s_n && *s_d != 0xFF && l + 1 < max) z[l++] = static_cast<char>(*s_d++), --s_n;
  if (s_n) ++s_d, --s_n;
  z[l] = 0, *n = l;
  return st;
}
static void dienst(const std::string& z) {
  Netz t; static Http* h; delete h, h = new Http(t);
  char f[200]; int k = 0;
  Schreiber s{aus, sizeof aus};
  if (z == "wetter") { static Wetter* w; delete w, w = new Wetter; w->ort = ort(); w->hole(*h, p, sizeof p, 1798380000); w->json(s); Wetter::Ort o[6]; Wetter::suche(*h, "Köln", p, sizeof p, o, &k, 6, f, sizeof f); tafflyn::Himmel m; w->himmel(m, 1798380100); }
  else if (z == "flug") { Flugzeuge g; g.hole(*h, p, sizeof p, ort(), 1798380000), g.json(s, ort(), 1798380000); }
  else if (z == "sendersuche") { static Radio::Fund o[8]; Radio::suche(*h, "WDR", p, sizeof p, o, &k, 8, f, sizeof f); }
  else if (z == "senderbild") { char a[senderbild::kLang], b[senderbild::kLang]; senderbild::Art q; senderbild::nachschlagen(*h, "http://a.example/b", p, sizeof p, a, b), senderbild::webcam(*h, "https://a.example/b/c", p, sizeof p, a, &q); }
  else if (z == "galaxie") { Galaxie g; g.anzuenden("NW", 1798380000), g.melde(*h, p, sizeof p, 1798380000, 5), g.json(s); g.schreibe(aus, sizeof aus); }
  else if (z == "highlights") { static Highlights* g; delete g, g = new Highlights; g->neu(*h, p, sizeof p, "https://www.youtube.com/@bundesliga", "Liga"); for (int i = 0; i < g->n; ++i) g->erneuere(*h, p, sizeof p, &g->k[i]); g->json(s, 1798380000); }
  else if (z == "spotify") {
    static Spotify* g; delete g, g = new Spotify(*h, p, sizeof p);
    char u[900]; g->anmeldung("0123456789abcdef0123456789abcdef", u, sizeof u);
    const char* zu = strstr(u, "state="); std::string w = std::string(Spotify::kZurueck) + "?code=abc&state=" + (zu ? std::string(zu + 6, strcspn(zu + 6, "&")) : "");
    g->code(w.c_str()), g->schaue(), g->geraete(s), g->listen(s), g->suche("a", s), g->merke(s);
    YouTube::Link l; strcpy(l.id, "vabcdefghijk"), YouTube::frage(*h, p, sizeof p, &l);
  }
  else if (z == "echo") { Echo e(*h, p, sizeof p); static Box b[12]; static BoxStand q[12]; if (e.liste("http://10.0.0.5:8123", "abc", b, q, 12) > 0) e.sage(b[0].id, "Hallo"), e.laut(b[0].id, 5); }
}
#endif
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* d, size_t n) {
  static const std::string z = getenv("ZIEL") ? getenv("ZIEL") : "json";
  s_ms = 5000000000ul, s_d = d, s_n = n;
#ifdef FALSCHES_HTTP
  dienst(z);
#else
  text(z, d, n), netz(z, d, n);
#endif
  return 0;
}
