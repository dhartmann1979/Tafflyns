// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Das bisschen XML, das Lautsprecher im Heimnetz brauchen
#pragma once
#include <stddef.h>
#include <string.h>

static inline size_t xml(char* z, size_t max, const char* t) {  // 0 = passt nicht
  size_t n = 0;
  for (; *t; ++t) {
    const char* e = *t == '&' ? "&amp;" : *t == '<' ? "&lt;" : *t == '>' ? "&gt;" : *t == '"' ? "&quot;" : *t == '\'' ? "&apos;" : nullptr;
    const size_t l = e ? strlen(e) : 1;
    if (n + l >= max) return 0;
    memcpy(z + n, e ? e : t, l);
    n += l;
  }
  z[n] = 0;
  return n;
}
static inline void entxml(char* z) {
  static const struct { const char* a; char b; } k[] = {{"&amp;", '&'}, {"&lt;", '<'}, {"&gt;", '>'}, {"&quot;", '"'}, {"&apos;", '\''}, {"&#39;", '\''}};
  char* n = z;
  for (const char* p = z; *p;) {
    bool da = false;
    if (*p == '&') for (const auto& e : k) if (!strncmp(p, e.a, strlen(e.a))) { *n++ = e.b, p += strlen(e.a), da = true; break; }
    if (!da) *n++ = *p++;
  }
  *n = 0;
}
static inline bool zwischen(const char* t, const char* a, const char* b, char* z, size_t max) {
  *z = 0;
  const char* p = strstr(t, a);
  const char* e = p ? strstr(p += strlen(a), b) : nullptr;
  if (!e) return false;
  size_t n = static_cast<size_t>(e - p);
  if (n >= max) { n = max - 1; while (n && (p[n] & 0xC0) == 0x80) --n; }
  memcpy(z, p, n), z[n] = 0;
  return true;
}
