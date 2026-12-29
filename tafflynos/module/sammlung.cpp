// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "sammlung.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "satz.h"

namespace {
uint32_t marke(const char* p, uint32_t h = 2166136261u) { for (; *p; ++p) h = (h ^ static_cast<uint8_t>(*p)) * 16777619u; return h; }
const char* letztes(const char* p, char c) { const char* r = nullptr; for (; *p; ++p) if (*p == c) r = p; return r; }
// Für die Suche: klein, Umlaute als ein Zeichen
void klein(char* z, size_t max, const char* t) {
  size_t n = 0;
  for (; *t && n + 2 < max; ++t) {
    const uint8_t c = static_cast<uint8_t>(*t), d = static_cast<uint8_t>(t[1]);
    if (c >= 'A' && c <= 'Z') z[n++] = static_cast<char>(c + 32);
    else if (c == 0xC3 && d >= 0x80 && d <= 0x9E && d != 0x97) z[n++] = *t++, z[n++] = static_cast<char>(d + 32);
    else z[n++] = *t;
  }
  z[n] = 0;
}
bool scheibe(const char* p) {  // „CD 1“, „Disc2“: gehört zum Album darüber
  char k[24];
  if (strlen(p) >= sizeof k) return false;
  klein(k, sizeof k, p);
  const char* q = !strncmp(k, "cd", 2) ? k + 2 : !strncmp(k, "disc", 4) || !strncmp(k, "disk", 4) ? k + 4 : nullptr;
  if (!q) return false;
  while (*q == ' ' || *q == '_' || *q == '-') ++q;
  if (*q < '0' || *q > '9') return false;
  while (*q >= '0' && *q <= '9') ++q;
  return !*q;
}
void ordnerVon(char* z, size_t max, const char* pfad) { kopiere(z, max, pfad); if (char* q = const_cast<char*>(letztes(z, '/'))) *q = 0; else *z = 0; }
}  // namespace

bool Sammlung::los(const char* sql) { return p_ && sqlite3_exec(p_, sql, nullptr, nullptr, nullptr) == SQLITE_OK; }
int64_t Sammlung::zahl(const char* sql, int64_t a) { Satz s(p_, sql); if (strchr(sql, '?')) s.i(a); return s.zeile() ? s.z() : 0; }

bool Sammlung::oeffne(const char* datei) {
  schliesse();
  if (sqlite3_open_v2(datei, &p_, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr) == SQLITE_OK &&
      los("PRAGMA page_size=4096;PRAGMA locking_mode=EXCLUSIVE;PRAGMA journal_mode=PERSIST;PRAGMA synchronous=NORMAL;PRAGMA journal_size_limit=4194304;PRAGMA cache_size=-2048;"
          "CREATE TABLE IF NOT EXISTS titel(id INTEGER PRIMARY KEY,pfad TEXT NOT NULL UNIQUE,album INTEGER NOT NULL,titel TEXT NOT NULL,kuenstler TEXT NOT NULL,nr INTEGER,dauer INTEGER,groesse INTEGER,zeit INTEGER,lauf INTEGER);"
          "CREATE INDEX IF NOT EXISTS titel_album ON titel(album,kuenstler);"
          "CREATE TABLE IF NOT EXISTS suche(id INTEGER PRIMARY KEY,text TEXT NOT NULL);"
          "CREATE TABLE IF NOT EXISTS album(id INTEGER PRIMARY KEY,ordner TEXT NOT NULL,name TEXT NOT NULL,kuenstler TEXT NOT NULL,anzahl INTEGER NOT NULL);"
          "CREATE INDEX IF NOT EXISTS album_ordner ON album(ordner);"
          "CREATE TABLE IF NOT EXISTS bild(album INTEGER PRIMARY KEY,quelle TEXT NOT NULL,png INTEGER NOT NULL,groesse INTEGER NOT NULL,inhalt BLOB NOT NULL);"
          "CREATE TABLE IF NOT EXISTS weg(pfad TEXT PRIMARY KEY,lauf INTEGER)WITHOUT ROWID;")) {
    Satz s(p_, "PRAGMA user_version");
    const int64_t v = s.zeile() ? s.z() : -1;
    if (v == 0 || v == 1) { lauf_ = zahl("SELECT max(lauf)FROM titel"); sqlite3_finalize(s.p), s.p = nullptr; if (v || los("PRAGMA user_version=1")) return true; }
  }
  schliesse();
  return false;
}
void Sammlung::schliesse() { if (p_) sqlite3_close_v2(p_); p_ = nullptr; }

bool Sammlung::beginne() { lauf_ = zahl("SELECT max(lauf)FROM titel") + 1; return p_; }
bool Sammlung::packe(bool auf) { return p_ && (auf ? !sqlite3_get_autocommit(p_) || los("BEGIN") : sqlite3_get_autocommit(p_) || los("COMMIT") || (los("ROLLBACK"), false)); }
bool Sammlung::bekannt(const char* pfad, uint32_t groesse, uint32_t zeit) {
  { Satz s(p_, "UPDATE weg SET lauf=? WHERE pfad=?"); if (s.i(lauf_).t(pfad).fertig() && sqlite3_changes(p_) == 1) return true; }
  Satz s(p_, "UPDATE titel SET lauf=? WHERE pfad=? AND groesse=? AND zeit=?");
  return s.i(lauf_).t(pfad).i(groesse).i(zeit).fertig() && sqlite3_changes(p_) == 1;
}
uint32_t Sammlung::nimm(const char* pfad, uint32_t groesse, uint32_t zeit, const Etikett& e) {
  if (!p_) return 0;
  static char ordner[600], text[300], such[300];
  char name[80] = "", album[64];
  const char* datei = letztes(pfad, '/');
  datei = datei ? datei + 1 : pfad;
  ordnerVon(ordner, sizeof ordner, pfad);
  if (e.titel[0]) kopiere(name, sizeof name, e.titel);
  else {
    // „03 - Lied.mp3“: Nummer und Endung gehören nicht zum Namen
    const char* q = datei;
    while (*q >= '0' && *q <= '9') ++q;
    if (q != datei && q - datei < 4 && strchr(" .-_", *q)) { while (*q && strchr(" .-_", *q)) ++q; } else q = datei;
    if (!*q || !letztes(q, '.') || letztes(q, '.') == q) q = datei;
    kopiere(text, sizeof text, q);
    if (char* k = const_cast<char*>(letztes(text, '.'))) *k = 0;
    kopiere(name, sizeof name, text);
  }
  const char* o = letztes(ordner, '/');
  if (scheibe(o ? o + 1 : ordner)) { if (o) ordner[o - ordner] = 0; else ordner[0] = 0; o = letztes(ordner, '/'); }
  kopiere(album, sizeof album, e.album[0] ? e.album : o ? o + 1 : ordner);
  uint32_t a = marke(album, marke("/", marke(ordner)));
  if (!a) a = 1;
  { Satz s(p_, "INSERT OR IGNORE INTO album VALUES(?,?,?,?,1)"); if (!s.i(a).t(ordner).t(album).t(e.kuenstler).fertig()) return 0; }
  // Die Nummer hängt am Pfad, damit laufende Listen ein neues Einlesen überstehen. Zwei gleiche rücken eins weiter
  uint32_t id = 0;
  { Satz s(p_, "SELECT id FROM titel WHERE pfad=?"); if (s.t(pfad).zeile()) id = static_cast<uint32_t>(s.z()); }
  if (!id) for (id = marke(pfad); !id || zahl("SELECT count(*)FROM titel WHERE id=?", id); ++id) {}
  int nr = e.nr;
  if (!nr) { nr = atoi(datei); if (nr < 0 || nr > 999) nr = 0; }
  { Satz s(p_, "INSERT OR REPLACE INTO titel VALUES(?,?,?,?,?,?,?,?,?,?)"); if (!s.i(id).t(pfad).i(a).t(name).t(e.kuenstler).i(nr).i(e.dauer).i(groesse).i(zeit).i(lauf_).fertig()) return 0; }
  snprintf(text, sizeof text, "%s %s %s", name, e.kuenstler, album), klein(such, sizeof such, text);
  { Satz s(p_, "INSERT OR REPLACE INTO suche VALUES(?,?)"); if (!s.i(id).t(such).fertig()) return 0; }
  return a;
}
bool Sammlung::brauchtBild(uint32_t album) { return p_ && !zahl("SELECT count(*)FROM bild WHERE album=?", album); }
bool Sammlung::bild(uint32_t album, const char* quelle, bool png, const void* d, uint32_t n) {
  Satz s(p_, "INSERT OR REPLACE INTO bild VALUES(?,?,?,?,?)");
  return n <= kBildMax && s.i(album).t(quelle).i(png).i(n).b(d, n).fertig();
}
bool Sammlung::ordnerBild(const char* ordner, const char* quelle) {  // Ein Bild für mehr als drei Alben wäre für keins das richtige
  char o[600];
  kopiere(o, sizeof o, ordner);
  const char* l = letztes(o, '/');
  if (scheibe(l ? l + 1 : o)) o[l ? l - o : 0] = 0;
  Satz s(p_, "SELECT count(*),sum(EXISTS(SELECT 1 FROM bild WHERE album=album.id AND quelle=?2))FROM album WHERE ordner=?1");
  return s.t(o).t(quelle).zeile() && s.z(0) >= 1 && s.z(0) <= 3 && s.z(1) < s.z(0);
}
bool Sammlung::ordnerBilder(const char* ordner, const char* quelle, bool png, const void* d, uint32_t n) {
  char o[600];
  uint32_t a[3];
  int k = 0;
  kopiere(o, sizeof o, ordner);
  const char* l = letztes(o, '/');
  if (scheibe(l ? l + 1 : o)) o[l ? l - o : 0] = 0;
  { Satz s(p_, "SELECT id FROM album WHERE ordner=? LIMIT 3"); s.t(o); while (k < 3 && s.zeile()) a[k++] = static_cast<uint32_t>(s.z()); }
  bool g = k;
  while (k--) g = bild(a[k], quelle, png, d, n) && g;
  return g;
}
bool Sammlung::rechne() {
  return los("UPDATE album SET anzahl=(SELECT count(*)FROM titel WHERE album=album.id),"
             "kuenstler=(SELECT CASE count(DISTINCT kuenstler)WHEN 0 THEN'' WHEN 1 THEN max(kuenstler)WHEN 2 THEN min(kuenstler)||', '||max(kuenstler)ELSE'Verschiedene' END FROM titel WHERE album=album.id AND kuenstler<>'')");
}
bool Sammlung::fertig() {
  { Satz s(p_, "DELETE FROM titel WHERE lauf<>? OR pfad IN(SELECT pfad FROM weg)"); if (!s.i(lauf_).fertig()) return false; }
  { Satz s(p_, "DELETE FROM weg WHERE lauf<>?"); if (!s.i(lauf_).fertig()) return false; }  // auf der NAS inzwischen gelöscht
  return raeume();
}
bool Sammlung::raeume() { return los("DELETE FROM suche WHERE id NOT IN(SELECT id FROM titel);DELETE FROM album WHERE id NOT IN(SELECT album FROM titel);DELETE FROM bild WHERE album NOT IN(SELECT id FROM album)") && rechne(); }
bool Sammlung::verbirg(const uint32_t* ids, int n, bool alben) {
  if (!p_) return false;
  const bool eigen = sqlite3_get_autocommit(p_);  // Beim Einlesen läuft schon eine Klammer
  bool g = !eigen || los("BEGIN");
  for (int i = 0; g && i < n; ++i) {
    { Satz s(p_, alben ? "INSERT OR REPLACE INTO weg SELECT pfad,? FROM titel WHERE album=?" : "INSERT OR REPLACE INTO weg SELECT pfad,? FROM titel WHERE id=?"); g = s.i(lauf_).i(ids[i]).fertig(); }
    if (g) { Satz s(p_, alben ? "DELETE FROM titel WHERE album=?" : "DELETE FROM titel WHERE id=?"); g = s.i(ids[i]).fertig(); }
  }
  g = g && raeume();
  if (eigen) g = (g && los("COMMIT")) || (los("ROLLBACK"), false);
  return g;
}
uint32_t Sammlung::verborgen() { return static_cast<uint32_t>(zahl("SELECT count(*)FROM weg")); }
bool Sammlung::zeigeAlle() { return los("DELETE FROM weg"); }

uint32_t Sammlung::lieder() { return static_cast<uint32_t>(zahl("SELECT count(*)FROM suche")); }
uint32_t Sammlung::alben() { return static_cast<uint32_t>(zahl("SELECT count(*)FROM album")); }
bool Sammlung::lied(uint32_t id, Lied* l) {
  Satz s(p_, "SELECT t.album,t.groesse,t.nr,t.dauer,t.titel,t.kuenstler,a.name,t.pfad,EXISTS(SELECT 1 FROM bild WHERE album=t.album)FROM titel t JOIN album a ON a.id=t.album WHERE t.id=?");
  if (!s.i(id).zeile() || strlen(s.w(7)) >= sizeof l->pfad) return false;
  l->id = id, l->album = static_cast<uint32_t>(s.z(0)), l->groesse = static_cast<uint32_t>(s.z(1)), l->nr = static_cast<int>(s.z(2)), l->dauer = static_cast<int>(s.z(3)), l->bild = s.z(8);
  kopiere(l->titel, sizeof l->titel, s.w(4)), kopiere(l->kuenstler, sizeof l->kuenstler, s.w(5)), kopiere(l->name, sizeof l->name, s.w(6)), strcpy(l->pfad, s.w(7));
  return true;
}
#define ORDNUNG " ORDER BY rtrim(pfad,replace(pfad,'/','')),nr,pfad"  // erst der Ordner, so bleiben CD 1 und CD 2 beieinander
int Sammlung::album(uint32_t id, uint32_t* ids, int max) {
  Satz s(p_, "SELECT id FROM titel WHERE album=?" ORDNUNG);
  int n = 0;
  for (s.i(id); n < max && s.zeile();) ids[n++] = static_cast<uint32_t>(s.z());
  return n;
}
int Sammlung::zufaellig(uint32_t* ids, int max) {
  Satz s(p_, "SELECT id FROM suche ORDER BY random()LIMIT ?");
  int n = 0;
  for (s.i(max); n < max && s.zeile();) ids[n++] = static_cast<uint32_t>(s.z());
  return n;
}
uint32_t Sammlung::cover(uint32_t album, void* z, uint32_t max, bool* png) {
  Satz s(p_, z ? "SELECT groesse,png,inhalt FROM bild WHERE album=?" : "SELECT groesse,png FROM bild WHERE album=?");
  if (!s.i(album).zeile()) return 0;
  const uint32_t n = static_cast<uint32_t>(s.z(0));
  *png = s.z(1);
  if (!z) return n;
  const void* q = sqlite3_column_blob(s.p, 2);
  if (!q || n > max || static_cast<uint32_t>(sqlite3_column_bytes(s.p, 2)) != n) return 0;
  memcpy(z, q, n);
  return n;
}
void Sammlung::albenJson(Schreiber& a, uint32_t ab) {
  Satz s(p_, "SELECT id,name,kuenstler,anzahl,EXISTS(SELECT 1 FROM bild WHERE album=album.id)FROM album WHERE id>? AND anzahl>0 ORDER BY id");
  int64_t letzte = -1;
  bool mehr = false;
  a.f("\"alben\":[");
  for (s.i(ab); s.zeile();) {
    if (a.n + 1200 > a.max) { mehr = true; break; }
    a.f("%s[\"%08x\",", letzte < 0 ? "" : ",", static_cast<unsigned>(s.z(0))), letzte = s.z(0), a.text(s.w(1)), a.f(","), a.text(s.w(2)), a.f(",%d,%d]", static_cast<int>(s.z(3)), static_cast<int>(s.z(4)));
  }
  a.f("],\"weiter\":%lld", static_cast<long long>(mehr ? letzte : -1));
}
static void liedJson(Schreiber& a, Satz& s, bool erstes) {
  a.f("%s[\"n%08x\",", erstes ? "" : ",", static_cast<unsigned>(s.z(0))), a.text(s.w(1)), a.f(","), a.text(s.w(2)), a.f(","), a.text(s.w(3));
  a.f(",\"%08x\",%d,%d,%d]", static_cast<unsigned>(s.z(4)), static_cast<int>(s.z(5)), static_cast<int>(s.z(6)), static_cast<int>(s.z(7)));
}
#define FELDER "SELECT t.id,t.titel,t.kuenstler,a.name,t.album,t.nr,t.dauer,EXISTS(SELECT 1 FROM bild WHERE album=t.album)"
void Sammlung::albumJson(Schreiber& a, uint32_t id) {
  Satz s(p_, FELDER "FROM titel t JOIN album a ON a.id=t.album WHERE t.album=?" ORDNUNG);
  bool erstes = true;
  a.f("[");
  for (s.i(id); a.n + 1500 < a.max && s.zeile(); erstes = false) liedJson(a, s, erstes);
  a.f("]");
}
void Sammlung::sucheJson(Schreiber& a, const char* wonach) {
  char t[200], *w[6];
  int n = 0;
  klein(t, sizeof t, wonach);
  for (char* p = t; *p && n < 6;) { while (*p == ' ') ++p; if (!*p) break; w[n++] = p; while (*p && *p != ' ') ++p; if (*p) *p++ = 0; }
  a.f("[");
  if (n) {
    Satz s(p_, FELDER "FROM suche s JOIN titel t ON t.id=s.id JOIN album a ON a.id=t.album WHERE instr(s.text,?)AND instr(s.text,?)AND instr(s.text,?)AND instr(s.text,?)AND instr(s.text,?)AND instr(s.text,?)LIMIT 80");
    for (int i = 0; i < 6; ++i) s.t(w[i < n ? i : 0]);
    for (bool erstes = true; a.n + 1500 < a.max && s.zeile(); erstes = false) liedJson(a, s, erstes);
  }
  a.f("]");
}
