// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#pragma once
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define DEC 10
#define HEX 16

class Print {
 public:
  virtual ~Print() {}
  virtual size_t write(uint8_t b) = 0;
  virtual size_t write(const uint8_t* d, size_t n) { size_t k = 0; while (k < n && write(d[k])) ++k; return k; }
  size_t write(const char* s) { return write(reinterpret_cast<const uint8_t*>(s), strlen(s)); }
  size_t print(const char* s) { return write(s); }
  size_t print(char c) { return write(static_cast<uint8_t>(c)); }
  size_t print(unsigned long v, int b = DEC) { char t[24]; snprintf(t, sizeof t, b == HEX ? "%lX" : "%lu", v); return write(t); }
  size_t print(long v, int b = DEC) { if (b == HEX) return print(static_cast<unsigned long>(v), b); char t[24]; snprintf(t, sizeof t, "%ld", v); return write(t); }
  size_t print(int v, int b = DEC) { return print(static_cast<long>(v), b); }
  size_t print(unsigned v, int b = DEC) { return print(static_cast<unsigned long>(v), b); }
  size_t print(double v, int stellen = 2) { char t[40]; snprintf(t, sizeof t, "%.*f", stellen, v); return write(t); }
  size_t println() { return write("\n"); }
  template <class T> size_t println(T v) { return print(v) + println(); }
  size_t printf(const char* f, ...) __attribute__((format(printf, 2, 3))) {
    char t[256];
    va_list a;
    va_start(a, f);
    vsnprintf(t, sizeof t, f, a);
    va_end(a);
    return write(t);
  }
  virtual void flush() {}
};

class Stream : public Print {
 public:
  virtual int available() { return 0; }
  virtual int read() { return -1; }
  virtual int peek() { return -1; }
  virtual size_t readBytes(uint8_t* z, size_t n) { size_t i = 0; while (i < n && available()) z[i++] = static_cast<uint8_t>(read()); return i; }
  size_t readBytes(char* z, size_t n) { return readBytes(reinterpret_cast<uint8_t*>(z), n); }
};
