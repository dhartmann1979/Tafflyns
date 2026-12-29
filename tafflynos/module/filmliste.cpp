// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "filmliste.h"

#include <stdio.h>
#include <string.h>

#include "../mesh/plattform.h"
#include "satz.h"

bool Filmliste::los(const char* sql) { return p_ && sqlite3_exec(p_, sql, nullptr, nullptr, nullptr) == SQLITE_OK; }
int64_t Filmliste::zahl(const char* sql, int64_t a) { Satz s(p_, sql); if (strchr(sql, '?')) s.i(a); return s.zeile() ? s.z() : 0; }

bool Filmliste::oeffne(const char* datei) {
  schliesse();
  if (sqlite3_open_v2(datei, &p_, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr) == SQLITE_OK &&
      los("PRAGMA page_size=4096;PRAGMA locking_mode=EXCLUSIVE;PRAGMA journal_mode=PERSIST;PRAGMA synchronous=NORMAL;PRAGMA journal_size_limit=4194304;PRAGMA cache_size=-1024;"
          "CREATE TABLE IF NOT EXISTS film(id INTEGER PRIMARY KEY,pfad TEXT NOT NULL UNIQUE,titel TEXT NOT NULL,jahr INTEGER,dauer INTEGER,sorte INTEGER,sammlung TEXT NOT NULL,nummer INTEGER,bild INTEGER,art TEXT NOT NULL,"
          "genre TEXT NOT NULL,inhalt TEXT NOT NULL,breite INTEGER,hoehe INTEGER,bildformat TEXT NOT NULL,tonformat TEXT NOT NULL,kanaele INTEGER,tonspuren INTEGER,mime TEXT NOT NULL,groesse INTEGER,zeit INTEGER,bei INTEGER,lauf INTEGER);"
          "CREATE TABLE IF NOT EXISTS bild(id INTEGER PRIMARY KEY,quelle TEXT NOT NULL UNIQUE,png INTEGER NOT NULL,inhalt BLOB NOT NULL);"
          "CREATE TABLE IF NOT EXISTS stelle(film INTEGER PRIMARY KEY,stelle INTEGER NOT NULL,nr INTEGER NOT NULL);"
          "CREATE TABLE IF NOT EXISTS weg(pfad TEXT PRIMARY KEY,lauf INTEGER)WITHOUT ROWID;")) {
    int64_t v;
    { Satz s(p_, "PRAGMA user_version"); v = s.zeile() ? s.z() : -1; }
    if (v == 1 || (v == 0 && los("PRAGMA user_version=1"))) return lauf_ = zahl("SELECT max(lauf)FROM film"), true;
  }
  schliesse();
  return false;
}
void Filmliste::schliesse() { if (p_) sqlite3_close_v2(p_); p_ = nullptr; }

bool Filmliste::beginne() { lauf_ = zahl("SELECT max(lauf)FROM film") + 1; return p_; }
bool Filmliste::packe(bool auf) { return p_ && (auf ? !sqlite3_get_autocommit(p_) || los("BEGIN") : sqlite3_get_autocommit(p_) || los("COMMIT") || (los("ROLLBACK"), false)); }
bool Filmliste::bekannt(const char* pfad, uint64_t groesse, uint32_t zeit, uint32_t bei) {
  { Satz s(p_, "UPDATE weg SET lauf=? WHERE pfad=?"); if (s.i(lauf_).t(pfad).fertig() && sqlite3_changes(p_) == 1) return true; }
  Satz s(p_, "UPDATE film SET lauf=? WHERE pfad=? AND groesse=? AND zeit=? AND bei=?");
  return s.i(lauf_).t(pfad).i(static_cast<int64_t>(groesse)).i(zeit).i(bei).fertig() && sqlite3_changes(p_) == 1;
}
bool Filmliste::nimm(const Eintrag& e, const Filmbau& b) {
  if (!p_) return false;
  // Die Nummer ist gewürfelt: Der Filmserver fragt nach keiner Anmeldung, darum darf sie niemand erraten
  uint32_t id = 0;
  { Satz s(p_, "SELECT id FROM film WHERE pfad=?"); if (s.t(e.pfad).zeile()) id = static_cast<uint32_t>(s.z()); }
  if (!id) do plattform::zufall(reinterpret_cast<uint8_t*>(&id), sizeof id); while (!id || zahl("SELECT count(*)FROM film WHERE id=?", id));
  Satz s(p_, "INSERT OR REPLACE INTO film VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)");
  return s.i(id).t(e.pfad).t(e.titel).i(e.jahr).i(b.dauer).i(e.sorte).t(e.sammlung).i(e.nummer).i(e.bild).t(e.art).t(e.genre).t(e.inhalt).i(b.breite).i(b.hoehe).t(b.bild).t(b.ton).i(b.kanaele).i(b.tonspuren).t(b.mime)
      .i(static_cast<int64_t>(e.groesse)).i(e.zeit).i(e.bei).i(lauf_).fertig();
}
uint32_t Filmliste::bildDa(const char* quelle) { Satz s(p_, "SELECT id FROM bild WHERE quelle=?"); return s.t(quelle).zeile() ? static_cast<uint32_t>(s.z()) : 0; }
uint32_t Filmliste::bild(const char* quelle, bool png, const void* d, uint32_t n) {
  Satz s(p_, "INSERT INTO bild(quelle,png,inhalt)VALUES(?,?,?)");
  return n && n <= kBildMax && s.t(quelle).i(png).b(d, n).fertig() ? static_cast<uint32_t>(sqlite3_last_insert_rowid(p_)) : 0;
}
bool Filmliste::fertig() {
  { Satz s(p_, "DELETE FROM film WHERE lauf<>? OR pfad IN(SELECT pfad FROM weg)"); if (!s.i(lauf_).fertig()) return false; }
  { Satz s(p_, "DELETE FROM weg WHERE lauf<>?"); if (!s.i(lauf_).fertig()) return false; }  // auf der NAS inzwischen gelöscht
  return raeume();
}
bool Filmliste::raeume() { return los("DELETE FROM bild WHERE id NOT IN(SELECT bild FROM film);DELETE FROM stelle WHERE film NOT IN(SELECT id FROM film)"); }
bool Filmliste::verbirg(const uint32_t* ids, int n) {
  if (!p_) return false;
  const bool eigen = sqlite3_get_autocommit(p_);  // Beim Einlesen läuft schon eine Klammer
  bool g = !eigen || los("BEGIN");
  for (int i = 0; g && i < n; ++i) {
    { Satz s(p_, "INSERT OR REPLACE INTO weg SELECT pfad,? FROM film WHERE id=?"); g = s.i(lauf_).i(ids[i]).fertig(); }
    if (g) { Satz s(p_, "DELETE FROM film WHERE id=?"); g = s.i(ids[i]).fertig(); }
  }
  // Die Plakate räumt erst das nächste Einlesen weg: Sonst fehlte eins, das ein Film gerade erst bekommt
  g = g && (eigen ? raeume() : los("DELETE FROM stelle WHERE film NOT IN(SELECT id FROM film)"));
  if (eigen) g = (g && los("COMMIT")) || (los("ROLLBACK"), false);
  return g;
}
uint32_t Filmliste::verborgen() { return static_cast<uint32_t>(zahl("SELECT count(*)FROM weg")); }
bool Filmliste::zeigeAlle() { return los("DELETE FROM weg"); }

uint32_t Filmliste::filme() { return static_cast<uint32_t>(zahl("SELECT count(*)FROM film")); }
bool Filmliste::film(uint32_t id, Film* f) {
  Satz s(p_, "SELECT titel,art,pfad,dauer FROM film WHERE id=?");
  if (!s.i(id).zeile() || strlen(s.w(2)) >= sizeof f->pfad) return false;
  kopiere(f->titel, sizeof f->titel, s.w(0)), kopiere(f->art, sizeof f->art, s.w(1)), strcpy(f->pfad, s.w(2)), f->dauer = static_cast<uint32_t>(s.z(3));
  return true;
}
bool Filmliste::merke(uint32_t id, uint32_t stelle) {
  if (!zahl("SELECT count(*)FROM film WHERE id=?", id)) return false;
  if (!stelle) { Satz s(p_, "DELETE FROM stelle WHERE film=?"); return s.i(id).fertig(); }
  Satz s(p_, "INSERT OR REPLACE INTO stelle VALUES(?,?,(SELECT coalesce(max(nr),0)+1 FROM stelle))");
  return s.i(id).i(stelle).fertig();
}
uint32_t Filmliste::plakat(uint32_t id, void* z, uint32_t max, bool* png) {
  Satz s(p_, z ? "SELECT length(inhalt),png,inhalt FROM bild WHERE id=(SELECT bild FROM film WHERE id=?)" : "SELECT length(inhalt),png FROM bild WHERE id=(SELECT bild FROM film WHERE id=?)");
  if (!s.i(id).zeile()) return 0;
  const uint32_t n = static_cast<uint32_t>(s.z(0));
  *png = s.z(1);
  if (!z) return n;
  const void* q = sqlite3_column_blob(s.p, 2);
  if (!q || n > max || static_cast<uint32_t>(sqlite3_column_bytes(s.p, 2)) != n) return 0;
  memcpy(z, q, n);
  return n;
}
void Filmliste::filmeJson(Schreiber& a, uint32_t ab) {
  Satz s(p_, "SELECT id,titel,jahr,dauer,sorte,sammlung,nummer,bild,art,(SELECT stelle FROM stelle WHERE film=film.id)FROM film WHERE id>? ORDER BY id");
  int64_t letzte = -1;
  bool mehr = false;
  a.f("\"filme\":[");
  for (s.i(ab); s.zeile();) {
    if (a.n + 1200 > a.max) { mehr = true; break; }
    a.f("%s[\"%08x\",", letzte < 0 ? "" : ",", static_cast<unsigned>(s.z(0))), letzte = s.z(0), a.text(s.w(1));
    a.f(",%d,%d,%d,", static_cast<int>(s.z(2)), static_cast<int>((s.z(3) + 30) / 60 + (s.z(3) > 0 && s.z(3) < 30)), static_cast<int>(s.z(4))), a.text(s.w(5));
    a.f(",%d,%d,", static_cast<int>(s.z(6)), s.z(7) ? 1 : 0), a.text(s.w(8)), a.f(",%d]", static_cast<int>(s.z(9)));
  }
  a.f("],\"weiter\":%lld", static_cast<long long>(mehr ? letzte : -1));
}
bool Filmliste::filmJson(Schreiber& a, uint32_t id) {
  Satz s(p_, "SELECT genre,inhalt,breite,hoehe,bildformat,tonformat,kanaele,tonspuren,mime,groesse FROM film WHERE id=?");
  if (!s.i(id).zeile()) return false;
  char t[120];
  a.f("{\"genre\":"), a.text(s.w(0)), a.f(",\"inhalt\":"), a.text(s.w(1));
  int n = 0;
  *t = 0;
  if (s.z(2) && s.z(3)) n = snprintf(t, sizeof t, "%d × %d", static_cast<int>(s.z(2)), static_cast<int>(s.z(3)));
  if (*s.w(4)) snprintf(t + n, sizeof t - static_cast<size_t>(n), "%s%s", n ? ", " : "", formatname(s.w(4)));
  a.f(",\"bild\":"), a.text(t);
  const int k = static_cast<int>(s.z(6)), spuren = static_cast<int>(s.z(7));
  *t = 0;
  if (*s.w(5)) {
    n = snprintf(t, sizeof t, k == 1 ? "%s, Mono" : k == 2 ? "%s, Stereo" : k == 6 ? "%s, 5.1" : k == 8 ? "%s, 7.1" : "%s", formatname(s.w(5)));
    if (spuren > 1) snprintf(t + n, sizeof t - static_cast<size_t>(n), ", %d Tonspuren", spuren);
  }
  a.f(",\"ton\":"), a.text(t);
  const int64_t g = s.z(9) / 100000;  // in Zehntel MB
  if (g >= 10000) snprintf(t, sizeof t, "%d,%d GB", static_cast<int>(g / 10000), static_cast<int>(g / 1000 % 10)); else if (g >= 100) snprintf(t, sizeof t, "%d MB", static_cast<int>(g / 10)); else snprintf(t, sizeof t, "%d,%d MB", static_cast<int>(g / 10), static_cast<int>(g % 10));
  a.f(",\"gross\":"), a.text(t);
  if (*s.w(4)) snprintf(t, sizeof t, "%s; codecs=\"%s%s%s\"", s.w(8), s.w(4), *s.w(5) ? ", " : "", s.w(5)); else kopiere(t, sizeof t, s.w(8));
  a.f(",\"mime\":"), a.text(t), a.f("}");
  return true;
}
void Filmliste::plakateJson(Schreiber& a) {
  Satz s(p_, "SELECT id FROM film WHERE bild>0 AND sorte<2 ORDER BY (SELECT nr FROM stelle WHERE film=film.id)DESC,zeit DESC,id LIMIT 6");
  bool erstes = true;
  for (a.f("["); s.zeile(); erstes = false) a.f("%s\"%08x\"", erstes ? "" : ",", static_cast<unsigned>(s.z(0)));
  a.f("]");
}
