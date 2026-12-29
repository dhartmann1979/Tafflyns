// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "lernplan.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace tafflyn { uint32_t crc32(const void* data, size_t len, uint32_t crc); }  // tafflyn/util.hpp, die braucht die C++-Bibliothek

static const uint32_t kStunde = 3600, kNochmal = 600;
static const uint8_t kTun = 6, kTagebuch = 10;  // NestFern in tafflyn/nest.hpp
#define WER "tagebuch/wer.bin"

static uint32_t zahl(const uint8_t* p, int n) {
  uint32_t z = 0;
  while (n--) z = z << 8 | p[n];
  return z;
}
static const Lernwesen* da(uint32_t id, const Lernwesen* w, int n) {
  for (int i = 0; i < n; ++i) if (w[i].id == id) return w + i;
  return nullptr;
}

// ---------------------------------------------------------------- Tagebuch
// Ablage: „tagebuch/<Kennung des Wesens>/<Tag>“. So bleiben die Blätter beim Wesen, auch wenn es umzieht oder auf seinem Gerät ein neues Ei schlüpft.
// Welches Wesen zuletzt hinter welcher Gerätenummer steckte, sagt wer.bin
bool Blaetter::pruefe(const uint8_t* d, unsigned n, Kopf& k) {
  if (n < 27 || n > kMax || memcmp(d, "ALFT", 4) || zahl(d + 4, 2) != 1) return false;
  const uint32_t l = zahl(d + 6, 4);
  if (l > n - 14 || l < 13 || l + 14 != n || tafflyn::crc32(d + 10, l, 0) != zahl(d + 10 + l, 4)) return false;
  k = {zahl(d + 10, 4), zahl(d + 16, 4), static_cast<uint16_t>(zahl(d + 14, 2)), d[20] != 0};
  return k.kennung && k.tag;
}
void Blaetter::laden() {
  if (geladen_) return;
  geladen_ = true;
  uint32_t m[kWesen * 2];
  const unsigned n = u_.lesen(WER, m, sizeof m) / 8;
  for (unsigned i = 0; i < n && i < kWesen; ++i) if (m[i * 2]) s_[i].id = m[i * 2], s_[i].kennung = m[i * 2 + 1];
}
void Blaetter::merken() {
  uint32_t m[kWesen * 2];
  unsigned n = 0;
  for (const Stand& s : s_) if (s.id && s.kennung) m[n++] = s.id, m[n++] = s.kennung;
  u_.schreiben(WER, m, n * 4);
}
Blaetter::Stand* Blaetter::fuer(uint32_t id) {
  laden();
  Stand* frei = nullptr;
  for (Stand& s : s_) {
    if (s.id == id) return &s;
    if (!frei && !s.id) frei = &s;
  }
  if (!frei) for (Stand& s : s_) if (!s.wunsch && s.id != wer_ && (!frei || s.wieder < frei->wieder)) frei = &s;  // vierzig sind mehr, als eine Funkbrücke kennt
  if (frei) *frei = Stand(), frei->id = id;
  return frei;
}
Blaetter::Kopf Blaetter::neuestes(uint32_t kennung) {
  char a[48];
  static char letzte[48];
  static uint8_t d[kMax];
  Kopf k = {};
  letzte[0] = 0;
  snprintf(a, sizeof a, "tagebuch/%08x/", static_cast<unsigned>(kennung));
  u_.liste(a, [](const char* name, unsigned, void*) { if (strlen(name) < sizeof letzte) strcpy(letzte, name); }, nullptr);
  if (!kennung || !letzte[0]) return Kopf();
  if (!pruefe(d, u_.lesen(letzte, d, sizeof d), k)) return u_.loeschen(letzte), Kopf();  // dann kommt es eben noch einmal
  return k;
}
void Blaetter::sag(uint32_t id, const char* text) { hinweisFuer_ = *text ? id : 0, kopiere(hinweis_, sizeof hinweis_, text); }

void Blaetter::antwort(uint32_t t, uint8_t lage, const uint8_t* d, unsigned n) {
  Stand* s = fuer(wer_);
  if (!s) return;
  const bool wunsch = s->wunsch;
  Kopf k;
  auto ende = [&](uint32_t dauer, const char* text) { s->wunsch = false, s->wieder = t + dauer; if (wunsch || !*text) sag(wer_, text); };
  if (lage == 6) return ende(kStunde, "Die Funkbrücke braucht zuerst ihr Update.");
  if (lage == 2 && n) {                  // es sagt selbst, warum: gerade zu wenig Speicher
    char z[sizeof hinweis_];
    if (n > sizeof z - 1) n = sizeof z - 1;
    memcpy(z, d, n), z[n] = 0;
    return ende(kStunde, z);
  }
  if (lage == 2) return ende(6 * kStunde, "Dieses Tafflyn kann sein Tagebuch noch nicht schicken. Vielleicht braucht es ein Update.");
  if (lage != 1) return ende(kNochmal, "Es hat nicht geantwortet. Ist es eingeschaltet und in der Nähe?");
  if (!n) return ende(2 * kStunde, "");  // alles da
  if (!pruefe(d, n, k)) return ende(kNochmal, "Ein Teil der Antwort ging im Funk verloren.");
  if (k.kennung != s->kennung) {         // ein anderes Wesen als gedacht: Gefragt war nach den Tagen des alten
    s->kennung = k.kennung;
    merken();
    if (gefragt_.tag || neuestes(k.kennung).tag) { s->wieder = t; return; }
  }
  if (k.tag == gefragt_.tag && k.stand == gefragt_.stand) return ende(2 * kStunde, "");
  char a[48];
  snprintf(a, sizeof a, "tagebuch/%08x/%05u", static_cast<unsigned>(k.kennung), k.tag);
  if (!u_.schreiben(a, d, n)) return ende(kNochmal, "Die SD-Karte nimmt nichts an.");
  static char alt[48];
  static int tage;
  tage = 0, a[18] = 0;                   // höchstens kJe Tage, das älteste geht zuerst
  u_.liste(a, [](const char* name, unsigned, void*) { if (!tage++ && strlen(name) < sizeof alt) strcpy(alt, name); }, nullptr);
  if (tage > kJe) u_.loeschen(alt);
  if (!k.fertig) return ende(2 * kStunde, "");  // das von heute, danach kommt keines mehr
  s->wieder = t;                         // gleich das nächste
}
void Blaetter::takt(uint32_t t, const Lernwesen* w, int n, bool frei) {
  if (nr_) {
    uint8_t lage;
    const uint8_t* d;
    unsigned l;
    if (!u_.fertig(nr_, &lage, &d, &l)) return;
    nr_ = 0;
    antwort(t, lage, d, d ? l : 0);
    wer_ = 0;
    return;
  }
  Stand* dran = nullptr;
  for (int i = 0; i < n; ++i) {
    Stand* s = fuer(w[i].id);
    if (!s) continue;
    if (w[i].schlaeft && !s->schlief && s->gemerkt) s->wieder = 0;  // gerade eingeschlafen, das Blatt des Tages ist fertig
    s->schlief = w[i].schlaeft, s->gemerkt = true;
    if (s->wunsch ? !dran || !dran->wunsch : !dran && w[i].schlaeft && t >= s->wieder) dran = s;
  }
  for (Stand& s : s_) if (s.wunsch && !da(s.id, w, n)) s.wunsch = false, sag(s.id, "Es ist gerade nicht in Reichweite.");
  if (!dran || !frei) return;
  gefragt_ = neuestes(dran->kennung);
  char a[40];
  const int l = snprintf(a, sizeof a, "n %u %u %d", static_cast<unsigned>(gefragt_.tag), static_cast<unsigned>(gefragt_.stand), kJe - 1);
  if ((nr_ = u_.frage(dran->id, kTagebuch, a, static_cast<unsigned>(l)))) wer_ = dran->id;
  else dran->wieder = t + kNochmal;
}
const char* Blaetter::hole(uint32_t t, uint32_t id, const Lernwesen* w, int n) {
  Stand* s = da(id, w, n) ? fuer(id) : nullptr;
  if (!s) return "Es ist gerade nicht in Reichweite.";
  s->wunsch = true, s->wieder = t;
  sag(id, "");
  return "";
}
uint32_t Blaetter::holt() const {
  for (const Stand& s : s_) if (s.wunsch) return s.id;
  return wer_;
}
void Blaetter::json(Schreiber& s) {
  laden();
  struct Ort { Schreiber* s; bool erster; } o = {&s, true};
  const char* komma = "";
  s.f("\"tage\":{");
  for (const Stand& x : s_) {
    if (!x.id || !x.kennung) continue;
    char a[48];
    snprintf(a, sizeof a, "tagebuch/%08x/", static_cast<unsigned>(x.kennung));
    s.f("%s\"%u\":[", komma, static_cast<unsigned>(x.id));
    komma = ",", o.erster = true;
    u_.liste(a, [](const char* name, unsigned, void* p) {
      Ort& o = *static_cast<Ort*>(p);
      o.s->f(o.erster ? "%d" : ",%d", atoi(name + 18));
      o.erster = false;
    }, &o);
    s.f("]");
  }
  s.f("},\"holt\":%u,\"hinweis\":{\"id\":%u,\"text\":", static_cast<unsigned>(holt()), static_cast<unsigned>(hinweisFuer_));
  s.text(hinweis_);
  s.f("}");
}
unsigned Blaetter::blatt(uint32_t id, unsigned tag, uint8_t* z, unsigned max) {
  laden();
  char a[48];
  for (const Stand& s : s_) if (s.id == id && s.kennung) return snprintf(a, sizeof a, "tagebuch/%08x/%05u", static_cast<unsigned>(s.kennung), tag & 0xFFFF), u_.lesen(a, z, max);
  return 0;
}

// ---------------------------------------------------------------- Vorlesen
Vorleser::Stand* Vorleser::fuer(uint32_t t, uint32_t id) {
  Stand* alt = s_;
  for (Stand& s : s_) {
    if (s.id == id) return s.zuletzt = t, &s;
    if (!s.id || (alt->id && s.zuletzt < alt->zuletzt)) alt = &s;
    if (!alt->id) break;
  }
  *alt = {id, t + 300, t, static_cast<uint8_t>(Nachschlag::Wissen), 0};  // nach dem Einschalten hat anderes Vorrang
  return alt;
}
void Vorleser::pause(uint32_t t, uint32_t dauer) { fuer(t, w_.id)->wieder = t + dauer, lage_ = Ruhe, nr_ = 0; }
void Vorleser::vergiss() { if (lage_ != Unterwegs) lage_ = Ruhe; }

bool Vorleser::wunsch(uint32_t t, const Lernwesen* w, int n, Wunsch& z) {
  if (lage_ != Ruhe) return false;
  for (int i = 0; i < n; ++i) {
    const Stand* s = fuer(t, w[i].id);
    if (w[i].schlaeft || t < s->wieder) continue;
    w_ = {s->id, s->thema, s->hobby, ""};
    kopiere(w_.name, sizeof w_.name, w[i].name);
    z = w_, lage_ = Sucht;
    return true;
  }
  return false;
}
void Vorleser::nichts(uint32_t t) {
  if (lage_ != Sucht) return;
  fuer(t, w_.id)->thema = w_.thema == Nachschlag::Wissen ? Nachschlag::Hobby : Nachschlag::Wissen;
  pause(t, kStunde / 2);
}
void Vorleser::bringe(uint32_t t, const Nachschlag::Fund& f) {
  if (lage_ != Sucht) return;
  f_ = f, f_.id = w_.id, w_.thema = f.thema, seit_ = t, lage_ = Bereit;
  strcpy(f_.name, w_.name);
}
bool Vorleser::takt(uint32_t t, const Lernwesen* w, int n, bool frei) {
  if (lage_ == Unterwegs) {
    uint8_t lage;
    const uint8_t* d;
    unsigned l;
    if (!u_.fertig(nr_, &lage, &d, &l)) return false;
    if (lage != 1) return pause(t, lage == 2 ? 24 * kStunde : kStunde / 2), false;  // 2: ältere Firmware, oder es ist noch zu klein
    char a[32] = "";
    if (d) memcpy(a, d, l < 31 ? l : 31);
    char* e;
    const long th = strtol(a, &e, 10), ho = strtol(e, nullptr, 10);
    Stand* s = fuer(t, w_.id);
    s->thema = static_cast<uint8_t>(th >= 0 && th < Nachschlag::kThemen ? th : static_cast<long>(Nachschlag::Wissen));
    s->hobby = static_cast<uint8_t>(ho >= 0 && ho < Nachschlag::kHobbys ? ho : 0);
    return pause(t, 2 * kStunde), true;
  }
  if (lage_ != Bereit) return false;
  if (t - seit_ > kStunde) return pause(t, kStunde / 2), false;
  const Lernwesen* x = da(w_.id, w, n);
  if (!frei || !x || x->schlaeft) return false;
  char a[Nachschlag::kText + 16];
  const int l = snprintf(a, sizeof a, "lies %u %u %s", static_cast<unsigned>(w_.thema), static_cast<unsigned>(w_.hobby), f_.text);
  if ((nr_ = u_.frage(w_.id, kTun, a, static_cast<unsigned>(l)))) lage_ = Unterwegs;
  else pause(t, kStunde / 2);
  return false;
}
const char* Vorleser::jetzt(uint32_t t, uint32_t id, const Lernwesen* w, int n) {
  const Lernwesen* x = da(id, w, n);
  if (!x) return "Es ist gerade nicht in Reichweite.";
  if (x->schlaeft) return "Es schläft gerade. Versuch es, wenn es wach ist.";
  if (lage_ == Ruhe || w_.id != id) fuer(t, id)->wieder = t;
  return "";
}
