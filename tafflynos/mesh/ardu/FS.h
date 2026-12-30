// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Dateien wie auf dem ESP32. Gelesen wird beim Öffnen, geschrieben erst beim Schließen und dann ganz: Zieht jemand den Stecker,
// bleibt die alte Fassung heil.
#pragma once
#include "Arduino.h"

// Stellt die Plattform bereit. Pfade beginnen mit „/“
namespace ablage {
bool da(const char* pfad);
size_t lies(const char* pfad, uint8_t* ziel, size_t max);  // 0 = fehlt, leer oder größer als max
bool schreibe(const char* pfad, const uint8_t* d, size_t n);
bool loesche(const char* pfad);
}  // namespace ablage

namespace fs {
class File : public Stream {
  struct Inhalt { char pfad[64]; uint8_t* d; size_t n, max, stelle; bool schreibt, kaputt; int nutzer; };
  Inhalt* i_ = nullptr;
  void los() { if (i_ && !--i_->nutzer) { fertig(); delete[] i_->d; delete i_; } i_ = nullptr; }
  void fertig() { if (i_->schreibt && !i_->kaputt) ablage::schreibe(i_->pfad, i_->d, i_->n); i_->schreibt = false; }

 public:
#ifdef ESP_PLATFORM
  static constexpr size_t kMax = 16 * 1024;
#else
  static constexpr size_t kMax = 128 * 1024;
#endif
  File() {}
  File(const char* pfad, char art);
  File(const File& a) : Stream(a), i_(a.i_) { if (i_) ++i_->nutzer; }
  File& operator=(const File& a) { if (a.i_) ++a.i_->nutzer; los(); i_ = a.i_; return *this; }
  ~File() override { los(); }
  operator bool() const { return i_ != nullptr; }
  void close() { los(); }
  size_t size() const { return i_ ? i_->n : 0; }
  using Print::write;
  size_t write(uint8_t b) override { return write(&b, 1); }
  size_t write(const uint8_t* d, size_t n) override;
  int available() override { return i_ ? static_cast<int>(i_->n - i_->stelle) : 0; }
  int read() override { return available() ? i_->d[i_->stelle++] : -1; }
  int peek() override { return available() ? i_->d[i_->stelle] : -1; }
  size_t read(uint8_t* z, size_t n);
  size_t readBytes(uint8_t* z, size_t n) override { return read(z, n); }
};
class FS {
 public:
  bool exists(const char* p) { return ablage::da(p); }
  bool remove(const char* p) { return ablage::loesche(p); }
  bool mkdir(const char*) { return true; }
  File open(const char* p, const char* art = "r", bool = false) { return File(p, art[0]); }
};
}  // namespace fs
using fs::File;
