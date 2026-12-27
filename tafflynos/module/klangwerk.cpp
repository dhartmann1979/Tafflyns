// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "klangwerk.h"

#include <string.h>

#include "../minimp3.h"  // der Decoder selbst wird in funkton.cpp übersetzt

const int Klangwerk::kHz[kBaender] = {31, 62, 125, 250, 500, 1000, 2000, 4000, 8000, 16000};

namespace {
constexpr double kPi = 3.14159265358979;
double sinus(double x) {  // für 0 bis Pi, mehr braucht es hier nicht
  if (x > kPi / 2) x = kPi - x;
  const double q = x * x;
  return x * (1 - q / 6 * (1 - q / 20 * (1 - q / 42 * (1 - q / 72 * (1 - q / 110)))));
}
double cosinus(double x) { return x > kPi / 2 ? -sinus(x - kPi / 2) : sinus(kPi / 2 - x); }
double hoch(double v, int n) { double r = 1; for (int i = n < 0 ? -n : n; i; --i) r *= v; return n < 0 ? 1 / r : r; }
double wurzel(double v) { double r = v > 1 ? v : 1; for (int i = 0; i < 40; ++i) r = (r + v / r) / 2; return r; }
struct Band { float b0, b1, b2, a1, a2; bool an; };
}  // namespace

struct Klangwerk::Innen {
  Mp3Bau bau;
  Band band[kBaender] = {};
  float alt[kBaender][2][2] = {}, vor = 1;
  mp3dec_t dec;
  int16_t ton[MINIMP3_MAX_SAMPLES_PER_FRAME];
  int16_t aus[1152 * 2];
  uint8_t ein[8192];
  uint32_t einN = 0, einAb = 0;  // Rohes aus der Datei und wo es weitergeht
  uint32_t werte = 0;            // alle, je Kanal
  uint32_t jetzt = 0, da = 0;    // aus: Nummer des ersten Werts und wie viele
  bool leer = false;             // die Datei ist zu Ende
};

Klangwerk::~Klangwerk() { delete i_; }
bool Klangwerk::oeffne() {
  if (!i_) i_ = new Innen;
  if (!i_ || !mp3bau(q_, &i_->bau) || i_->bau.hz < 16000) return false;
  const uint64_t n = static_cast<uint64_t>(i_->bau.rahmen) * static_cast<uint32_t>(i_->bau.pro);
  if (n > (0xFFFFFF00u - 44) / 4) return false;
  i_->werte = static_cast<uint32_t>(n), groesse = 44 + i_->werte * 4;
  suche(0);
  return true;
}
void Klangwerk::stelle(const int8_t* db) {
  if (!i_) return;
  const double hz = i_->bau.hz;
  for (int k = 0; k < kBaender; ++k) {
    Band& b = i_->band[k];
    const int g = db[k] < -kDb ? -kDb : db[k] > kDb ? kDb : db[k];
    b.an = g && kHz[k] < hz * .45;
    if (!b.an) { memset(i_->alt[k], 0, sizeof i_->alt[k]); continue; }
    const double w = 2 * kPi * kHz[k] / hz, A = hoch(1.0592537251772889, g), al = sinus(w) / 2.82, co = cosinus(w), a0 = 1 + al / A;  // Güte 1,41: eine Oktave
    b.b0 = static_cast<float>((1 + al * A) / a0), b.b1 = b.a1 = static_cast<float>(-2 * co / a0), b.b2 = static_cast<float>((1 - al * A) / a0), b.a2 = static_cast<float>((1 - al / A) / a0);
  }
  // So viel leiser, dass die lauteste Stelle der Kurve nicht übersteuert
  double hoechste = 1;
  for (double f = 20; f < hz * .49; f *= 1.06) {
    const double c1 = cosinus(2 * kPi * f / hz), c2 = 2 * c1 * c1 - 1;
    double v = 1;
    for (const Band& b : i_->band) if (b.an) {
      const double b0 = b.b0, b1 = b.b1, b2 = b.b2, a1 = b.a1, a2 = b.a2;
      v *= (b0 * b0 + b1 * b1 + b2 * b2 + 2 * (b0 * b1 + b1 * b2) * c1 + 2 * b0 * b2 * c2) / (1 + a1 * a1 + a2 * a2 + 2 * (a1 + a1 * a2) * c1 + 2 * a2 * c2);
    }
    if (v > hoechste) hoechste = v;
  }
  i_->vor = static_cast<float>(1 / wurzel(hoechste));
}
void Klangwerk::suche(uint32_t wert) {
  Innen& i = *i_;
  const uint32_t pro = static_cast<uint32_t>(i.bau.pro), nr = wert / pro, davor = nr < 2 ? nr : 2;  // zwei Rahmen Anlauf: Der Decoder braucht die Reste der vorigen
  mp3dec_init(&i.dec);
  i.einN = 0, i.einAb = i.bau.stelle(nr - davor), i.leer = false;
  i.jetzt = (nr - davor) * pro, i.da = 0;
  memset(i.alt, 0, sizeof i.alt);
  while (i.jetzt + i.da <= wert && i.jetzt + i.da < i.werte && rahmen()) {}
}
bool Klangwerk::rahmen() {  // der nächste Rahmen nach aus
  Innen& i = *i_;
  const uint32_t pro = static_cast<uint32_t>(i.bau.pro);
  int n = 0;
  mp3dec_frame_info_t f = {};
  for (int mal = 0; mal < 64 && !i.leer; ++mal) {
    const uint32_t ende = i.bau.ab + i.bau.bytes;
    if (i.einN < 4096 && i.einAb < ende) {
      uint32_t w = sizeof i.ein - i.einN;
      if (w > ende - i.einAb) w = ende - i.einAb;
      const uint32_t k = static_cast<uint32_t>(q_.lies(i.einAb, i.ein + i.einN, w));
      i.einN += k, i.einAb = k ? i.einAb + k : ende;
    }
    n = mp3dec_decode_frame(&i.dec, i.ein, static_cast<int>(i.einN), i.ton, &f);
    uint32_t weg = f.frame_bytes > 0 ? static_cast<uint32_t>(f.frame_bytes) : i.einN;
    if (weg > i.einN) weg = i.einN;
    i.einN -= weg, memmove(i.ein, i.ein + weg, i.einN);
    if (n > 0 || (weg && f.hz)) break;  // auch ein Rahmen ohne Ton zählt, sonst verrutscht die Zeit
    if (!i.einN && i.einAb >= ende) i.leer = true;
  }
  i.jetzt += i.da, i.da = pro;
  if (n <= 0) { memset(i.aus, 0, pro * 4); return true; }
  const int ka = f.channels == 1 ? 1 : 2;
  if (n > static_cast<int>(pro)) n = static_cast<int>(pro);
  for (int s = 0; s < 2; ++s) {
    float x[1152];
    for (int k = 0; k < n; ++k) x[k] = static_cast<float>(i.ton[k * ka + (ka == 2 ? s : 0)]) * i.vor;
    for (int b = 0; b < kBaender; ++b) {
      const Band B = i.band[b];
      if (!B.an) continue;
      float u = i.alt[b][s][0], v = i.alt[b][s][1];
      for (int k = 0; k < n; ++k) { const float e = x[k], y = B.b0 * e + u; u = B.b1 * e - B.a1 * y + v, v = B.b2 * e - B.a2 * y, x[k] = y; }
      if (u < 1e-15f && u > -1e-15f) u = 0;  // winzige Zahlen bremsen nur
      if (v < 1e-15f && v > -1e-15f) v = 0;
      i.alt[b][s][0] = u, i.alt[b][s][1] = v;
    }
    for (int k = 0; k < n; ++k) { const float y = x[k]; i.aus[2 * k + s] = static_cast<int16_t>(y > 32767 ? 32767 : y < -32768 ? -32768 : y < 0 ? y - .5f : y + .5f); }
  }
  memset(i.aus + 2 * n, 0, (pro - static_cast<uint32_t>(n)) * 4);
  return true;
}
size_t Klangwerk::lies(uint32_t ab, void* ziel, size_t max) {
  uint8_t* z = static_cast<uint8_t*>(ziel);
  if (!i_ || ab >= groesse) return 0;
  if (max > groesse - ab) max = groesse - ab;
  size_t n = 0;
  if (ab < 44) {
    uint8_t k[44] = {'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ', 16, 0, 0, 0, 1, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 0, 16, 0, 'd', 'a', 't', 'a', 0, 0, 0, 0};
    const auto s = [&](int wo, uint32_t v) { for (int b = 0; b < 4; ++b) k[wo + b] = static_cast<uint8_t>(v >> 8 * b); };
    s(4, groesse - 8), s(24, static_cast<uint32_t>(i_->bau.hz)), s(28, static_cast<uint32_t>(i_->bau.hz) * 4), s(40, groesse - 44);
    n = max < 44 - ab ? max : 44 - ab;
    memcpy(z, k + ab, n);
  }
  while (n < max) {
    const uint32_t o = ab + static_cast<uint32_t>(n) - 44, w = o / 4;
    if (w < i_->jetzt || w >= i_->jetzt + i_->da) { if (w == i_->jetzt + i_->da) rahmen(); else suche(w); }
    if (w < i_->jetzt || w >= i_->jetzt + i_->da) break;
    const uint32_t in = o - i_->jetzt * 4;
    size_t l = i_->da * 4 - in;
    if (l > max - n) l = max - n;
    memcpy(z + n, reinterpret_cast<uint8_t*>(i_->aus) + in, l), n += l;
  }
  return n;
}
