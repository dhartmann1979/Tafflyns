// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Die wenigen C-Funktionen, die MeshCore braucht und Circle nicht mitbringt. pruefen_minic.cpp vergleicht sie mit denen vom PC.
#include <limits.h>
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

#ifndef MINIC
#define MINIC(n) n
#endif
extern "C" {

int MINIC(vsnprintf)(char* z, size_t max, const char* f, va_list a) {
  size_t n = 0;
  auto raus = [&](char c) { if (n + 1 < max) z[n] = c; ++n; };
  for (; *f; ++f) {
    if (*f != '%') { raus(*f); continue; }
    bool links = false, null = false, plus = false, leer = false;
    for (++f;; ++f) { if (*f == '-') links = true; else if (*f == '0') null = true; else if (*f == '+') plus = true; else if (*f == ' ') leer = true; else break; }
    int breite = 0, genau = -1, lang = 0;
    if (*f == '*') { breite = va_arg(a, int); if (breite < 0) links = true, breite = -breite; ++f; }
    else while (*f >= '0' && *f <= '9') breite = breite * 10 + *f++ - '0';
    if (*f == '.') { genau = 0; ++f; if (*f == '*') genau = va_arg(a, int), ++f; else while (*f >= '0' && *f <= '9') genau = genau * 10 + *f++ - '0'; }
    for (;; ++f) { if (*f == 'l') ++lang; else if (*f == 'z') lang = 1; else if (*f != 'h') break; }
    char b[72];
    const char* s = b;
    int l = 0;
    char vor = 0;
    bool zahl = true;
    switch (*f) {
      case 'd': case 'i': case 'u': case 'x': case 'X': {
        unsigned long long v;
        if (*f == 'd' || *f == 'i') {
          const long long w = lang > 1 ? va_arg(a, long long) : lang ? va_arg(a, long) : va_arg(a, int);
          v = w < 0 ? 0 - static_cast<unsigned long long>(w) : static_cast<unsigned long long>(w);
          vor = w < 0 ? '-' : plus ? '+' : leer ? ' ' : 0;
        } else {
          v = lang > 1 ? va_arg(a, unsigned long long) : lang ? va_arg(a, unsigned long) : va_arg(a, unsigned);
        }
        const unsigned basis = *f == 'x' || *f == 'X' ? 16 : 10;
        const char* zi = *f == 'X' ? "0123456789ABCDEF" : "0123456789abcdef";
        char* p = b + sizeof b;
        while (v) *--p = zi[v % basis], v /= basis;
        int st = static_cast<int>(b + sizeof b - p);
        for (const int mind = genau < 0 ? 1 : genau > 40 ? 40 : genau; st < mind; ++st) *--p = '0';
        if (genau >= 0) null = false;
        s = p, l = st;
        break;
      }
      case 'f': case 'F': {
        double v = va_arg(a, double);
        if (genau < 0) genau = 6;
        if (genau > 9) genau = 9;
        vor = signbit(v) ? '-' : plus ? '+' : leer ? ' ' : 0;
        v = fabs(v);
        if (isnan(v) || isinf(v) || v > 9e18) { s = isnan(v) ? "nan" : isinf(v) ? "inf" : "viel", l = v > 9e18 && !isinf(v) ? 4 : 3, null = false; break; }
        uint64_t ganz = static_cast<uint64_t>(v), mal = 1;
        for (int i = 0; i < genau; ++i) mal *= 10;
        const double rest = (v - static_cast<double>(ganz)) * static_cast<double>(mal);
        uint64_t br = static_cast<uint64_t>(rest);
        const double d = rest - static_cast<double>(br);
        if (d > .5 || (d == .5 && ((genau ? br : ganz) & 1))) ++br;
        if (br >= mal) br -= mal, ++ganz;
        char* p = b + sizeof b;
        for (int i = 0; i < genau; ++i) *--p = static_cast<char>('0' + br % 10), br /= 10;
        if (genau) *--p = '.';
        do *--p = static_cast<char>('0' + ganz % 10), ganz /= 10; while (ganz);
        s = p, l = static_cast<int>(b + sizeof b - p);
        break;
      }
      case 'c': b[0] = static_cast<char>(va_arg(a, int)), l = 1, zahl = false; break;
      case 's':
        s = va_arg(a, const char*);
        if (!s) s = "(null)";
        while ((genau < 0 || l < genau) && s[l]) ++l;
        zahl = false;
        break;
      case '%': raus('%'); continue;
      default: raus('?'); continue;
    }
    if (!zahl || links) null = false;
    int fuell = breite - l - (vor != 0);
    if (!links && !null) for (; fuell > 0; --fuell) raus(' ');
    if (vor) raus(vor);
    if (null) for (; fuell > 0; --fuell) raus('0');
    for (int i = 0; i < l; ++i) raus(s[i]);
    for (; fuell > 0; --fuell) raus(' ');
  }
  if (max) z[n < max ? n : max - 1] = 0;
  return static_cast<int>(n);
}
int MINIC(snprintf)(char* z, size_t max, const char* f, ...) { va_list a; va_start(a, f); const int n = MINIC(vsnprintf)(z, max, f, a); va_end(a); return n; }
int MINIC(sprintf)(char* z, const char* f, ...) { va_list a; va_start(a, f); const int n = MINIC(vsnprintf)(z, INT_MAX, f, a); va_end(a); return n; }

static const char* zahlAb(const char* s, bool& minus) {
  while (*s == ' ' || (*s >= 9 && *s <= 13)) ++s;
  minus = *s == '-';
  return s + (*s == '-' || *s == '+');
}
static unsigned long ganz(const char* s0, char** ende, int basis, bool& minus, bool& zuviel) {
  const char* s = zahlAb(s0, minus);
  auto ziffer = [&](char c) { const int v = c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'z' ? (c | 32) - 'a' + 10 : 99; return v < basis ? v : -1; };
  if ((basis == 0 || basis == 16) && s[0] == '0' && (s[1] | 32) == 'x') { basis = 16; if (ziffer(s[2]) >= 0) s += 2; }
  else if (!basis) basis = *s == '0' ? 8 : 10;
  unsigned long v = 0;
  const char* ab = s;
  zuviel = false;
  for (int d; (d = ziffer(*s)) >= 0; ++s)
    if (__builtin_mul_overflow(v, static_cast<unsigned long>(basis), &v) || __builtin_add_overflow(v, static_cast<unsigned long>(d), &v)) zuviel = true;
  if (ende) *ende = const_cast<char*>(s == ab ? s0 : s);
  return v;
}
unsigned long MINIC(strtoul)(const char* s, char** e, int b) { bool m, z; const unsigned long v = ganz(s, e, b, m, z); return z ? ULONG_MAX : m ? 0 - v : v; }
long MINIC(strtol)(const char* s, char** e, int b) {
  bool m, z;
  const unsigned long v = ganz(s, e, b, m, z);
  if (z || v > static_cast<unsigned long>(LONG_MAX) + m) return m ? LONG_MIN : LONG_MAX;
  return m ? static_cast<long>(0 - v) : static_cast<long>(v);
}
double MINIC(strtod)(const char* s0, char** ende) {
  bool minus;
  const char* s = zahlAb(s0, minus);
  double v = 0;
  int hoch = 0;
  bool da = false;
  for (; *s >= '0' && *s <= '9'; ++s) v = v * 10 + (*s - '0'), da = true;
  if (*s == '.' && (da || (s[1] >= '0' && s[1] <= '9'))) for (++s; *s >= '0' && *s <= '9'; ++s) { if (hoch > -18) v = v * 10 + (*s - '0'), --hoch; da = true; }
  if (da && (*s | 32) == 'e') {
    const char* t = s + 1;
    const bool m = *t == '-';
    if (*t == '-' || *t == '+') ++t;
    if (*t >= '0' && *t <= '9') { int e = 0; for (; *t >= '0' && *t <= '9'; ++t) if (e < 400) e = e * 10 + *t - '0'; hoch += m ? -e : e; s = t; }
  }
  double zehn = 1;
  for (int i = hoch < 0 ? -hoch : hoch; i > 0 && zehn < 1e300; --i) zehn *= 10;
  v = hoch < 0 ? v / zehn : v * zehn;
  if (ende) *ende = const_cast<char*>(da ? s : s0);  // „nan“ und „inf“ nehmen wir absichtlich nicht an
  return minus ? -v : v;
}
#ifdef __arm__  // auf 64 Bit stehen sie schon in den Kopfdateien
double atof(const char* s) { return MINIC(strtod)(s, nullptr); }
long atol(const char* s) { return MINIC(strtol)(s, nullptr, 10); }
#endif
float MINIC(strtof)(const char* s, char** e) { return static_cast<float>(MINIC(strtod)(s, e)); }

long MINIC(lroundf)(float v) { return static_cast<long>(v < 0 ? static_cast<double>(v) - .5 : static_cast<double>(v) + .5); }

// Nur für positive Grundzahlen, dort auf rund 13 Stellen genau
double MINIC(pow)(double b, double e) {
  if (e == 0) return 1;
  if (!(b > 0)) return 0;
  union { double d; uint64_t u; } x{b};
  int k = static_cast<int>(x.u >> 52 & 0x7FF) - 1023;
  x.u = (x.u & 0xFFFFFFFFFFFFFull) | 0x3FF0000000000000ull;
  if (x.d > 1.4142135623730951) x.d /= 2, ++k;
  const double t = (x.d - 1) / (x.d + 1), t2 = t * t;
  double ln = 0;
  for (int i = 23; i > 0; i -= 2) ln = ln * t2 + 1.0 / i;
  const double y = e * (2 * t * ln + k * 0.6931471805599453);
  if (y > 709) return HUGE_VAL;
  if (y < -708) return 0;
  const int q = static_cast<int>(y / 0.6931471805599453 + (y < 0 ? -.5 : .5));
  const double r = y - q * 0.6931471805599453;
  double s = 1;
  for (int i = 16; i > 0; --i) s = 1 + s * r / i;
  x.u = static_cast<uint64_t>(q + 1023) << 52;
  return s * x.d;
}
}
