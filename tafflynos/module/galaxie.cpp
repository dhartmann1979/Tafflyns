// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "galaxie.h"

#include <ed_25519.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void hex(char* z, const uint8_t* d, size_t n) {
  for (size_t i = 0; i < n; ++i) z[2 * i] = "0123456789abcdef"[d[i] >> 4], z[2 * i + 1] = "0123456789abcdef"[d[i] & 15];
  z[2 * n] = 0;
}
static uint8_t wert(char c) { return static_cast<uint8_t>(c <= '9' ? c - '0' : c - 'a' + 10); }
static uint32_t zufall(uint32_t n) { uint32_t w; plattform::zufall(reinterpret_cast<uint8_t*>(&w), sizeof w); return w % n; }
static bool gegend(const char* g) {
  static const char k[] = "SH HH MV HB NI BE BB ST NW HE TH SN RP SL BW BY AT CH";
  const char* p = strlen(g) == 2 ? strstr(k, g) : nullptr;
  return p && (p - k) % 3 == 0;
}

void Galaxie::vergiss() { lage_ = Aus, gegend_[0] = samen_[0] = stern_[0] = fehler_[0] = 0, naechste_ = letzte_ = 0; }

// Eine Zeile: Lage, Gegend, Samen, nächste, letzte, Stern
void Galaxie::lies(const char* t) {
  vergiss();
  const char* f[6];
  int n = 0;
  for (f[n++] = t; n < 6; ++n) {
    const char* p = strchr(f[n - 1], '\t');
    if (!p) return;
    f[n] = p + 1;
  }
  const char* e = strchr(f[5], '\n');
  if (!e || (t[0] != '1' && t[0] != '2') || f[1] != t + 2 || f[2] != t + 5 || f[3] != t + 70 || static_cast<size_t>(e - f[5]) >= sizeof stern_) return;
  char g[3] = {t[2], t[3], 0};
  if (!gegend(g)) return;
  for (const char* p = f[2]; p < f[3] - 1; ++p) if (!((*p >= '0' && *p <= '9') || (*p >= 'a' && *p <= 'f'))) return;
  lage_ = static_cast<Lage>(t[0] - '0');
  strcpy(gegend_, g);
  memcpy(samen_, f[2], 64), samen_[64] = 0;
  naechste_ = static_cast<uint32_t>(strtoul(f[3], nullptr, 10)), letzte_ = static_cast<uint32_t>(strtoul(f[4], nullptr, 10));
  memcpy(stern_, f[5], static_cast<size_t>(e - f[5])), stern_[e - f[5]] = 0;
}
bool Galaxie::schreibe(char* z, size_t max) const {
  if (lage_ == Aus) return max > 0 && (z[0] = 0, true);
  const int n = snprintf(z, max, "%d\t%s\t%s\t%u\t%u\t%s\n", static_cast<int>(lage_), gegend_, samen_, static_cast<unsigned>(naechste_), static_cast<unsigned>(letzte_), stern_);
  return n > 0 && static_cast<size_t>(n) < max;
}

const char* Galaxie::anzuenden(const char* g, uint32_t jetzt) {
  if (!gegend(g)) return "Wähle zuerst deine Gegend.";
  if (lage_ == Loescht) return "Der alte Stern wird gerade noch gelöscht. Versuch es gleich noch einmal.";
  if (lage_ == Aus) {
    uint8_t s[32];
    plattform::zufall(s, sizeof s);
    vergiss();
    hex(samen_, s, sizeof s);
    lage_ = Leuchtet;
  }
  ++nr_;
  strcpy(gegend_, g), fehler_[0] = 0, naechste_ = jetzt;
  return "";
}
void Galaxie::loeschen(uint32_t jetzt) {
  if (lage_ == Aus) return;
  ++nr_;
  lage_ = Loescht, fehler_[0] = 0, naechste_ = jetzt;
}

void Galaxie::melde(Http& h, char* p, size_t max, uint32_t jetzt, int tafflyns) {
  const bool weg = lage_ == Loescht;
  const unsigned nr = nr_;
  uint8_t s[32], oeffentlich[32], geheim[64], u[64];
  char k[65], sig[129], text[200], brief[400];
  for (int i = 0; i < 32; ++i) s[i] = static_cast<uint8_t>(wert(samen_[2 * i]) << 4 | wert(samen_[2 * i + 1]));
  ed25519_create_keypair(oeffentlich, geheim, s);
  hex(k, oeffentlich, 32);
  const char *was = weg ? "loeschen" : "melden", *g = weg ? "" : gegend_;
  const int n = weg ? 0 : stufe(tafflyns), e = weg ? 0 : kEinwilligung;
  const int l = snprintf(text, sizeof text, "tafflyns-galaxie 1\n%s\n%s\n%u\n%s\n%d\n%d", was, k, static_cast<unsigned>(jetzt), g, n, e);
  ed25519_sign(u, reinterpret_cast<const uint8_t*>(text), static_cast<size_t>(l), oeffentlich, geheim);
  hex(sig, u, 64);
  snprintf(brief, sizeof brief, "{\"was\":\"%s\",\"k\":\"%s\",\"z\":%u,\"g\":\"%s\",\"n\":%d,\"e\":%d,\"u\":\"%s\"}", was, k, static_cast<unsigned>(jetzt), g, n, e, sig);
  const int st = h.sende(kZiel, "", brief, p, max, 20000);
  if (nr != nr_) return;  // inzwischen anders entschieden, das geht als Nächstes hinaus

  const Json a(st ? p : "");
  if (weg) {
    // 404: Die Karte ist ganz ausgeschaltet, dann gibt es dort auch keine Sterne mehr
    if (st == 200 || st == 404 || (letzte_ && jetzt > letzte_ + kVergessen)) return vergiss();
    snprintf(fehler_, sizeof fehler_, "Der Server antwortet gerade nicht. Ich versuche es weiter.");
    naechste_ = jetzt + 300 + zufall(300);
    return;
  }
  if (st == 200 && a["stern"]["name"] && a["stern"].roh(stern_, sizeof stern_) && !strchr(stern_, '\t') && !strchr(stern_, '\n')) {
    letzte_ = jetzt, fehler_[0] = 0;
    naechste_ = jetzt + 20 * 3600 + zufall(8 * 3600);  // jeden Tag zu einer anderen Zeit
    return;
  }
  const Json f = a["fehler"];
  const bool gesperrt = st == 403 && f.ist("gesperrt");
  snprintf(fehler_, sizeof fehler_, "%s", gesperrt ? "Dieser Stern wurde vom Betreiber der Karte gesperrt."
      : st == 404 ? "Die Galaxie ist noch nicht geöffnet. Ich versuche es morgen wieder."
      : f.ist("uhr") ? "Die Uhr der Basis geht falsch. Stell sie unter „Uhr“ neu."
      : f.ist("viele") ? "Heute wurden schon viele Sterne angezündet. Ich versuche es morgen wieder."
      : "Der Server antwortet gerade nicht. Ich versuche es weiter.");
  naechste_ = jetzt + (gesperrt || st == 404 || f.ist("viele") ? 20 * 3600 + zufall(8 * 3600) : 600 + zufall(600));
  if (st == 200) stern_[0] = 0;
}

void Galaxie::json(Schreiber& s) const {
  s.f("{\"lage\":%d,\"gegend\":", static_cast<int>(lage_));
  s.text(gegend_);
  s.f(",\"stern\":%s,\"fehler\":", stern_[0] ? stern_ : "null");
  s.text(fehler_);
  s.f("}");
}
