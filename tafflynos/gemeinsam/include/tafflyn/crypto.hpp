// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// SHA-256 und HMAC-SHA256 (portabel, für signierte Mesh-Pakete der eigenen Gruppe).
#pragma once

#include <cstddef>
#include <cstdint>

namespace tafflyn {

struct Sha256 {
  uint32_t h[8];
  uint8_t buf[64];
  uint64_t len = 0;
  size_t fill = 0;
  Sha256();
  void update(const void* data, size_t n);
  void final(uint8_t out[32]);
};

// HMAC in Stücken: so lassen sich veränderte Kopien der Nachricht vermeiden.
class HmacSha256 {
 public:
  HmacSha256(const uint8_t* key, size_t keyLen);
  void update(const void* data, size_t n) { innen_.update(data, n); }
  void final(uint8_t out[32]);

 private:
  Sha256 innen_;
  uint8_t opad_[64];
};

void hmacSha256(const uint8_t* key, size_t keyLen, const uint8_t* msg, size_t msgLen, uint8_t out[32]);

// Vergleich in konstanter Zeit – für Prüfsummen, damit die Laufzeit nicht verrät, wie viele Bytes stimmen.
bool gleichKonstant(const uint8_t* a, const uint8_t* b, size_t n);

}  // namespace tafflyn
