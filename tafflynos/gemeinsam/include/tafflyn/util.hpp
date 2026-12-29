// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Kleine Hilfsfunktionen, die überall gebraucht werden.
// Alles hier ist plattformunabhängig (läuft auf dem ESP32-S3 und am PC).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>

namespace tafflyn {

constexpr uint32_t kMinute = 60;
constexpr uint32_t kHour = 3600;
constexpr uint32_t kDay = 86400;

// NaN (kaputter Spielstand) wird zur Untergrenze, damit es sich nicht durch alle Werte frisst
inline float clampf(float v, float lo, float hi) { return v >= lo ? (v > hi ? hi : v) : lo; }
inline float clamp01(float v) { return clampf(v, 0.f, 1.f); }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline float smoothstep(float e0, float e1, float x) {
  float t = clamp01((x - e0) / (e1 - e0));
  return t * t * (3.f - 2.f * t);
}

// Deterministischer Zufall (xorshift64*). Gleiche Saat = gleiches Leben,
// das macht Tests und den Zeitraffer-Simulator reproduzierbar.
class Rng {
 public:
  explicit Rng(uint64_t seed = 0x9E3779B97F4A7C15ull) { reseed(seed); }
  void reseed(uint64_t seed) {
    // splitmix64, damit auch kleine Saaten gut gemischt werden
    uint64_t z = seed + 0x9E3779B97F4A7C15ull;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    s_ = (z ^ (z >> 31)) | 1ull;
  }
  uint32_t next() {
    s_ ^= s_ >> 12;
    s_ ^= s_ << 25;
    s_ ^= s_ >> 27;
    return static_cast<uint32_t>((s_ * 0x2545F4914F6CDD1Dull) >> 32);
  }
  float uniform() { return (next() >> 8) * (1.0f / 16777216.0f); }  // [0,1)
  float range(float a, float b) { return a + (b - a) * uniform(); }
  int below(int n) { return n <= 0 ? 0 : static_cast<int>(next() % static_cast<uint32_t>(n)); }
  bool chance(float p) { return uniform() < p; }
  float gauss() {  // Box-Muller, reicht für Mutationen
    float u1 = std::max(uniform(), 1e-7f), u2 = uniform();
    return std::sqrt(-2.f * std::log(u1)) * std::cos(6.2831853f * u2);
  }
  uint64_t state() const { return s_; }
  void setState(uint64_t s) { s_ = s ? s : 1; }

 private:
  uint64_t s_ = 1;
};

uint32_t crc32(const void* data, size_t len, uint32_t crc = 0);
uint32_t fnv1a(const void* data, size_t len, uint32_t h = 2166136261u);
std::string hexText(const uint8_t* d, size_t n);  // zwei kleine Hex-Ziffern je Byte
bool hexLesen(const std::string& s, uint8_t* d, size_t n);  // genau n Byte, sonst false

// Fremden Text säubern: ungültiges UTF-8 und Steuerzeichen fallen weg, höchstens maxBytes Byte,
// nie mitten in einem Zeichen abgeschnitten.
std::string utf8Sauber(const char* s, size_t n, size_t maxBytes);
inline std::string utf8Sauber(const std::string& s, size_t maxBytes) { return utf8Sauber(s.data(), s.size(), maxBytes); }

// Tageszeit-Abschnitt aus Sekunden seit Mitternacht (lokal).
enum class Daypart : uint8_t { Nacht, Morgen, Tag, Abend, Count };
Daypart daypartOf(uint32_t secondsOfDay);
const char* daypartName(Daypart d);

}  // namespace tafflyn
