// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "ton.h"

#include <string.h>

static uint32_t le(const uint8_t* p, int k) { uint32_t v = 0; while (k--) v = v << 8 | p[k]; return v; }

// sinf und cosf aus libm brauchen errno, das es ohne Betriebssystem nicht gibt
static float sinus(float x) {
  const float kPi = 3.14159265f;
  x -= static_cast<float>(static_cast<int>(x / (2 * kPi) + (x < 0 ? -.5f : .5f))) * 2 * kPi;
  if (x > kPi / 2) x = kPi - x;
  if (x < -kPi / 2) x = -kPi - x;
  const float q = x * x;
  return x * (1 - q / 6 * (1 - q / 20 * (1 - q / 42 * (1 - q / 72))));
}

size_t wavNach16k(const uint8_t* w, size_t n, int16_t* aus, size_t max) {
  if (n < 44 || memcmp(w, "RIFF", 4) || memcmp(w + 8, "WAVE", 4)) return 0;
  unsigned art = 0, kanaele = 0, hz = 0, bit = 0;
  const uint8_t* d = nullptr;
  size_t dn = 0;
  for (size_t i = 12; i + 8 <= n;) {
    const size_t l = le(w + i + 4, 4), rest = n - i - 8;
    if (!memcmp(w + i, "fmt ", 4) && l >= 16 && rest >= 16) {
      art = le(w + i + 8, 2), kanaele = le(w + i + 10, 2), hz = le(w + i + 12, 4), bit = le(w + i + 22, 2);
      if (art == 0xFFFE && l >= 26 && rest >= 26) art = le(w + i + 32, 2);
    }
    if (!memcmp(w + i, "data", 4)) { d = w + i + 8, dn = l < rest ? l : rest; break; }  // manche schreiben hier FFFFFFFF
    if (l > rest) break;
    i += 8 + l + (l & 1);
  }
  const bool fliess = art == 3 && bit == 32;
  if (!d || (!fliess && (art != 1 || bit != 16)) || kanaele < 1 || kanaele > 2 || hz < 8000 || hz > 48000) return 0;
  const size_t je = kanaele * bit / 8, ein = dn / je;
  auto wert = [&](long i) -> float {
    if (i < 0 || i >= static_cast<long>(ein)) return 0;
    float s = 0;
    for (unsigned k = 0; k < kanaele; ++k) {
      const uint8_t* p = d + static_cast<size_t>(i) * je + k * bit / 8;
      if (fliess) { float x; memcpy(&x, p, 4); s += x > 1 ? 1 : x < -1 ? -1 : x == x ? x : 0; } else s += static_cast<float>(static_cast<int16_t>(le(p, 2))) / 32768;
    }
    return s / static_cast<float>(kanaele);
  };
  // Fenster-Sinc in 32 Zwischenstufen
  constexpr int kL = 32, kP = 32;
  static float f[kP][kL];
  const float g = hz > 16000 ? 7300.f / static_cast<float>(hz) : .45f, kPi = 3.14159265f;
  for (int p = 0; p < kP; ++p) {
    float summe = 0;
    for (int i = 0; i < kL; ++i) {
      const float x = static_cast<float>(i - kL / 2 + 1) - static_cast<float>(p) / kP;
      const float a = (static_cast<float>(i + 1) - static_cast<float>(p) / kP) / (kL + 1), b = sinus(kPi * a);
      f[p][i] = (x < 1e-4f && x > -1e-4f ? 2 * g : sinus(2 * kPi * g * x) / (kPi * x)) * b * b;
      summe += f[p][i];
    }
    for (float& v : f[p]) v /= summe;
  }
  size_t m = 0;
  float spitze = 0;
  for (;; ++m) {
    const uint64_t s = static_cast<uint64_t>(m) * hz;
    const long i = static_cast<long>(s / 16000);
    if (m >= max || i >= static_cast<long>(ein)) break;
    const float* h = f[s % 16000 * kP / 16000];
    float x = 0;
    for (int k = 0; k < kL; ++k) x += h[k] * wert(i + k - kL / 2 + 1);
    if (x > spitze) spitze = x;
    if (-x > spitze) spitze = -x;
    aus[m] = static_cast<int16_t>((x > .999f ? .999f : x < -.999f ? -.999f : x) * 32767);
  }
  if (spitze < .003f) return 0;
  const float laut = .9f / spitze < 6 ? .9f / spitze : 6;
  for (size_t i = 0; i < m; ++i) { const float x = static_cast<float>(aus[i]) * laut; aus[i] = static_cast<int16_t>(x > 32767 ? 32767 : x < -32768 ? -32768 : x); }
  const int leise = 400;
  size_t von = 0;
  auto still = [&](size_t i) { return aus[i] < leise && aus[i] > -leise; };
  while (von < m && still(von)) ++von;
  while (m > von && still(m - 1)) --m;
  von = von > 800 ? von - 800 : 0;  // 50 ms Luft
  memmove(aus, aus + von, (m - von) * sizeof *aus);
  return m - von;
}
