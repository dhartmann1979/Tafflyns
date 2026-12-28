// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Chronik von Tafflyns Welt für das Museum (docs/54-welt.md): vergleicht, wer jetzt da ist, mit dem letzten Mal und meldet, was geschah.
// Ohne Standardbibliothek, weil derselbe Quelltext in TafflynOS und in den Tests läuft.
#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace tafflyn {

struct ChronikWer {
  uint32_t id = 0;                         // sein Gerät, bei Bewohnern das letzte
  uint32_t kennung = 0;                    // nur wer in Tafflyns Welt wohnt, siehe einzug.hpp. 0 = lebt auf einem Gerät
  uint8_t stufe = 0, beruf = 0;            // wie Bewohner in draht.hpp
  char name[26] = "";
};

class Chronik {
 public:
  enum class Was : uint8_t { Kam = 1, Heim, Ging, Kind, Beruf, Alt };  // gespeichert, nie umnummerieren
  static constexpr size_t kLeute = 240;    // 200 Bewohner und 40 Geräte
  using Melde = void (*)(Was was, const ChronikWer& wer, uint8_t vorher, void* p);

  void lade(const ChronikWer* l, size_t n) {
    n_ = n < kLeute ? n : kLeute;
    for (size_t i = 0; i < n_; ++i) l_[i] = l[i];
    neu_ = false;
  }
  const ChronikWer* leute() const { return l_; }
  size_t anzahl() const { return n_; }

  // true = etwas ist anders als beim letzten Mal und gehört gespeichert. Beim allerersten Mal wird nur gemerkt, wer da ist
  bool vergleiche(const ChronikWer* j, size_t n, Melde melde, void* p) {
    bool anders = neu_;
    auto sag = [&](Was w, const ChronikWer& x, uint8_t vorher = 0) { if (!neu_) melde(w, x, vorher, p); };
    for (size_t i = n_; i-- > 0;) {        // zurück auf ein Gerät oder in die App
      if (!l_[i].kennung || suche(j, n, l_[i].kennung, 0) < n) continue;
      sag(Was::Heim, l_[i]);
      streiche(i);
      anders = true;
    }
    for (size_t i = 0; i < n; ++i) {
      const ChronikWer& x = j[i];
      if (!x.kennung) continue;
      const size_t k = suche(l_, n_, x.kennung, 0);
      if (k < n_) { anders |= weiter(l_[k], x, sag); continue; }
      const size_t g = suche(l_, n_, 0, x.id);
      if (g < n_ && !strcmp(l_[g].name, x.name)) streiche(g);
      if (!dazu(x)) continue;
      sag(Was::Kam, x);
      anders = true;
    }
    for (size_t i = 0; i < n; ++i) {
      const ChronikWer& x = j[i];
      if (x.kennung || eingezogen(j, n, x)) continue;
      const bool ei = !x.stufe || !x.name[0];
      const size_t k = suche(l_, n_, 0, x.id);
      if (k == n_) {
        ChronikWer y = x;
        if (ei) y.stufe = 0;
        if (!dazu(y)) continue;
        if (y.stufe == 1) sag(Was::Kind, y);
        anders = true;
        continue;
      }
      ChronikWer& a = l_[k];
      if (x.stufe < a.stufe) {             // auf dem Gerät ist ein neues Leben
        sag(Was::Ging, a);
        a = x;
        if (ei) a.stufe = 0;
        if (a.stufe == 1) sag(Was::Kind, a);
        anders = true;
      } else if (ei) {
        continue;                          // sein Name kommt noch
      } else if (!a.stufe) {
        a = x;
        if (a.stufe == 1) sag(Was::Kind, a);
        anders = true;
      } else {
        anders |= weiter(a, x, sag);
      }
    }
    neu_ = false;
    return anders;
  }

 private:
  static size_t suche(const ChronikWer* l, size_t n, uint32_t kennung, uint32_t id) {
    size_t i = 0;
    while (i < n && (l[i].kennung != kennung || (!kennung && l[i].id != id))) ++i;
    return i;
  }
  // Das Gerät meldet noch, wer schon hier wohnt
  static bool eingezogen(const ChronikWer* j, size_t n, const ChronikWer& x) {
    for (size_t i = 0; i < n; ++i)
      if (j[i].kennung && j[i].id == x.id && x.stufe >= 4 && !strcmp(j[i].name, x.name)) return true;
    return false;
  }
  template <class F> static bool weiter(ChronikWer& a, const ChronikWer& x, F& sag) {
    if (a.stufe == x.stufe && a.beruf == x.beruf && a.id == x.id && !strcmp(a.name, x.name)) return false;
    const ChronikWer alt = a;
    a = x;
    if (alt.beruf && x.beruf && alt.beruf != x.beruf) sag(Was::Beruf, x, alt.beruf);
    if (alt.stufe < 5 && x.stufe >= 5) sag(Was::Alt, x);
    return true;
  }
  bool dazu(const ChronikWer& x) {
    if (n_ == kLeute) return false;
    l_[n_++] = x;
    return true;
  }
  void streiche(size_t i) { l_[i] = l_[--n_]; }

  ChronikWer l_[kLeute];
  size_t n_ = 0;
  bool neu_ = true;
};

}  // namespace tafflyn
