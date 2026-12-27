// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "tafflyn/adpcm.hpp"

namespace tafflyn {

namespace {

constexpr int8_t kSchritt[16] = {-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8};
constexpr int16_t kStufen[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118,
    130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166,
    1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845,
    8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};

int16_t begrenzt(int x) { return static_cast<int16_t>(x < -32768 ? -32768 : x > 32767 ? 32767 : x); }

void weiterMit(Adpcm& a, int code) {
  const int s = kStufen[a.stufe];
  int d = s >> 3;
  if (code & 4) d += s;
  if (code & 2) d += s >> 1;
  if (code & 1) d += s >> 2;
  a.wert = begrenzt(a.wert + (code & 8 ? -d : d));
  const int n = a.stufe + kSchritt[code];
  a.stufe = static_cast<uint8_t>(n < 0 ? 0 : n > 88 ? 88 : n);
}

}  // namespace

void Adpcm::packe(const int16_t* pcm, size_t n, uint8_t* aus) {
  for (size_t i = 0; i < n; ++i) {
    int d = pcm[i] - wert, code = 0, s = kStufen[stufe];
    if (d < 0) code = 8, d = -d;
    if (d >= s) code |= 4, d -= s;
    if (d >= s >> 1) code |= 2, d -= s >> 1;
    if (d >= s >> 2) code |= 1;
    weiterMit(*this, code);
    if (i & 1) aus[i / 2] = static_cast<uint8_t>(aus[i / 2] | code << 4);
    else aus[i / 2] = static_cast<uint8_t>(code);
  }
}

void Adpcm::entpacke(const uint8_t* ein, size_t n, int16_t* pcm) {
  for (size_t i = 0; i < n; ++i) {
    weiterMit(*this, i & 1 ? ein[i / 2] >> 4 : ein[i / 2] & 15);
    pcm[i] = wert;
  }
}

}  // namespace tafflyn
