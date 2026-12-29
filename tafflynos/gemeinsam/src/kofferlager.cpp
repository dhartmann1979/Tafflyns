// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "tafflyn/kofferlager.hpp"

#include <string.h>

#include "tafflyn/einzug.hpp"

namespace tafflyn {

void KofferLager::lade(const LagerEintrag* l, size_t n) {
  n_ = 0;
  for (size_t i = 0; i < n && n_ < kPlaetze; ++i) if (l[i].kennung) l_[n_++] = l[i], l_[n_ - 1].name[sizeof l_[0].name - 1] = 0;
}

KofferLager::Ergebnis KofferLager::nimm(const uint8_t* d, size_t n, uint32_t id, uint8_t quelle, uint32_t uhr, uint32_t stand) {
  KofferKopf k;
  if (!liesKoffer(d, n, k)) return Ergebnis::Beschaedigt;
  if (id && k.id != id) return Ergebnis::Fremd;
  size_t i = 0;
  while (i < n_ && l_[i].kennung != k.kennung) ++i;
  const bool neu = i == n_;
  // Wer aus einer Sicherung zurückkam, trägt die höhere Fassung. Das alte Gerät darf sie nicht mehr überschreiben
  if (!neu && k.fassung < l_[i].fassung) return Ergebnis::Veraltet;
  if (stand && stand < uhr) uhr = stand;
  if (!neu && k.fassung == l_[i].fassung && uhr < l_[i].zeit) return Ergebnis::Liegt;  // hier liegt schon ein jüngerer
  if (neu && n_ == kPlaetze) return Ergebnis::Voll;  // nie den Stand eines anderen verdrängen
  LagerEintrag e = neu ? LagerEintrag() : l_[i];
  // Ein Stand von einem früheren Tag bleibt daneben liegen, falls der neue etwas Schlechtes mitbringt
  const bool heben = !neu && uhr / 86400 != e.zeit / 86400;
  if (!k_.lege(k.kennung, d, n, heben)) return Ergebnis::Karte;
  if (heben) e.vorher = e.zeit;
  e.kennung = k.kennung, e.id = k.id, e.fassung = k.fassung, e.zeit = uhr, e.bytes = static_cast<uint32_t>(n);
  e.tage = static_cast<uint16_t>(k.tage), e.stufe = k.stufe, e.form = k.form, e.quelle = quelle;
  strcpy(e.name, k.name);
  l_[i] = e;
  if (neu) ++n_;
  return k_.merke(l_, n_) ? Ergebnis::Liegt : Ergebnis::Karte;
}

bool KofferLager::faellig(uint32_t id, bool laedt, uint32_t uhr) const {
  uint32_t zuletzt = 0;  // auf einem Gerät können nacheinander mehrere gelebt haben
  for (size_t i = 0; i < n_; ++i) if (l_[i].id == id && l_[i].zeit > zuletzt) zuletzt = l_[i].zeit;
  return uhr < zuletzt || uhr - zuletzt >= (laedt ? kLadenAlleS : kAlleS);
}

const char* lagerText(KofferLager::Ergebnis e) {
  switch (e) {
    case KofferLager::Ergebnis::Liegt: return "";
    case KofferLager::Ergebnis::Beschaedigt: return "Der Stand kam nicht heil an.";
    case KofferLager::Ergebnis::Fremd: return "Dort lebt inzwischen jemand anderes.";
    case KofferLager::Ergebnis::Veraltet: return "Auf der Basis liegt schon eine neuere Fassung.";
    case KofferLager::Ergebnis::Voll: return "Auf der Basis ist kein Platz für noch ein Tafflyn.";
    case KofferLager::Ergebnis::Karte: return "Die SD-Karte nimmt nichts an.";
  }
  return "";
}

}  // namespace tafflyn
