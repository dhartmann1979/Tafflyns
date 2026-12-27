// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "nasleser.h"

#include <stdio.h>
#include <string.h>

static bool gleich(const char* a, const char* b) { for (; *a && *b; ++a, ++b) if ((*a >= 'A' && *a <= 'Z' ? *a + 32 : *a) != *b) return false; return *a == *b; }
static const char* endung(const char* p) { const char* r = nullptr; for (; *p; ++p) if (*p == '.') r = p + 1; else if (*p == '/') r = nullptr; return r ? r : ""; }
int musikart(const char* p) {
  static const char* const k[] = {"mp3", "m4a", "flac", "aac", "wav", "ogg"};
  for (int i = 0; i < 6; ++i) if (gleich(endung(p), k[i])) return i;
  return -1;
}
static int bildrang(const char* n) {
  static const char* const k[] = {"cover.jpg", "cover.jpeg", "cover.png", "folder.jpg", "folder.jpeg", "folder.png", "front.jpg", "front.jpeg", "front.png", "albumart.jpg", "album.jpg", "album.png"};
  for (int i = 0; i < 12; ++i) if (gleich(n, k[i])) return i;
  return 99;
}

bool NasQuelle::auf(const char* pfad) {
  zu(), fehler_ = false;
  if (!s_.oeffne(pfad, &d_)) return false;
  if (d_.groesse > 0xFFFFFFFEu) return zu(), false;
  groesse = static_cast<uint32_t>(d_.groesse);
  return true;
}
size_t NasQuelle::lies(uint32_t ab, void* z, size_t n) {
  size_t k = 0;
  while (k < n && ab < groesse && !fehler_) {
    if (ab >= ab_ && ab - ab_ < n_) {
      size_t l = n_ - (ab - ab_);
      if (l > n - k) l = n - k;
      memcpy(static_cast<uint8_t*>(z) + k, p_ + (ab - ab_), l), k += l, ab += static_cast<uint32_t>(l);
      continue;
    }
    if (n - k <= 256 && groesse - ab <= 256) {  // die letzten Bytes ansehen, ohne den Block zu verlieren
      const int l = s_.lies(d_, ab, static_cast<uint8_t*>(z) + k, static_cast<uint32_t>(n - k));
      if (l <= 0) { fehler_ = true; break; }
      return k + static_cast<size_t>(l);
    }
    if (!p_ && !(p_ = new uint8_t[Smb::kStueck])) break;
    const int l = s_.lies(d_, ab, p_, Smb::kStueck);
    if (l <= 0) { n_ = 0, fehler_ = true; break; }
    ab_ = ab, n_ = static_cast<uint32_t>(l);
  }
  return k;
}

bool NasLeser::Liste::dazu(const char* t) {
  const size_t l = strlen(t) + 1;
  if (n + l > max) {
    const size_t m = max ? max * 2 : 16384;
    char* q = m > (4u << 20) ? nullptr : new char[m];
    if (!q) return false;
    memcpy(q, p ? p : "", n), delete[] p, p = q, max = m;
  }
  memcpy(p + n, t, l), n += l;
  return true;
}
bool NasLeser::voll(char* z, size_t max, const char* pfad) const { const int l = snprintf(z, max, "%s%s%s", wurzel_, *wurzel_ && *pfad ? "/" : "", pfad); return l >= 0 && static_cast<size_t>(l) < max; }
bool NasLeser::ganz(const char* pfad, uint8_t* z, uint32_t n) {
  static char p[900];
  Smb::Datei d;
  if (!voll(p, sizeof p, pfad) || !s_.oeffne(p, &d)) return false;
  uint32_t k = 0;
  for (int l; k < n && (l = s_.lies(d, k, z + k, n - k)) > 0;) k += static_cast<uint32_t>(l);
  s_.schliesse(d);
  return k == n;
}
static bool istBild(const uint8_t* b, uint32_t n, bool* png) { *png = n > 8 && !memcmp(b, "\x89PNG", 4); return *png || (n > 8 && b[0] == 0xFF && b[1] == 0xD8); }
bool NasLeser::bild(const char* o, const char* name, const char* quelle, uint32_t n) {
  bool fehlt = false, png;
  db([&] { fehlt = v_.ordnerBild(o, quelle); });
  if (!fehlt || !n || n > Sammlung::kBildMax) return true;
  static char p[900];
  snprintf(p, sizeof p, "%s%s%s", o, *o ? "/" : "", name);
  uint8_t* b = new uint8_t[n];
  const bool g = b && ganz(p, b, n);
  if (g && istBild(b, n, &png)) db([&] { v_.ordnerBilder(o, quelle, png, b, n); });
  delete[] b;
  return g || s_.lage() != Smb::Lage::Netz;
}
bool NasLeser::lied(const char* pfad, uint32_t groesse, uint32_t zeit) {
  bool da = false;
  db([&] { da = v_.bekannt(pfad, groesse, zeit); });
  if (da) return true;
  static char p[900];
  if (!voll(p, sizeof p, pfad)) return true;
  NasQuelle q(s_);
  Etikett e;
  if (!q.auf(p)) return s_.lage() != Smb::Lage::Netz;
  etikett(q, &e);
  if (q.abgerissen()) return s_.lage() != Smb::Lage::Netz;
  uint32_t a = 0;
  bool ohne = false;
  db([&] { a = v_.nimm(pfad, groesse, zeit, e); ohne = a && e.bildLen && e.bildLen <= Sammlung::kBildMax && v_.brauchtBild(a); });
  if (!a) return snprintf(fehler_, sizeof fehler_, "Das Verzeichnis lässt sich nicht schreiben. Ist die SD-Karte voll?"), false;
  neu = neu + 1;
  if (ohne) {
    uint8_t* b = new uint8_t[e.bildLen];
    if (b && q.lies(e.bildAb, b, e.bildLen) == e.bildLen) db([&] { v_.bild(a, "", e.png, b, e.bildLen); });
    delete[] b;
  }
  return !q.abgerissen() || s_.lage() != Smb::Lage::Netz;
}
bool NasLeser::ordner(const char* o) {
  static char p[900];
  static Smb::Eintrag e;
  static Bild b;
  b = Bild();
  if (!voll(p, sizeof p, o)) return true;
  Smb::Liste l(s_);
  if (!l.oeffne(p)) return *o && s_.lage() != Smb::Lage::Netz;  // einzelne gesperrte Ordner halten nicht auf
  uint32_t lieder = 0;
  bool gut = true;
  const uint32_t vorher = gelesen;
  db([&] { v_.packe(true); });
  while (gut && !halt && l.naechster(&e)) {
    if (e.name[0] == '.' || e.name[0] == '@' || e.name[0] == '#' || e.name[0] == '$' || strlen(o) + strlen(e.name) + 2 > 600) continue;  // „@eaDir“, „#recycle“ und Verstecktes
    static char v[1100];
    snprintf(v, sizeof v, "%s%s%s", o, *o ? "/" : "", e.name);
    const uint32_t zeit = static_cast<uint32_t>(e.zeit / 10000000u);
    if (e.ordner) gut = offen_.dazu(v);
    else if (musikart(e.name) >= 0 && e.groesse && e.groesse < 0xFFFFFFF0u) {
      if (!(gut = lied(v, static_cast<uint32_t>(e.groesse), zeit))) break;
      gelesen = gelesen + 1;
      if (++lieder % 100 == 0) db([&] { v_.packe(false), v_.packe(true); });
    } else if (const int r = bildrang(e.name); r < b.rang && e.groesse && e.groesse <= Sammlung::kBildMax) {
      b.rang = r, b.groesse = static_cast<uint32_t>(e.groesse);
      strcpy(b.name, e.name), snprintf(b.quelle, sizeof b.quelle, "%s:%u:%u", e.name, static_cast<unsigned>(b.groesse), static_cast<unsigned>(zeit));
    }
  }
  if (!halt && s_.lage() != Smb::Lage::Gut) gut = false;  // sonst gälte der Rest des Ordners als gelöscht
  if (gut && b.rang < 99) {
    if (lieder) gut = bild(o, b.name, b.quelle, b.groesse);
    else gut = spaeter_.dazu(o) && spaeter_.dazu(b.name) && spaeter_.dazu(b.quelle);  // Das Album liegt in Ordnern darunter
  }
  bool fest = false;
  db([&] { fest = v_.packe(false); });
  if (!fest && !fehler_[0]) snprintf(fehler_, sizeof fehler_, "Das Verzeichnis lässt sich nicht schreiben. Ist die SD-Karte voll?");
  if (!gut) gelesen = vorher;
  return gut && fest;
}
bool NasLeser::laufe(const SmbZiel& z, uint16_t port) {
  static char o[600];
  fehler_[0] = 0, gelesen = neu = 0, halt = false, wurzel_ = z.ordner, offen_.n = spaeter_.n = 0;
  bool gut = false;
  if (!s_.verbinde(z, port)) return snprintf(fehler_, sizeof fehler_, "%s", Smb::text(s_.lage())), false;
  db([&] { gut = v_.beginne(); });
  if (!gut || !offen_.dazu("")) return snprintf(fehler_, sizeof fehler_, "Das Verzeichnis lässt sich nicht öffnen."), false;
  unsigned long zuletzt = plattform::ms();
  for (int fehl = 0; offen_.n && !halt;) {
    size_t a = offen_.n - 1;
    while (a && offen_.p[a - 1]) --a;
    strcpy(o, offen_.p + a), offen_.n = a;
    if (ordner(o)) {
      fehl = 0;
      if (neu && plattform::ms() - zuletzt > 45000) db([&] { v_.rechne(); }), fassung = fassung + 1, zuletzt = plattform::ms();
      continue;
    }
    if (fehler_[0]) return s_.trenne(), false;
    if (!s_.da() && ++fehl <= 6) {  // Netz weg: noch einmal verbinden und diesen Ordner wiederholen
      offen_.n = a, offen_.dazu(o);
      plattform::warte(static_cast<uint32_t>(fehl) * 2000);
      s_.verbinde(z, port);
      continue;
    }
    return snprintf(fehler_, sizeof fehler_, "%s", s_.lage() == Smb::Lage::Gut ? "Das Einlesen ist abgebrochen." : Smb::text(s_.lage())), s_.trenne(), false;
  }
  for (size_t a = 0; a < spaeter_.n && !halt;) {
    const char* t[3];
    for (const char*& q : t) q = spaeter_.p + a, a += strlen(q) + 1;
    uint32_t n = 0;
    for (const char* q = t[2] + strlen(t[1]) + 1; *q >= '0' && *q <= '9'; ++q) n = n * 10 + static_cast<uint32_t>(*q - '0');
    bild(t[0], t[1], t[2], n);
  }
  s_.trenne();
  if (halt) return snprintf(fehler_, sizeof fehler_, "Das Einlesen ist abgebrochen."), false;
  gut = false;
  db([&] { v_.packe(true), gut = v_.fertig(), gut = v_.packe(false) && gut; });
  fassung = fassung + 1;
  return gut || (snprintf(fehler_, sizeof fehler_, "Das Verzeichnis lässt sich nicht schreiben. Ist die SD-Karte voll?"), false);
}
