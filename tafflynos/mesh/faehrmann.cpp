// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "faehrmann.h"

#include <Packet.h>
#include <SHA256.h>
#include <string.h>

static bool um(uint32_t jetzt, uint32_t wann) { return static_cast<int32_t>(jetzt - wann) >= 0; }

bool Faehrmann::lies(const uint8_t* d, int n, Blick& b) {
  if (n < 3 || n > 255 || d[0] >> PH_VER_SHIFT) return false;
  const uint8_t route = d[0] & PH_ROUTE_MASK;
  int i = 1 + (route == ROUTE_TYPE_TRANSPORT_FLOOD || route == ROUTE_TYPE_TRANSPORT_DIRECT ? 4 : 0);
  if (i >= n) return false;
  b.direkt = route == ROUTE_TYPE_DIRECT || route == ROUTE_TYPE_TRANSPORT_DIRECT;
  b.art = d[0] >> PH_TYPE_SHIFT & PH_TYPE_MASK;
  b.laenge = d[i++];
  b.zahl = b.laenge & 63, b.groesse = static_cast<uint8_t>((b.laenge >> 6) + 1);
  b.weg = d + i;
  // Bei der Wegspur steht dort die Zahl der Messwerte, keine Kennungen
  const int w = b.direkt && b.art == PAYLOAD_TYPE_TRACE ? b.laenge : b.zahl * b.groesse;
  if (b.groesse > 3 || w > 64 || i + w >= n) return false;
  b.inhalt = d + i + w, b.m = n - i - w;
  // Wie der Fingerabdruck von MeshCore. Bei festem Weg gehört die Stelle dazu: Dasselbe Paket ist auf jeder Etappe ein neues
  SHA256 s;
  s.update(&b.art, 1);
  if (b.direkt) s.update(&b.laenge, 1), s.update("d", 1);
  s.update(b.inhalt, static_cast<size_t>(b.m));
  s.finalize(b.h, sizeof b.h);
  return true;
}

Faehrmann::Merk* Faehrmann::finde(const uint8_t* h, uint32_t ms) {
  for (int i = 0; i < gN_; ++i) if (!memcmp(g_[i].h, h, 8) && ms - g_[i].ms < kGedaechtnis) return &g_[i];
  return nullptr;
}
Faehrmann::Merk* Faehrmann::merke(const uint8_t* h, uint32_t ms) {
  if (Merk* m = finde(h, ms)) return m;
  Merk& m = g_[zN_++ % kMerken];
  if (gN_ < kMerken) ++gN_;
  m = {};
  memcpy(m.h, h, 8);
  m.ms = ms;
  return &m;
}

Faehrmann::Mitglied* Faehrmann::wer(const uint8_t* id) {
  for (int i = 0; i < mN_; ++i) if (!memcmp(m_[i].id, id, 4)) return &m_[i];
  return nullptr;
}
void Faehrmann::mitglied(const uint8_t* id, bool da) {
  Mitglied* m = wer(id);
  if (!da) { if (m) *m = m_[--mN_]; return; }
  if (m || mN_ == kMitglieder || !memcmp(id, ich_, 4)) return;
  m_[mN_] = {};
  memcpy(m_[mN_++].id, id, 4);
}
bool Faehrmann::anBruecke(const uint8_t* h, uint8_t n) const {
  for (int i = 0; i < mN_; ++i) if (!memcmp(m_[i].id, h, n)) return true;
  return false;
}
bool Faehrmann::hoere(const uint8_t* id, uint32_t ms) const {
  for (int i = 0; i < mN_; ++i) if (!memcmp(m_[i].id, id, 4)) return m_[i].jemals && ms - m_[i].gehoert < kHoerweite;
  return false;
}

void Faehrmann::gehoert(const uint8_t* d, int n, uint32_t dauer, uint32_t ms) {
  luftNeu_ += dauer;
  Blick b;
  if (!lies(d, n, b)) return;
  // Wer stand zuletzt im Weg? Den höre ich also selbst
  if (!b.direkt) for (int i = 0; i < mN_; ++i) {
    const bool er = b.zahl ? !memcmp(b.weg + (b.zahl - 1) * b.groesse, m_[i].id, b.groesse) : b.art == PAYLOAD_TYPE_ADVERT && b.m >= 32 && !memcmp(b.inhalt, m_[i].id, 4);
    if (er) m_[i].gehoert = ms, m_[i].jemals = true;
  }
  Merk* m = merke(b.h, ms);
  // Führt der Weg über mich oder eine andere Brücke, beweist das keine eigene Funkstrecke
  bool eigen = false;
  if (!b.direkt && (m->art & Her)) for (int i = 0; i < b.zahl; ++i) {
    const uint8_t* h = b.weg + i * b.groesse;
    if (!memcmp(h, ich_, b.groesse) || (memcmp(h, m->von, b.groesse) && anBruecke(h, b.groesse))) eigen = true;
  }
  if (!eigen) m->art |= Luft;
  for (Wart& w : w_) if (w.n && !memcmp(w.h, b.h, 8)) w.n = 0, ++z_.luft;  // jemand war schneller
}

bool Faehrmann::hinueber(const uint8_t* d, int n, uint32_t dauer, uint32_t ms) {
  luftNeu_ += dauer;
  Blick b;
  if (!lies(d, n, b)) return false;
  Merk* m = merke(b.h, ms);
  if (m->art & (Her | Hin)) return ++z_.doppelt, false;
  bool fremd = !mN_;
  if (b.direkt) {
    if (b.art == PAYLOAD_TYPE_CONTROL || b.art == PAYLOAD_TYPE_ADVERT) fremd = true;
    else if (b.art == PAYLOAD_TYPE_TRACE) {
      const int g = b.m > 9 ? 1 << (b.inhalt[8] & 3) : 9, ab = 9 + b.laenge * g;
      fremd |= g > 4 || ab + g > b.m || !anBruecke(b.inhalt + ab, static_cast<uint8_t>(g));
    } else if (b.zahl) fremd |= !anBruecke(b.weg, b.groesse);
    else fremd |= b.art != PAYLOAD_TYPE_ACK && !anBruecke(b.inhalt, 1);  // letzte Etappe: Das Ziel steht im Inhalt
  } else {
    fremd |= b.zahl > 16;
  }
  if (fremd) return ++z_.fremd, false;
  m->art |= Hin;
  return ++z_.hin, true;
}

void Faehrmann::herueber(const uint8_t* d, int n, const uint8_t* von, uint32_t dauer, uint32_t zufall, uint32_t ms) {
  Blick b;
  if (!lies(d, n, b)) return;
  Merk* m = finde(b.h, ms);
  Mitglied* w = wer(von);
  if (m && (m->art & (Luft | Hin | Her))) {
    // Schon aus der Luft bekannt: So lernt er, dass es dorthin auch per Funk geht
    if (w && !(m->art & (Her | Hin | Gezaehlt))) w->auchFunk = w->auchFunk * .9f + .1f, m->art |= Gezaehlt;
    ++(m->art & Luft ? z_.luft : z_.doppelt);
    m->art |= Her;
    return;
  }
  m = merke(b.h, ms);
  m->art = Her, m->dauer = dauer;
  memcpy(m->von, von, 4);
  if (b.art == PAYLOAD_TYPE_ADVERT && b.m >= 32) {  // dieselbe Vorstellung höchstens alle 30 Minuten
    int i = 0;
    while (i < vN_ && memcmp(vorst_[i].id, b.inhalt, 4)) ++i;
    if (i < vN_ && ms - vorst_[i].ms < 30 * 60000) return void(++z_.knapp);
    if (i == vN_) { if (vN_ < kVorst) ++vN_; else { i = 0; for (int k = 1; k < kVorst; ++k) if (ms - vorst_[k].ms > ms - vorst_[i].ms) i = k; } }
    memcpy(vorst_[i].id, b.inhalt, 4);
    vorst_[i].ms = ms;
  }
  Wart* p = nullptr;
  for (Wart& q : w_) if (!q.n) { p = &q; break; }
  if (!p) return void(++z_.knapp);
  int nah = 0;
  for (int i = 0; i < mN_; ++i) nah += memcmp(m_[i].id, von, 4) && hoere(m_[i].id, ms);
  uint32_t warte = 0;
  if (!b.direkt) {
    if (w && w->auchFunk > .5f) warte = 6 * dauer;
    else if (w && (w->auchFunk > .15f || hoere(von, ms))) warte = 3 * dauer;
    if (nah) warte += zufall % static_cast<uint32_t>(nah + 2) * 2 * dauer;
  }
  p->n = static_cast<uint8_t>(n), p->ab = ms + warte, p->dauer = dauer;
  memcpy(p->h, b.h, 8);
  memcpy(p->d, d, static_cast<size_t>(n));
  p->klasse = b.direkt ? 0 : b.art == PAYLOAD_TYPE_ADVERT ? 3 : b.art == PAYLOAD_TYPE_GRP_TXT || b.art == PAYLOAD_TYPE_GRP_DATA || b.art > PAYLOAD_TYPE_TRACE ? 2 : 1;
}

// Zwanzig Sendedauern nach der Ankunft steht fest, ob ein Paket auch durch die Luft kam
void Faehrmann::zaehle(uint32_t ms) {
  for (int i = 0; i < gN_; ++i) {
    Merk& m = g_[i];
    if (!(m.art & Her) || (m.art & Gezaehlt) || !m.dauer || ms - m.ms < 20 * m.dauer) continue;
    m.art |= Gezaehlt;
    if (Mitglied* w = wer(m.von)) w->auchFunk = w->auchFunk * .9f + (m.art & Luft ? .1f : 0);
  }
}

int Faehrmann::naechstes(uint8_t* z, bool funk, uint32_t ms) {
  if (!topfDa_) topfDa_ = true, topfAb_ = ms;
  if (const uint32_t s = (ms - topfAb_) / 1000) {
    topfAb_ += s * 1000;
    const float a = s < 300 ? static_cast<float>(s) / 300 : 1;
    belegt_ += (static_cast<float>(luftNeu_) / static_cast<float>(s * 1000) - belegt_) * a;
    luftNeu_ = 0;
    // Bis 12 % Belegung ist Platz, ab 30 % stören sich die Sender gegenseitig
    const float frei = belegt_ <= .12f ? 1 : belegt_ >= .3f ? 0 : (.3f - belegt_) / .18f;
    const int64_t voll = static_cast<int64_t>(topf_) + static_cast<int64_t>(static_cast<float>(s) * (10 + 50 * frei));
    topf_ = voll > kTopf ? kTopf : static_cast<int32_t>(voll);
    zaehle(ms);
  }
  Wart* p = nullptr;
  for (Wart& w : w_) if (w.n && um(ms, w.ab) && (!p || w.klasse < p->klasse || (w.klasse == p->klasse && static_cast<int32_t>(w.ab - p->ab) < 0))) p = &w;
  if (!p) return 0;
  static const int32_t grenze[] = {-kTopf / 3, 0, kTopf / 3, kTopf * 2 / 3};
  const int n = p->n;
  p->n = 0;
  if (funk) {
    if (topf_ < grenze[p->klasse]) return ++z_.knapp, 0;
    topf_ -= static_cast<int32_t>(p->dauer);
  }
  memcpy(z, p->d, static_cast<size_t>(n));
  return ++z_.her, n;
}
