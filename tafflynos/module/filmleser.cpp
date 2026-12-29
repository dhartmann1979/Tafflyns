// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "filmleser.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char kVoll[] = "Das Programm lässt sich nicht schreiben. Ist die SD-Karte voll?";
static const char* const kLeer[] = {"", nullptr};
static char tief(char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c; }
static bool gleich(const char* a, const char* b) { for (; *a && *b; ++a, ++b) if (tief(*a) != tief(*b)) return false; return *a == *b; }
static const char* letztes(const char* p, char c) { const char* r = nullptr; for (; *p; ++p) if (*p == c) r = p; return r; }
static const char* blatt(const char* p) { const char* q = letztes(p, '/'); return q ? q + 1 : p; }
static uint32_t marke(const char* p, uint32_t h = 2166136261u) { for (; *p; ++p) h = (h ^ static_cast<uint8_t>(*p)) * 16777619u; return h; }
static bool endet(const char* n, const char* e) { const size_t a = strlen(n), b = strlen(e); return a >= b && gleich(n + a - b, e); }
static bool beiwerk(const char* n) { return endet(n, ".nfo") || endet(n, ".jpg") || endet(n, ".jpeg") || endet(n, ".png"); }
// Trailer, Kostproben und Bonus gehören nicht ins Programm
static bool nebensache(const char* n, bool ordner) {
  static const char* const o[] = {"sample", "samples", "trailer", "trailers", "featurettes", "behind the scenes", "deleted scenes", "bdmv", "video_ts", "audio_ts", "certificate", "system volume information"};
  if (ordner) { for (const char* w : o) if (gleich(n, w)) return true; return false; }
  char s[400];
  kopiere(s, sizeof s, n);
  if (char* p = const_cast<char*>(letztes(s, '.'))) *p = 0;
  return endet(s, "-trailer") || endet(s, "-sample") || endet(s, ".sample") || gleich(s, "sample") || gleich(s, "trailer");
}

bool SmbRolle::auf(const char* pfad) {
  zu(), fehler_ = false;
  if (!s_.oeffne(pfad, &d_)) return false;
  groesse = d_.groesse;
  return true;
}
size_t SmbRolle::lies(uint64_t ab, void* z, size_t n) {
  size_t k = 0;
  while (k < n && ab < groesse && !fehler_) {
    if (ab >= ab_ && ab - ab_ < n_) {
      size_t l = n_ - static_cast<size_t>(ab - ab_);
      if (l > n - k) l = n - k;
      memcpy(static_cast<uint8_t*>(z) + k, p_ + (ab - ab_), l), k += l, ab += l;
      continue;
    }
    if (!p_ && !(p_ = new uint8_t[Smb::kStueck])) break;
    const int l = s_.lies(d_, ab, p_, Smb::kStueck);
    if (l <= 0) { n_ = 0, fehler_ = true; break; }
    ab_ = ab, n_ = static_cast<uint32_t>(l);
  }
  return k;
}

bool FilmLeser::Liste::dazu(const char* t, uint64_t groesse, uint32_t zeit) {
  const size_t l = strlen(t) + 1;
  if (n + l + 12 > max) {
    const size_t m = max ? max * 2 : 16384;
    char* q = m > (4u << 20) ? nullptr : new char[m];
    if (!q) return false;
    memcpy(q, p ? p : "", n), delete[] p, p = q, max = m;
  }
  memcpy(p + n, &groesse, 8), memcpy(p + n + 8, &zeit, 4), memcpy(p + n + 12, t, l), n += l + 12;
  return true;
}
bool FilmLeser::naechstes(const Liste& l, size_t* ab, Stueck* s) {
  if (*ab >= l.n) return false;
  memcpy(&s->groesse, l.p + *ab, 8), memcpy(&s->zeit, l.p + *ab + 8, 4), s->name = l.p + *ab + 12;
  *ab += 13 + strlen(s->name);
  return true;
}
// Sucht neben einem Film „<stamm><ende>“, das vorderste Ende zählt
FilmLeser::Stueck FilmLeser::neben(const Liste& l, const char* stamm, size_t n, const char* const* enden) {
  Stueck s, gut;
  int rang = 99;
  for (size_t ab = 0; naechstes(l, &ab, &s);) {
    size_t i = 0;
    while (i < n && tief(s.name[i]) == tief(stamm[i])) ++i;
    if (i < n) continue;
    for (int r = 0; r < rang && enden[r]; ++r) if (gleich(s.name + n, enden[r])) { gut = s, rang = r; break; }
  }
  return gut;
}
bool FilmLeser::voll(char* z, size_t max, const char* pfad) const { const int l = snprintf(z, max, "%s%s%s", wurzel_, *wurzel_ && *pfad ? "/" : "", pfad); return l >= 0 && static_cast<size_t>(l) < max; }
bool FilmLeser::ganz(const char* pfad, uint8_t* z, uint32_t n) {
  static char p[900];
  Smb::Datei d;
  if (!voll(p, sizeof p, pfad) || !s_.oeffne(p, &d)) return false;
  uint32_t k = 0;
  for (int l; k < n && (l = s_.lies(d, k, z + k, n - k)) > 0;) k += static_cast<uint32_t>(l);
  s_.schliesse(d);
  return k == n;
}
// quelle: „<Pfad>:<Größe>:<Zeit>“. Staffeln teilen sich ein Plakat, darum steht jedes nur einmal im Programm
uint32_t FilmLeser::hole(const char* quelle, uint32_t n) {
  uint32_t id = 0;
  db([&] { id = v_.bildDa(quelle); });
  if (id || !n || n > Filmliste::kBildMax) return id;
  static char p[700];
  kopiere(p, sizeof p, quelle);
  for (int i = 0; i < 2; ++i) if (char* q = const_cast<char*>(letztes(p, ':'))) *q = 0;
  uint8_t* b = new uint8_t[n];
  if (b && n > 8 && ganz(p, b, n)) {
    const bool png = !memcmp(b, "\x89PNG", 4);
    if (png || (b[0] == 0xFF && b[1] == 0xD8)) db([&] { id = v_.bild(quelle, png, b, n); });
  }
  delete[] b;
  return id;
}

bool FilmLeser::film(const char* o, const Stueck& f, bool allein, const char* plakat) {
  static const char* const nfo[] = {".nfo", nullptr}, * const bilder[] = {"-poster.jpg", "-poster.jpeg", "-poster.png", ".jpg", ".jpeg", ".png", "-cover.jpg", "-cover.png", "-thumb.jpg", "-thumb.png", nullptr};
  static char pfad[1100], quelle[700], p[900], kurz[500];
  static Filmname n;
  static Filmblatt b;
  static Filmbau bau;
  snprintf(pfad, sizeof pfad, "%s%s%s", o, *o ? "/" : "", f.name);
  const char* punkt = letztes(f.name, '.');
  const size_t stamm = static_cast<size_t>(punkt - f.name);
  Stueck text = neben(bei_, f.name, stamm, nfo), bild = neben(bei_, f.name, stamm, bilder);
  if (!text.name && allein) text = neben(bei_, "movie", 5, nfo);
  n = Filmname(), filmname(f.name, &n);
  *quelle = 0;
  uint32_t gross = 0;
  const auto nimmBild = [&](const Stueck& s) { if (snprintf(quelle, sizeof quelle, "%s%s%s:%u:%u", o, *o ? "/" : "", s.name, static_cast<unsigned>(s.groesse), static_cast<unsigned>(s.zeit)) >= static_cast<int>(sizeof quelle)) *quelle = 0; gross = static_cast<uint32_t>(s.groesse); };
  const bool folge = n.staffel >= 0;
  // Eine Folge zeigt das Plakat der Serie, ein Film allein im Ordner auch das des Ordners
  if ((folge || (allein && !bild.name)) && *plakat) { kopiere(quelle, sizeof quelle, plakat); const char* q = letztes(plakat, ':'); const char* g = q; while (g && g > plakat && g[-1] != ':') --g; gross = g ? static_cast<uint32_t>(strtoul(g, nullptr, 10)) : 0; }
  else if (bild.name) nimmBild(bild);
  if (gross > Filmliste::kBildMax) *quelle = 0;
  uint32_t bei = marke(quelle);
  if (text.name) { snprintf(p, sizeof p, "|%s:%u:%u", text.name, static_cast<unsigned>(text.groesse), static_cast<unsigned>(text.zeit)); bei = marke(p, bei); }
  bei = bei * 2 + allein;
  bool da = false;
  db([&] { da = v_.bekannt(pfad, f.groesse, f.zeit, bei); });
  if (da) return true;

  b = Filmblatt(), bau = Filmbau();
  if (text.name && text.groesse && text.groesse <= 65536) {
    char* const t = new char[text.groesse + 1];
    if (!t) return true;
    snprintf(p, sizeof p, "%s%s%s", o, *o ? "/" : "", text.name);
    if (ganz(p, reinterpret_cast<uint8_t*>(t), static_cast<uint32_t>(text.groesse))) {
      for (size_t i = 0; i < text.groesse; ++i) if (!t[i]) t[i] = ' ';
      t[text.groesse] = 0, filmblatt(t, text.groesse, &b);
    } else if (s_.lage() == Smb::Lage::Netz) { delete[] t; return false; }
    delete[] t;
  }
  if (!voll(p, sizeof p, pfad)) return true;
  SmbRolle q(s_);
  if (!q.auf(p)) return s_.lage() != Smb::Lage::Netz;
  filmbau(q, f.name, &bau);
  if (q.abgerissen()) return s_.lage() != Smb::Lage::Netz;

  Filmliste::Eintrag e;
  static char sammlung[120], titel[120];
  static Filmname on;
  char leer[1] = "";
  e.pfad = pfad, e.genre = b.genre, e.inhalt = b.inhalt, e.art = filmart(f.name), e.groesse = f.groesse, e.zeit = f.zeit, e.bei = bei;
  e.jahr = b.jahr ? b.jahr : n.jahr;
  *sammlung = 0;
  if (folge || b.art == Filmblatt::Folge) {
    e.sorte = Filmliste::Serie;
    const int st = b.staffel >= 0 ? b.staffel : n.staffel;
    e.nummer = (st < 0 ? 1 : st) * 1000 + (b.folge ? b.folge : n.folge);
    e.titel = b.titel[0] ? b.titel : n.titel;
    // Die Serie heißt wie in der nfo, wie der Ordner über den Staffeln oder wie es vor „S01E02“ steht
    kopiere(sammlung, sizeof sammlung, b.serie);
    if (!*sammlung) {
      kopiere(p, sizeof p, o);
      const bool in = staffelordner(blatt(p));
      if (in) { if (char* s = const_cast<char*>(letztes(p, '/'))) *s = 0; else *p = 0; }
      snprintf(kurz, sizeof kurz, "%s.x", blatt(p)), on = Filmname(), filmname(kurz, &on);  // „Die Bande (2019)“
      if (*p && (in || !n.serie[0] || gleich(on.titel, n.serie))) strcpy(sammlung, on.titel);
      else strcpy(sammlung, n.serie[0] ? n.serie : "Serie");
    }
  } else if (b.art == Filmblatt::Film || bau.dauer >= 2700 || (!bau.dauer && f.groesse >= 300000000)) {
    kopiere(titel, sizeof titel, b.titel[0] ? b.titel : n.titel);
    if (!b.titel[0] && allein && *o) {  // Der Ordner „Zwölf Laternen (2021)“ ist verlässlicher als „zwlf-x264-rip“
      snprintf(kurz, sizeof kurz, "%s.x", blatt(o)), on = Filmname(), filmname(kurz, &on);
      if (on.jahr && on.staffel < 0) { strcpy(titel, on.titel); if (!e.jahr) e.jahr = on.jahr; }
    }
    e.titel = titel;
  } else {
    e.sorte = Filmliste::Eigen, e.jahr = 0, e.titel = n.roh;
    kopiere(sammlung, sizeof sammlung, *o ? blatt(o) : *wurzel_ ? blatt(wurzel_) : "Videos");
  }
  e.sammlung = sammlung;
  if (*quelle) e.bild = hole(quelle, gross);
  else if (bau.bildLen && bau.bildLen <= Filmliste::kBildMax) {
    snprintf(quelle, sizeof quelle, "%08x:%u:%u", static_cast<unsigned>(marke(pfad)), static_cast<unsigned>(f.groesse), static_cast<unsigned>(f.zeit));
    db([&] { e.bild = v_.bildDa(quelle); });
    uint8_t* x = e.bild ? nullptr : new uint8_t[bau.bildLen];
    if (x && q.lies(bau.bildAb, x, bau.bildLen) == bau.bildLen) db([&] { e.bild = v_.bild(quelle, bau.png, x, bau.bildLen); });
    delete[] x;
  }
  if (s_.lage() == Smb::Lage::Netz) return false;
  if (!*e.titel) e.titel = *f.name ? f.name : leer;
  bool gut = false;
  db([&] { gut = v_.nimm(e, bau); });
  if (!gut) return snprintf(fehler_, sizeof fehler_, "%s", kVoll), false;
  neu = neu + 1;
  return true;
}
bool FilmLeser::ordner(const char* o, const char* oben) {
  static const char* const ordnerbild[] = {"poster.jpg", "poster.jpeg", "poster.png", "folder.jpg", "folder.jpeg", "folder.png", "cover.jpg", "cover.jpeg", "cover.png", "movie.jpg", nullptr};
  static char p[900], plakat[700];
  static Smb::Eintrag e;
  if (!voll(p, sizeof p, o)) return true;
  filme_.n = bei_.n = unter_.n = 0;
  const size_t vorher = offen_.n;
  uint32_t zahl = 0;
  bool gut = true;
  {
    Smb::Liste l(s_);
    if (!l.oeffne(p)) return *o && s_.lage() != Smb::Lage::Netz;  // einzelne gesperrte Ordner halten nicht auf
    while (gut && !halt && l.naechster(&e)) {
      if (e.name[0] == '.' || e.name[0] == '@' || e.name[0] == '#' || e.name[0] == '$' || strlen(o) + strlen(e.name) + 2 > 590 || nebensache(e.name, e.ordner)) continue;  // „@eaDir“, „#recycle“ und Verstecktes
      const uint32_t zeit = static_cast<uint32_t>(e.zeit / 10000000u);
      if (e.ordner) gut = unter_.dazu(e.name);
      else if (*filmart(e.name) && e.groesse) gut = filme_.dazu(e.name, e.groesse, zeit), ++zahl;
      else if (beiwerk(e.name) && e.groesse) gut = bei_.dazu(e.name, e.groesse, zeit);
    }
  }
  if (!gut) return snprintf(fehler_, sizeof fehler_, "In „%.80s“ liegen zu viele Dateien.", o), false;
  if (halt || s_.lage() != Smb::Lage::Gut) return false;
  const Stueck b = neben(bei_, "", 0, ordnerbild);
  *plakat = 0;
  if (b.name) { if (snprintf(plakat, sizeof plakat, "%s%s%s:%u:%u", o, *o ? "/" : "", b.name, static_cast<unsigned>(b.groesse), static_cast<unsigned>(b.zeit)) >= static_cast<int>(sizeof plakat)) *plakat = 0; }
  else if (staffelordner(blatt(o))) kopiere(plakat, sizeof plakat, oben);
  Stueck f;
  for (size_t ab = 0; gut && naechstes(unter_, &ab, &f);) {
    snprintf(p, sizeof p, "%s%s%s", o, *o ? "/" : "", f.name);
    gut = offen_.dazu(staffelordner(f.name) ? plakat : "") && offen_.dazu(p);
  }
  const uint32_t schon = gelesen;
  uint32_t k = 0;
  if (gut && zahl) db([&] { v_.packe(true); });
  for (size_t ab = 0; gut && !halt && naechstes(filme_, &ab, &f);) {
    if (!(gut = film(o, f, zahl == 1, plakat))) break;
    gelesen = gelesen + 1;
    if (++k % 25 == 0) db([&] { v_.packe(false), v_.packe(true); });
  }
  bool fest = true;
  if (zahl) db([&] { fest = v_.packe(false); });
  if (!fest && !fehler_[0]) snprintf(fehler_, sizeof fehler_, "%s", kVoll);
  if (!gut || !fest) offen_.n = vorher, gelesen = schon;
  return gut && fest;
}
bool FilmLeser::laufe(const SmbZiel& z, uint16_t port) {
  static char o[600], oben[700];
  fehler_[0] = 0, gelesen = neu = 0, halt = false, wurzel_ = z.ordner, offen_.n = 0;
  bool gut = false;
  if (!s_.verbinde(z, port)) return s_.meldung(fehler_, sizeof fehler_), false;
  db([&] { gut = v_.beginne(); });
  if (!gut || !offen_.dazu("") || !offen_.dazu("")) return snprintf(fehler_, sizeof fehler_, "Das Programm lässt sich nicht öffnen."), false;
  unsigned long zuletzt = plattform::ms();
  uint32_t gezeigt = 0;
  const auto hinten = [&](char* t, size_t max) { size_t a = offen_.n - 1; while (offen_.p[a - 1]) --a; /* nach der Zeit */ kopiere(t, max, offen_.p + a), offen_.n = a - 12; };
  for (int fehl = 0; offen_.n && !halt;) {
    hinten(o, sizeof o), hinten(oben, sizeof oben);
    if (ordner(o, oben)) {
      fehl = 0;
      if (neu != gezeigt && plattform::ms() - zuletzt > 20000) gezeigt = neu, fassung = fassung + 1, zuletzt = plattform::ms();
      continue;
    }
    if (halt) break;
    if (fehler_[0]) return s_.trenne(), false;
    if (!s_.da() && ++fehl <= 6) {  // Netz weg: noch einmal verbinden und diesen Ordner wiederholen
      offen_.dazu(oben), offen_.dazu(o);
      plattform::warte(static_cast<uint32_t>(fehl) * 2000);
      s_.verbinde(z, port);
      continue;
    }
    return snprintf(fehler_, sizeof fehler_, "%s", s_.lage() == Smb::Lage::Gut ? "Das Einlesen ist abgebrochen." : Smb::text(s_.lage())), s_.trenne(), false;
  }
  s_.trenne();
  if (halt) return snprintf(fehler_, sizeof fehler_, "Das Einlesen ist abgebrochen."), false;
  gut = false;
  db([&] { v_.packe(true), gut = v_.fertig(), gut = v_.packe(false) && gut; });
  fassung = fassung + 1;
  return gut || (snprintf(fehler_, sizeof fehler_, "%s", kVoll), false);
}
