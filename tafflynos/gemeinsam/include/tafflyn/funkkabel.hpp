// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Dieselben Pakete wie im Heimnetz (draht.hpp), aber über eine serielle Leitung zwischen TafflynOS und seiner Funkbrücke (docs/68-bruecke-am-kabel.md).
// Rahmen wie SLIP (RFC 1055), dahinter eine Prüfsumme: Der Lader im ESP32 spricht auch SLIP, darum hilft derselbe Leser beim Retten.
// Ohne Standardbibliothek, wie draht.hpp
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "tafflyn/draht.hpp"

namespace tafflyn::kabel {

constexpr uint8_t kEnde = 0xC0, kWechsel = 0xDB, kStattEnde = 0xDC, kStattWechsel = 0xDD;
constexpr size_t kPaketMax = draht::kPaketMax;
constexpr size_t kRahmenMax = 2 * (kPaketMax + 2) + 2;
// TafflynOS gibt das Tempo vor und geht eine Stufe tiefer, wenn nichts ankommt oder zu viel kaputt ist. Die Brücke probiert alle durch, bis sie etwas versteht
constexpr uint32_t kTempo[] = {1500000, 921600, 460800, 115200};
constexpr unsigned kTempi = 4;
constexpr uint32_t kProbeMs = 1500;    // so lange horcht die Brücke auf jeder Stufe
constexpr uint32_t kStilleMs = 5000;   // TafflynOS meldet sich jede Sekunde. Danach gilt das Kabel als ab

uint16_t pruefsumme(const uint8_t* p, size_t n);                         // CRC-16/CCITT-FALSE
size_t rahme(uint8_t* ziel, const uint8_t* p, size_t n, bool mitSumme = true);  // Ziel: 2 * (n + 2) + 2

class Leser {
 public:
  explicit Leser(bool mitSumme = true) : summe_(mitSumme) {}
  bool nimm(uint8_t b);                    // true = daten() und n() halten ein ganzes Paket, bis zum nächsten Aufruf
  const uint8_t* daten() const { return p_; }
  size_t n() const { return fertig_; }
  uint32_t kaputt() const { return kaputt_; }  // Rahmen mit falscher Summe
  void leere() { n_ = 0, wechsel_ = zuLang_ = false; }

 private:
  uint8_t p_[kPaketMax + 2];
  size_t n_ = 0, fertig_ = 0;
  uint32_t kaputt_ = 0;
  bool wechsel_ = false, zuLang_ = false, summe_;
};

}  // namespace tafflyn::kabel
