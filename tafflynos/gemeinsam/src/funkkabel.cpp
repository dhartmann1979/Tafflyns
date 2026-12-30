// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "tafflyn/funkkabel.hpp"

namespace tafflyn::kabel {

uint16_t pruefsumme(const uint8_t* p, size_t n) {
  uint16_t c = 0xFFFF;
  while (n--) {
    uint8_t x = static_cast<uint8_t>(c >> 8 ^ *p++);
    x ^= x >> 4;
    c = static_cast<uint16_t>(c << 8 ^ x << 12 ^ x << 5 ^ x);
  }
  return c;
}

size_t rahme(uint8_t* z, const uint8_t* p, size_t n, bool mitSumme) {
  size_t l = 0;
  const auto dazu = [&](uint8_t b) {
    if (b == kEnde) z[l++] = kWechsel, z[l++] = kStattEnde;
    else if (b == kWechsel) z[l++] = kWechsel, z[l++] = kStattWechsel;
    else z[l++] = b;
  };
  z[l++] = kEnde;  // beendet auch, was vorher an Störungen kam
  for (size_t i = 0; i < n; ++i) dazu(p[i]);
  if (mitSumme) {
    const uint16_t c = pruefsumme(p, n);
    dazu(static_cast<uint8_t>(c >> 8)), dazu(static_cast<uint8_t>(c));
  }
  z[l++] = kEnde;
  return l;
}

bool Leser::nimm(uint8_t b) {
  if (b == kEnde) {
    const size_t n = n_;
    const bool gut = !zuLang_ && !wechsel_;
    leere();
    if (!n) return false;
    if (!summe_) return fertig_ = n, gut;
    if (!gut || n < 3 || pruefsumme(p_, n)) return ++kaputt_, false;  // über die eigene Summe gerechnet kommt 0 heraus
    fertig_ = n - 2;
    return true;
  }
  if (b == kWechsel) return wechsel_ = true, false;
  if (wechsel_) wechsel_ = false, b = b == kStattEnde ? kEnde : b == kStattWechsel ? kWechsel : b;
  if (n_ < sizeof p_) p_[n_++] = b;
  else zuLang_ = true;
  return false;
}

}  // namespace tafflyn::kabel
