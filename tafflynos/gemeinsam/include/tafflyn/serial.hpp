// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Binäres Speichern/Laden (Little Endian, versioniert, mit Prüfsumme).
// Jeder Baustein schreibt sich selbst in einen Writer und liest sich aus einem Reader.
#pragma once

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace tafflyn {

class Writer {
 public:
  explicit Writer(std::vector<uint8_t>& out) : out_(out) {}
  void u8(uint8_t v) { out_.push_back(v); }
  void i8(int8_t v) { u8(static_cast<uint8_t>(v)); }
  void u16(uint16_t v) { u8(v & 0xFF); u8(v >> 8); }
  void i16(int16_t v) { u16(static_cast<uint16_t>(v)); }
  void u32(uint32_t v) { u16(v & 0xFFFF); u16(v >> 16); }
  void i32(int32_t v) { u32(static_cast<uint32_t>(v)); }
  void u64(uint64_t v) { u32(static_cast<uint32_t>(v)); u32(static_cast<uint32_t>(v >> 32)); }
  void f32(float v) { uint32_t b; std::memcpy(&b, &v, 4); u32(b); }
  void bytes(const void* p, size_t n) {
    const uint8_t* b = static_cast<const uint8_t*>(p);
    out_.insert(out_.end(), b, b + n);
  }
  void str(const std::string& s) {
    uint16_t n = static_cast<uint16_t>(s.size() > 0xFFFF ? 0xFFFF : s.size());
    u16(n);
    bytes(s.data(), n);
  }
  size_t size() const { return out_.size(); }
  std::vector<uint8_t>& buffer() { return out_; }

 private:
  std::vector<uint8_t>& out_;
};

class Reader {
 public:
  Reader(const uint8_t* data, size_t len) : p_(data), end_(data + len) {}
  explicit Reader(const std::vector<uint8_t>& v) : Reader(v.data(), v.size()) {}
  bool ok() const { return ok_; }
  size_t remaining() const { return static_cast<size_t>(end_ - p_); }
  uint8_t u8() {
    if (p_ >= end_) { ok_ = false; return 0; }
    return *p_++;
  }
  int8_t i8() { return static_cast<int8_t>(u8()); }
  uint16_t u16() { uint16_t a = u8(); return static_cast<uint16_t>(a | (u8() << 8)); }
  int16_t i16() { return static_cast<int16_t>(u16()); }
  uint32_t u32() { uint32_t a = u16(); return a | (static_cast<uint32_t>(u16()) << 16); }
  int32_t i32() { return static_cast<int32_t>(u32()); }
  uint64_t u64() { uint64_t a = u32(); return a | (static_cast<uint64_t>(u32()) << 32); }
  float f32() { uint32_t b = u32(); float v; std::memcpy(&v, &b, 4); return v; }
  void bytes(void* dst, size_t n) {
    if (n == 0) return;
    if (remaining() < n) { ok_ = false; std::memset(dst, 0, n); p_ = end_; return; }
    std::memcpy(dst, p_, n);
    p_ += n;
  }
  std::string str() {
    uint16_t n = u16();
    if (remaining() < n) { ok_ = false; p_ = end_; return {}; }
    std::string s(reinterpret_cast<const char*>(p_), n);
    p_ += n;
    return s;
  }
  // Für Listen: liest eine Anzahl und prüft sie gegen eine Obergrenze.
  uint32_t count(uint32_t maxAllowed) {
    uint32_t n = u32();
    if (n > maxAllowed) { ok_ = false; return 0; }
    return n;
  }

 private:
  const uint8_t* p_;
  const uint8_t* end_;
  bool ok_ = true;
};

// Datei-Hülle: "ALF" + Typ + Version + Länge + Nutzdaten + CRC32.
// So erkennt die Firmware kaputte oder halb geschriebene Dateien sicher.
std::vector<uint8_t> wrapBlob(char kind, uint16_t version, const std::vector<uint8_t>& payload);
// Dasselbe ohne zweite Kopie im Speicher: erst blobBeginnen, dann die Nutzdaten in denselben Puffer, dann blobAbschliessen
void blobBeginnen(std::vector<uint8_t>& leer, char kind, uint16_t version);
void blobAbschliessen(std::vector<uint8_t>& blob);
// Prüft die Hülle und zeigt auf die Nutzdaten darin (gültig, solange blob lebt), nullptr = kaputt
const uint8_t* blobInhalt(const std::vector<uint8_t>& blob, char kind, uint16_t& version, size_t& laenge);
// Liefert false bei falscher Kennung, falscher Prüfsumme oder Kürzung.
bool unwrapBlob(const std::vector<uint8_t>& blob, char kind, uint16_t& version, std::vector<uint8_t>& payload);

}  // namespace tafflyn
