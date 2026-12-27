// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Der Equalizer: rechnet eine MP3 beim Abspielen in eine WAV um und stellt dabei zehn Bänder. Die Länge steht vorher fest, springen geht auch
#pragma once
#include "etikett.h"

class Klangwerk : public Quelle {
 public:
  static constexpr int kBaender = 10, kDb = 12;
  static const int kHz[kBaender];
  explicit Klangwerk(Quelle& q) : q_(q) {}
  ~Klangwerk() override;
  bool oeffne();                        // false: keine MP3, mit der es umgehen kann
  void stelle(const int8_t* db);        // -12 bis 12 je Band, auch mitten im Lied
  size_t lies(uint32_t ab, void* z, size_t n) override;  // WAV samt Kopf. Bricht die Datei ab, kommt Stille

 private:
  struct Innen;
  void suche(uint32_t wert);
  bool rahmen();
  Quelle& q_;
  Innen* i_ = nullptr;
};
