// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "badgefunk.h"

#include <stdio.h>
#include <string.h>

using namespace tafflyn::badge;
using Lauf = tafflyn::badge::Stand;
static constexpr uint32_t kStilleMs = 10000;                // so lange ohne Wunsch, dann ist Schluss
Badgefunk* Badgefunk::s_;

void Badgefunk::empfangen(const uint8_t* d, unsigned n) {
  Wunsch w;
  if (!n) return;
  if (tafflyn::badge::lies(d, n, w)) {
    neu_ |= w.lauf != w_.lauf;
    w_ = w, wunschMs_ = u_.ms();
  } else if (d[0] == uint8_t(Art::Quittung)) {
    raus_.quittung(d, n, u_.ms());
  } else if (rein_.nimm(d, n)) {
    uint8_t q[4];
    sag_(q, unsigned(rein_.quittung(q)));
  }
}
void Badgefunk::lage() {
  uint8_t z[8];
  lageMs_ = u_.ms();
  sag_(z, unsigned(baue(z, l_)));
}
void Badgefunk::stand(Lauf s, Grund g) { l_.stand = s, l_.grund = g, lage(); }
bool Badgefunk::gilt() {
  if (u_.ms() - lageMs_ >= 1000) lage();
  return !neu_ && w_.was != Was::Aus && u_.ms() - wunschMs_ < kStilleMs;
}

void Badgefunk::fund(const uint8_t adresse[6], uint8_t typ, int8_t rssi, const uint8_t* d, unsigned n) {
  if (l_.stand != Lauf::Sucht) return;
  Fund f;
  memcpy(f.adresse, adresse, 6);
  f.typ = typ, f.rssi = rssi, f.art = erkenne(d, n);
  const uint32_t ms = u_.ms();
  unsigned i = 0;
  while (i < nf_ && memcmp(f_[i].adresse, adresse, 6)) ++i;
  if (i == nf_) {
    if ((f.art == Badge::Fremd && !gemeint(adresse, w_.adresse)) || i == sizeof f_ / sizeof *f_) return;
    memcpy(f_[nf_++].adresse, adresse, 6);
    f_[i].art = Badge::Fremd, f_[i].ms = ms - 1000;
  }
  const bool neu = f.art != Badge::Fremd && f.art != f_[i].art;  // der Name steht oft erst in der zweiten Hälfte der Ankündigung
  if (neu) f_[i].art = f.art;
  if (!neu && ms - f_[i].ms < 1000) return;
  f_[i].ms = ms, f.art = f_[i].art;
  uint8_t z[12];
  sag_(z, unsigned(baue(z, f)));
}
void Badgefunk::meldung(uint16_t griff, const uint8_t* d, unsigned n) {
  if (griff != zurueck_ || !n || n > kMeldung) return;
  if (nPuffer_ + 1 + n > sizeof puffer_) { ueber_ = true; return; }
  puffer_[nPuffer_] = uint8_t(n);
  memcpy(puffer_ + nPuffer_ + 1, d, n);
  nPuffer_ += 1 + n;
}

Grund Badgefunk::oeffne(const Wunsch& w) {
  uint16_t ab, bis, melden;
  hin_ = zurueck_ = 0, nPuffer_ = 0, ueber_ = false, l_.stueck = 20;
  if (!bt_.verbinde(w.adresse, w.typ, 15000)) return Grund::KeineVerbindung;
  if (bt_.mtuAushandeln() == Bluetooth::kStumm) return Grund::KeineVerbindung;
  const unsigned mtu = bt_.mtu() - 3;
  l_.stueck = uint8_t(mtu < kMeldung ? mtu : kMeldung);
  if (bt_.willKoppeln()) bt_.koppeln();
  if (bt_.dienst(w.dienst == Dienst::Update ? 0xAE00 : 0xAA00, ab, bis)) return Grund::KeineVerbindung;
  if (!ab) return Grund::FalscherDienst;
  Bluetooth::Merkmal m[12];
  unsigned n;
  if (bt_.merkmale(ab, bis, m, 12, n)) return Grund::KeineVerbindung;
  for (unsigned i = 0; i < n; ++i) {
    if (m[i].uuid == 0xAE01 || m[i].uuid == 0xAA01) hin_ = m[i].griff;
    if (m[i].uuid == 0xAE02 || m[i].uuid == 0xAA02) zurueck_ = m[i].griff;
  }
  if (!hin_ || !zurueck_) return Grund::FalscherDienst;
  for (unsigned i = 0; i < n; ++i) if (m[i].griff > zurueck_ && m[i].griff - 2 < bis) bis = uint16_t(m[i].griff - 2);
  if (bt_.beschreibung(uint16_t(zurueck_ + 1), bis, 0x2902, melden)) return Grund::KeineVerbindung;
  if (!melden) return Grund::FalscherDienst;
  for (int mal = 0; mal < 2; ++mal) {
    static const uint8_t ein[2] = {1, 0};
    const int r = bt_.schreibe(melden, ein, 2);
    if (!r) return Grund::Keiner;
    if (r == Bluetooth::kStumm) return Grund::KeineVerbindung;
    if (mal || !bt_.koppeln()) break;                       // Es will erst gekoppelt sein
  }
  return Grund::Kopplung;
}

void Badgefunk::reiche() {
  unsigned i = 0;                                           // so viel vom vordersten Stück ist hinaus
  for (uint32_t wegMs = 0; gilt();) {
    bt_.takt();
    const uint32_t ms = u_.ms();
    size_t n;
    bool ruhig = true;
    while (const uint8_t* d = bt_.verbunden() ? rein_.vorn(n) : nullptr) {
      const unsigned k = n - i < l_.stueck ? unsigned(n) - i : l_.stueck;
      if (!bt_.wirf(hin_, d + i, k)) break;                 // alle Puffer unterwegs
      ruhig = false;
      if ((i += k) < n) continue;
      uint8_t q[4];
      i = 0, rein_.weiter();
      sag_(q, unsigned(rein_.quittung(q)));
    }
    unsigned ab = 0;
    while (ab < nPuffer_ && raus_.platz()) {
      const uint8_t* d = raus_.lege(puffer_ + ab + 1, puffer_[ab], ms, n);
      ab += 1u + puffer_[ab];
      sag_(d, unsigned(n));
    }
    memmove(puffer_, puffer_ + ab, nPuffer_ -= ab);
    while (const uint8_t* d = raus_.nochmal(ms, n)) sag_(d, unsigned(n));
    if (ueber_) ueber_ = false, bt_.trenne();               // Fehlt ein Byte, versteht der Badgeruf nichts mehr
    if (!bt_.verbunden()) {
      if (!wegMs) wegMs = ms | 1;                           // erst alles abliefern, was das Badge noch sagte
      if ((!nPuffer_ && raus_.leer()) || ms - wegMs > 3000) return stand(Lauf::Getrennt);
    }
    u_.schlaf(ruhig ? 2 : 1);
  }
}

void Badgefunk::uebernimm() {
  neu_ = false;
  rein_.neu(w_.lauf), raus_.neu(w_.lauf);
  l_ = Lage(), l_.lauf = w_.lauf;
  lage();
}
void Badgefunk::lauf() {
  if (!neu_) {                                              // erledigt oder nichts zu tun
    if (bt_.laeuft()) bt_.takt();
    if (l_.stand == Lauf::Aus && w_.was == Was::Aus) return;
    if (!gilt()) stelle();
    return;
  }
  uebernimm();
  if (w_.was == Was::Aus) return stelle();
  bt_.weiter = [] { return s_->gilt(); };
  // Das Einschalten samt Nachtrag dauert Sekunden. Wer so lange nichts hört oder sich inzwischen etwas anderes wünscht, hielte uns für tot
  bt_.nebenbei = [] { if (s_->neu_) s_->uebernimm(); else if (s_->u_.ms() - s_->lageMs_ >= 1000) s_->lage(); };
  const bool an = bt_.start();
  bt_.nebenbei = nullptr;
  if (neu_) uebernimm();
  const Wunsch w = w_;
  if (w.was == Was::Aus) return stelle();
  if (!an) return stand(Lauf::Gescheitert, Grund::Funk);
  bt_.trenne();
  if (w.was == Was::Suchen) {
    nf_ = 0;
    if (!bt_.suche(true)) return bt_.aus(), stand(Lauf::Gescheitert, Grund::Funk);
    return stand(Lauf::Sucht);
  }
  stand(Lauf::Verbindet);
  Grund g = Grund::KeineVerbindung;
  *befund_ = 0;
  // Ein schneller Abriss gleich nach dem Kontakt ist bei Bluetooth normal, darum mehrere Anläufe
  const uint32_t seit = u_.ms();
  for (int mal = 0; mal < 6 && gilt() && (mal < 2 || u_.ms() - seit < 40000); ++mal) {
    if (mal) { bt_.trenne(); for (const uint32_t ab = u_.ms(); gilt() && u_.ms() - ab < 1500; u_.schlaf(20)) bt_.takt(); }
    if (g = oeffne(w); g == Grund::Keiner) break;
    const size_t k = strlen(befund_);
    snprintf(befund_ + k, sizeof befund_ - k, "%s%d: %s", k ? " | " : "", mal + 1, g == Grund::FalscherDienst ? "Dienst fehlt" : bt_.fehler());
    if (g == Grund::FalscherDienst) break;
  }
  if (g != Grund::Keiner) {
    if (gilt()) stand(Lauf::Gescheitert, g);
    return bt_.trenne();
  }
  bt_.langePakete();
  stand(Lauf::Verbunden);
  reiche();
  bt_.trenne();
}
// Der Chip bleibt wach, sein Nachtrag brauchte sonst jedes Mal Sekunden. Er hört und sendet dann aber nichts
void Badgefunk::stelle() {
  w_.was = Was::Aus;
  if (bt_.laeuft()) {
    bt_.trenne();
    if (!bt_.suche(false)) bt_.aus();
  }
  stand(Lauf::Aus);
}
