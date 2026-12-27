// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "ohr.h"

#include <math.h>
#include <string.h>

static const float kPi = 3.14159265f;

// Sinus, Kosinus und Logarithmus selbst gerechnet: Die aus libm ziehen errno nach sich, das es ohne Betriebssystem nicht gibt
static float sinus(float x) {
  x -= static_cast<float>(static_cast<int>(x / (2 * kPi) + (x < 0 ? -.5f : .5f))) * 2 * kPi;
  if (x > kPi / 2) x = kPi - x;
  if (x < -kPi / 2) x = -kPi - x;
  const float q = x * x;
  return x * (1 - q / 6 * (1 - q / 20 * (1 - q / 42 * (1 - q / 72 * (1 - q / 110)))));
}
static float kosinus(float x) { return sinus(x + kPi / 2); }
// x > 0
static float ln(float x) {
  int32_t b;
  memcpy(&b, &x, 4);
  int e = (b >> 23) - 127;
  b = (b & 0x7FFFFF) | 127 << 23;
  memcpy(&x, &b, 4);
  if (x > 1.41421356f) x /= 2, ++e;
  const float y = (x - 1) / (x + 1), q = y * y;
  return 2 * y * (1 + q * (1 / 3.f + q * (1 / 5.f + q / 7))) + static_cast<float>(e) * .693147181f;
}

Ohr::Ohr() {
  for (int i = 0; i < 400; ++i) fenster_[i] = .54f - .46f * kosinus(2 * kPi * static_cast<float>(i) / 399);
  auto mel = [](float f) { return 1127 * ln(1 + f / 700); };
  const float a = mel(120), b = mel(7000);
  memset(mel_, 0, sizeof mel_);
  for (int m = 0; m < 24; ++m)
    for (int k = 1; k < 257; ++k) {
      const float x = (mel(static_cast<float>(k) * kHz / 512) - a) / (b - a) * 25 - static_cast<float>(m);
      mel_[m][k] = x <= 0 || x >= 2 ? 0 : x < 1 ? x : 2 - x;
    }
  for (int c = 0; c < kWerte; ++c) for (int m = 0; m < 24; ++m) cos_[c][m] = kosinus(kPi * static_cast<float>(c) * (static_cast<float>(m) + .5f) / 24);
}

static void fft(float* re, float* im) {  // 512
  for (int i = 1, j = 0; i < 512; ++i) {
    int bit = 256;
    for (; j & bit; bit >>= 1) j ^= bit;
    j ^= bit;
    if (i < j) { const float t = re[i], u = im[i]; re[i] = re[j], im[i] = im[j], re[j] = t, im[j] = u; }
  }
  for (int l = 2; l <= 512; l <<= 1) {
    const float w = -2 * kPi / static_cast<float>(l), cr = kosinus(w), ci = sinus(w);
    for (int i = 0; i < 512; i += l) {
      float a = 1, b = 0;
      for (int k = 0; k < l / 2; ++k) {
        const int p = i + k, q = p + l / 2;
        const float x = re[q] * a - im[q] * b, y = re[q] * b + im[q] * a;
        re[q] = re[p] - x, im[q] = im[p] - y, re[p] += x, im[p] += y;
        const float t = a * cr - b * ci;
        b = a * ci + b * cr, a = t;
      }
    }
  }
}

void Ohr::werte(const int16_t* d, float* w) {
  memmove(alt_, alt_ + kSchritt, (400 - kSchritt) * sizeof alt_[0]);
  memcpy(alt_ + 400 - kSchritt, d, kSchritt * sizeof alt_[0]);
  float re[512] = {}, im[512] = {};
  for (int i = 1; i < 400; ++i) re[i] = (static_cast<float>(alt_[i]) - .97f * static_cast<float>(alt_[i - 1])) * fenster_[i];
  fft(re, im);
  for (int m = 0; m < kBaender; ++m) {
    float s = 0;
    for (int k = 1; k < 257; ++k) if (mel_[m][k] > 0) s += mel_[m][k] * (re[k] * re[k] + im[k] * im[k]);
    w[m] = ln(s + 1e4f);
  }
}

Ohr::Was Ohr::hoere(const int16_t* d) {
  float s = 0, mitte = 0;
  for (unsigned i = 0; i < kSchritt; ++i) mitte += d[i];
  mitte /= kSchritt;
  for (unsigned i = 0; i < kSchritt; ++i) s += (static_cast<float>(d[i]) - mitte) * (static_cast<float>(d[i]) - mitte);
  laut_ = sqrtf(s / kSchritt);
  float w[kBaender];
  werte(d, w);
  // Grundpegel ist das Leiseste der letzten zwei Sekunden: So gewöhnt er sich an Lüfter und Regen, nicht aber an Stimmen
  if (laut_ < min_) min_ = laut_;
  if (++bZ_ == 10) {
    block_[bN_++ % 20] = min_, min_ = 1e9f, bZ_ = 0;
    grund_ = 1e9f;
    for (int i = 0; i < 20 && i < bN_; ++i) if (block_[i] < grund_) grund_ = block_[i];
    if (grund_ < 30) grund_ = 30;
    if (bN_ == 40) bN_ = 20;
  }
  const bool laut = laut_ > grund_ * 2.6f + 60;
  if (!im_) {
    // Die letzten 15 Schritte aufheben, damit der Anlaut nicht fehlt
    if (n_ == 15) memmove(w_[0], w_[1], 14 * sizeof w_[0]), n_ = 14;
    memcpy(w_[n_++], w, sizeof w);
    stimme_ = laut ? stimme_ + 1 : stimme_ > 0 ? stimme_ - 1 : 0;
    if (stimme_ < 6) return Was::Nichts;
    im_ = true, ruhig_ = 0, stimmeBis_ = n_;
    return Was::Anfang;
  }
  if (n_ < kLang + 40) memcpy(w_[n_], w, sizeof w);
  ++n_;
  if (laut) ruhig_ = 0, stimmeBis_ = n_; else ++ruhig_;
  if (ruhig_ < nachlauf && n_ < 1000) return Was::Nichts;
  im_ = false, stimme_ = 0;
  const int l = n_;
  n_ = 0;
  ruhig_ = l;  // merkt sich die Länge für muster()
  return Was::Ende;
}

bool Ohr::muster(Muster& m, int hoechstens) const {
  int von = 0, bis = stimmeBis_;
  if (hoechstens && bis > kLang + 40) bis = kLang + 40;
  if (bis < 28 || bis > kLang + (hoechstens ? 40 : 15)) return false;
  // Alles, was mehr als 26 dB unter dem Lautesten liegt, gilt als still. So stört Rauschen nicht, und die Ränder fallen weg
  float hoch = -1e9f;
  for (int i = 0; i < bis; ++i) for (float v : w_[i]) if (v > hoch) hoch = v;
  const float tief = hoch - 6;
  auto still = [&](int i) { for (float v : w_[i]) if (v > tief + 1) return false; return true; };
  while (von < bis && still(von)) ++von;
  if (hoechstens && bis > von + hoechstens) bis = von + hoechstens;
  while (bis > von && still(bis - 1)) --bis;
  const int n = bis - von;
  if (n < 20 || n > kLang) return false;
  static float c_[kLang][kWerte];
  float mw[kWerte] = {};
  for (int i = 0; i < n; ++i)
    for (int c = 1; c < kWerte; ++c) {
      float s = 0;
      for (int b = 0; b < kBaender; ++b) s += (w_[von + i][b] > tief ? w_[von + i][b] : tief) * cos_[c][b];
      c_[i][c] = s, mw[c] += s;
    }
  m.n = static_cast<uint8_t>(n);
  for (int i = 0; i < n; ++i)
    for (int c = 0; c < kWerte; ++c) {  // ohne Mittelwert: So zählen Raum und Mikrofon nicht mit. Die Lautstärke (Wert 0) bleibt draußen
      const float v = c ? (c_[i][c] - mw[c] / static_cast<float>(n)) * 4 : 0;
      m.w[i][c] = static_cast<int8_t>(v < -127 ? -127 : v > 127 ? 127 : v);
    }
  return true;
}

float Ohr::name(const Muster* g, int n, bool* dahinter) const {
  static Muster m;
  float best = 1e9f;
  *dahinter = false;
  for (int i = 0; i < n; ++i)
    for (int p = 70; p <= 145; p += 15) {
      const int l = g[i].n * p / 100;
      if (!muster(m, l)) continue;
      const float a = abstand(g[i], m);
      if (a < best) best = a, *dahinter = stimmeBis_ > 15 + l + 45;
    }
  return best;
}

float Ohr::grenze(const Muster* g, int n) {
  float s = 0;
  int k = 0;
  for (int i = 0; i < n; ++i) for (int j = i + 1; j < n; ++j) s += abstand(g[i], g[j]), ++k;
  const float w = k ? s / static_cast<float>(k) * 1.6f + 5 : 12;
  return w < 12 ? 12 : w > 16 ? 16 : w;
}

float Ohr::abstand(const Muster& a, const Muster& b) {
  if (!a.n || !b.n || a.n > 2 * b.n || b.n > 2 * a.n) return 1e9f;
  static float z[2][kLang + 1];
  for (float& v : z[0]) v = 1e18f;
  z[0][0] = 0;
  const float steig = static_cast<float>(b.n) / static_cast<float>(a.n);
  for (int i = 1; i <= a.n; ++i) {
    float *n = z[i & 1], *v = z[(i - 1) & 1];
    for (int j = 0; j <= b.n; ++j) n[j] = 1e18f;
    const int m = static_cast<int>(static_cast<float>(i) * steig), r = 14;
    for (int j = m - r < 1 ? 1 : m - r; j <= m + r && j <= b.n; ++j) {
      int s = 0;
      for (int c = 1; c < kWerte; ++c) { const int d = a.w[i - 1][c] - b.w[j - 1][c]; s += d * d; }
      const float k = sqrtf(static_cast<float>(s)), x = v[j - 1] + k, y = v[j] + k, w = n[j - 1] + k;
      n[j] = x < y ? (x < w ? x : w) : (y < w ? y : w);
    }
  }
  return z[a.n & 1][b.n] / static_cast<float>(a.n + b.n);
}
