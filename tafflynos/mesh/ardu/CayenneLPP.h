// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Nur, was der Repeater an Messwerten verschickt: Spannung und Temperatur im Format „Cayenne Low Power Payload“
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
#define LPP_TEMPERATURE 103
#define LPP_VOLTAGE 116
class CayenneLPP {
  uint8_t* d_;
  uint8_t max_, n_ = 0;
  uint8_t dazu(uint8_t kanal, uint8_t art, int v) {
    if (n_ + 4 > max_) return 0;
    d_[n_++] = kanal, d_[n_++] = art, d_[n_++] = static_cast<uint8_t>(v >> 8), d_[n_++] = static_cast<uint8_t>(v);
    return n_;
  }
 public:
  explicit CayenneLPP(uint8_t max) : d_(new uint8_t[max]), max_(max) {}
  ~CayenneLPP() { delete[] d_; }
  CayenneLPP(const CayenneLPP&) = delete;
  void reset() { n_ = 0; }
  uint8_t getSize() const { return n_; }
  uint8_t* getBuffer() { return d_; }
  uint8_t addVoltage(uint8_t k, float v) { return dazu(k, LPP_VOLTAGE, static_cast<int>(lroundf(v * 100))); }
  uint8_t addTemperature(uint8_t k, float v) { return dazu(k, LPP_TEMPERATURE, static_cast<int>(lroundf(v * 10))); }
};
