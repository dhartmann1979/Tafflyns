// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// X25519 nach RFC 7748, Abschnitt 5 (Montgomery-Leiter). Feldelemente modulo 2^255-19 als
// 16 Glieder zu je 16 Bit in int64 (Darstellung wie in der gemeinfreien TweetNaCl, eigene Umsetzung).
#include "tafflyn/x25519.hpp"

#include <cstring>

namespace tafflyn {
namespace {

using Fe = int64_t[16];

void carry(Fe o) {
  for (int i = 0; i < 16; ++i) {
    o[i] += (int64_t(1) << 16);
    int64_t c = o[i] >> 16;
    if (i < 15) o[i + 1] += c - 1;
    else o[0] += 38 * (c - 1);
    o[i] -= c * 65536;  // c kann negativ sein – Schieben wäre in C++17 undefiniert
  }
}

// bedingt tauschen ohne Verzweigung (b = 0 oder 1)
void cswap(Fe p, Fe q, int64_t b) {
  int64_t m = ~(b - 1);
  for (int i = 0; i < 16; ++i) {
    int64_t t = m & (p[i] ^ q[i]);
    p[i] ^= t;
    q[i] ^= t;
  }
}

void pack(uint8_t out[32], const Fe n) {
  Fe m, t;
  for (int i = 0; i < 16; ++i) t[i] = n[i];
  carry(t);
  carry(t);
  carry(t);
  for (int j = 0; j < 2; ++j) {
    m[0] = t[0] - 0xffed;
    for (int i = 1; i < 15; ++i) {
      m[i] = t[i] - 0xffff - ((m[i - 1] >> 16) & 1);
      m[i - 1] &= 0xffff;
    }
    m[15] = t[15] - 0x7fff - ((m[14] >> 16) & 1);
    int64_t b = (m[15] >> 16) & 1;
    m[14] &= 0xffff;
    cswap(t, m, 1 - b);
  }
  for (int i = 0; i < 16; ++i) {
    out[2 * i] = static_cast<uint8_t>(t[i] & 0xff);
    out[2 * i + 1] = static_cast<uint8_t>(t[i] >> 8);
  }
}

void unpack(Fe o, const uint8_t n[32]) {
  for (int i = 0; i < 16; ++i) o[i] = n[2 * i] + (int64_t(n[2 * i + 1]) << 8);
  o[15] &= 0x7fff;
}

void add(Fe o, const Fe a, const Fe b) { for (int i = 0; i < 16; ++i) o[i] = a[i] + b[i]; }
void sub(Fe o, const Fe a, const Fe b) { for (int i = 0; i < 16; ++i) o[i] = a[i] - b[i]; }

void mul(Fe o, const Fe a, const Fe b) {
  int64_t t[31] = {};
  for (int i = 0; i < 16; ++i)
    for (int j = 0; j < 16; ++j) t[i + j] += a[i] * b[j];
  for (int i = 0; i < 15; ++i) t[i] += 38 * t[i + 16];
  for (int i = 0; i < 16; ++i) o[i] = t[i];
  carry(o);
  carry(o);
}

void sq(Fe o, const Fe a) { mul(o, a, a); }

void invert(Fe o, const Fe i) {
  Fe c;
  for (int a = 0; a < 16; ++a) c[a] = i[a];
  for (int a = 253; a >= 0; --a) {  // i^(p-2)
    sq(c, c);
    if (a != 2 && a != 4) mul(c, c, i);
  }
  for (int a = 0; a < 16; ++a) o[a] = c[a];
}

}  // namespace

void x25519(uint8_t out[32], const uint8_t skalar[32], const uint8_t punkt[32]) {
  uint8_t z[32];
  std::memcpy(z, skalar, 32);
  z[31] = static_cast<uint8_t>((z[31] & 127) | 64);
  z[0] &= 248;
  Fe x, a, b, c, d, e, f;
  static const Fe k121665 = {0xDB41, 1};
  unpack(x, punkt);
  for (int i = 0; i < 16; ++i) { b[i] = x[i]; a[i] = c[i] = d[i] = 0; }
  a[0] = d[0] = 1;
  for (int i = 254; i >= 0; --i) {
    int64_t r = (z[i >> 3] >> (i & 7)) & 1;
    cswap(a, b, r);
    cswap(c, d, r);
    add(e, a, c);
    sub(a, a, c);
    add(c, b, d);
    sub(b, b, d);
    sq(d, e);
    sq(f, a);
    mul(a, c, a);
    mul(c, b, e);
    add(e, a, c);
    sub(a, a, c);
    sq(b, a);
    sub(c, d, f);
    mul(a, c, k121665);
    add(a, a, d);
    mul(c, c, a);
    mul(a, d, f);
    mul(d, b, x);
    sq(b, e);
    cswap(a, b, r);
    cswap(c, d, r);
  }
  invert(c, c);
  mul(a, a, c);
  pack(out, a);
  std::memset(z, 0, sizeof z);
}

void x25519Basis(uint8_t out[32], const uint8_t skalar[32]) {
  static const uint8_t neun[32] = {9};
  x25519(out, skalar, neun);
}

}  // namespace tafflyn
