// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Das Ohr: findet Anfang und Ende eines Satzes und erkennt den Namen des Tafflyns, ganz ohne Internet.
// Den Namen bringt man ihm bei, indem man ihn dreimal sagt. Verglichen wird die Klangfarbe (MFCC) mit DTW, darum geht jeder Name.
#pragma once
#include <stddef.h>
#include <stdint.h>

class Ohr {
 public:
  static constexpr unsigned kHz = 16000, kSchritt = 160;  // 10 ms
  static constexpr int kWerte = 13, kBaender = 24, kLang = 120, kMuster = 3;
  struct Muster { uint8_t n = 0; int8_t w[kLang][kWerte]; };

  Ohr();
  // Immer kSchritt Werte. Gibt zurück, was gerade passiert ist
  enum class Was : uint8_t { Nichts, Anfang, Ende };
  Was hoere(const int16_t* d);
  // Nach Ende: das zuletzt Gehörte als Muster. false: zu kurz oder zu lang für einen Namen
  // hoechstens: nur so viele Schritte vom Anfang, um einen Namen am Satzanfang zu finden (0 = alles)
  bool muster(Muster& m, int hoechstens = 0) const;
  int laenge() const { return ruhig_; }  // des letzten Satzes in Schritten, mit Stille am Ende
  // Wie gut der Name am Anfang des letzten Satzes passt. dahinter: Es folgt noch etwas
  float name(const Muster* gelernt, int n, bool* dahinter) const;
  // Bis zu diesem Abstand gilt der Name als erkannt. Wer ihn beim Beibringen ungleichmäßig sagt, bekommt etwas mehr Spielraum.
  // Lieber einmal überhören als bei einem fremden Satz aufwachen, denn danach geht Ton an den eingestellten Dienst
  static float grenze(const Muster* gelernt, int n);
  static float abstand(const Muster& a, const Muster& b);  // 0 = gleich
  float pegel() const { return laut_; }
  int nachlauf = 45;  // so viele stille Schritte beenden einen Satz

 private:
  void werte(const int16_t* d, float* w);
  float fenster_[400], mel_[kBaender][257], cos_[kWerte][kBaender];
  int16_t alt_[400] = {};
  float grund_ = 60, laut_ = 0, block_[20], min_ = 1e9f;
  int bN_ = 0, bZ_ = 0;
  int ruhig_ = 0, stimme_ = 0, n_ = 0, stimmeBis_ = 0;
  bool im_ = false;
  float w_[kLang + 40][kBaender];
};
