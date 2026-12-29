// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Der neueste Stand jedes Tafflyns auf TafflynOS (docs/65-abgleich.md), gleich ob es auf einem Gerät oder in einer App lebt.
// Ein Tafflyn lebt immer nur an einem Ort. Hier liegt eine Kopie, die nie von selbst zum Leben erwacht.
// Ohne Standardbibliothek, weil derselbe Quelltext in TafflynOS und in den Tests läuft. Das Paket ist dasselbe wie in sicherung.hpp
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace tafflyn {

struct LagerEintrag {                              // gespeichert: neue Felder nur hinten anhängen
  enum Quelle : uint8_t { Geraet = 0, App = 1 };
  uint32_t kennung = 0, id = 0, fassung = 0;       // das Tafflyn, sein Gerät, siehe sicherung.hpp
  uint32_t zeit = 0, vorher = 0;                   // Unix-Zeit dieses Stands und des aufgehobenen älteren, 0 = keiner
  uint32_t bytes = 0;
  uint16_t tage = 0;
  uint8_t stufe = 0, form = 0, quelle = Geraet;
  char name[25] = "";
};

class ILagerKarte {
 public:
  virtual ~ILagerKarte() = default;
  // Beide gelten ganz oder gar nicht. vorher: der bisherige Stand bleibt als älterer liegen
  virtual bool lege(uint32_t kennung, const uint8_t* d, size_t n, bool vorher) = 0;
  virtual bool merke(const LagerEintrag* l, size_t n) = 0;
};

class KofferLager {
 public:
  static constexpr size_t kPlaetze = 60;
  static constexpr uint32_t kAlleS = 6 * 3600, kLadenAlleS = 3600;  // wie SicherungsPlan auf der Mini-Basis
  enum class Ergebnis : uint8_t { Liegt, Beschaedigt, Fremd, Veraltet, Voll, Karte };
  explicit KofferLager(ILagerKarte& k) : k_(k) {}
  void lade(const LagerEintrag* l, size_t n);
  // id: von wem er kommen soll, 0 = gleich. uhr: Unix-Zeit
  Ergebnis nimm(const uint8_t* d, size_t n, uint32_t id, uint8_t quelle, uint32_t uhr, uint32_t stand = 0);  // stand: von wann er ist, 0 = von jetzt
  bool faellig(uint32_t id, bool laedt, uint32_t uhr) const;
  size_t anzahl() const { return n_; }
  const LagerEintrag* eintraege() const { return l_; }

 private:
  ILagerKarte& k_;
  LagerEintrag l_[kPlaetze];
  size_t n_ = 0;
};
const char* lagerText(KofferLager::Ergebnis e);    // leer = liegt

}  // namespace tafflyn
