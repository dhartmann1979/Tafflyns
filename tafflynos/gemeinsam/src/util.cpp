// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "tafflyn/util.hpp"

#include <cstdlib>

#include "tafflyn/serial.hpp"

namespace tafflyn {

namespace {
// zur Übersetzungszeit berechnet: liegt im Flash und ist ohne Wettlauf zwischen den Tasks fertig
struct CrcTabelle {
  uint32_t t[256];
  constexpr CrcTabelle() : t() {
    for (uint32_t i = 0; i < 256; ++i) {
      uint32_t c = i;
      for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
      t[i] = c;
    }
  }
};
constexpr CrcTabelle kCrc;
}  // namespace

uint32_t crc32(const void* data, size_t len, uint32_t crc) {
  const uint8_t* p = static_cast<const uint8_t*>(data);
  crc = ~crc;
  for (size_t i = 0; i < len; ++i) crc = kCrc.t[(crc ^ p[i]) & 0xFF] ^ (crc >> 8);
  return ~crc;
}

std::string hexText(const uint8_t* d, size_t n) {
  std::string s;
  s.reserve(2 * n);
  for (size_t i = 0; i < n; ++i) s += "0123456789abcdef"[d[i] >> 4], s += "0123456789abcdef"[d[i] & 15];
  return s;
}
bool hexLesen(const std::string& s, uint8_t* d, size_t n) {
  if (s.size() != 2 * n || s.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos) return false;
  for (size_t i = 0; i < n; ++i) d[i] = static_cast<uint8_t>(std::strtoul(s.substr(2 * i, 2).c_str(), nullptr, 16));
  return true;
}

uint32_t fnv1a(const void* data, size_t len, uint32_t h) {
  const uint8_t* p = static_cast<const uint8_t*>(data);
  for (size_t i = 0; i < len; ++i) {
    h ^= p[i];
    h *= 16777619u;
  }
  return h;
}

std::string utf8Sauber(const char* s, size_t n, size_t maxBytes) {
  std::string out;
  const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
  size_t i = 0;
  while (i < n) {
    const uint8_t c = p[i];
    const size_t l = c < 0x80 ? 1 : c >= 0xC2 && c < 0xE0 ? 2 : c >= 0xE0 && c < 0xF0 ? 3 : c >= 0xF0 && c < 0xF5 ? 4 : 0;
    bool gut = l != 0 && i + l <= n && c >= 0x20 && c != 0x7F;
    for (size_t k = 1; gut && k < l; ++k) gut = (p[i + k] & 0xC0) == 0x80;
    if (gut && l > 2) {  // überlange Formen, Surrogate und > U+10FFFF sind ebenfalls ungültig
      const uint8_t d = p[i + 1];
      gut = !((c == 0xE0 && d < 0xA0) || (c == 0xED && d > 0x9F) || (c == 0xF0 && d < 0x90) || (c == 0xF4 && d > 0x8F));
    }
    if (!gut) { ++i; continue; }
    if (out.size() + l > maxBytes) break;
    out.append(s + i, l);
    i += l;
  }
  return out;
}

Daypart daypartOf(uint32_t s) {
  uint32_t h = (s % kDay) / kHour;
  if (h < 6) return Daypart::Nacht;
  if (h < 11) return Daypart::Morgen;
  if (h < 18) return Daypart::Tag;
  if (h < 22) return Daypart::Abend;
  return Daypart::Nacht;
}

const char* daypartName(Daypart d) {
  switch (d) {
    case Daypart::Nacht: return "Nacht";
    case Daypart::Morgen: return "Morgen";
    case Daypart::Tag: return "Tag";
    case Daypart::Abend: return "Abend";
    default: return "?";
  }
}

constexpr size_t kBlobKopf = 10;  // "ALF", Typ, Version, Länge

void blobBeginnen(std::vector<uint8_t>& leer, char kind, uint16_t version) {
  leer.clear();
  Writer w(leer);
  w.u8('A'); w.u8('L'); w.u8('F'); w.u8(static_cast<uint8_t>(kind));
  w.u16(version);
  w.u32(0);  // Länge trägt blobAbschliessen nach
}

void blobAbschliessen(std::vector<uint8_t>& blob) {
  const uint32_t n = static_cast<uint32_t>(blob.size() - kBlobKopf);
  for (int i = 0; i < 4; ++i) blob[kBlobKopf - 4 + i] = static_cast<uint8_t>(n >> (8 * i));
  Writer(blob).u32(crc32(blob.data() + kBlobKopf, n));
}

std::vector<uint8_t> wrapBlob(char kind, uint16_t version, const std::vector<uint8_t>& payload) {
  std::vector<uint8_t> out;
  out.reserve(payload.size() + kBlobKopf + 4);
  blobBeginnen(out, kind, version);
  out.insert(out.end(), payload.begin(), payload.end());
  blobAbschliessen(out);
  return out;
}

const uint8_t* blobInhalt(const std::vector<uint8_t>& blob, char kind, uint16_t& version, size_t& laenge) {
  Reader r(blob);
  if (r.u8() != 'A' || r.u8() != 'L' || r.u8() != 'F' || r.u8() != static_cast<uint8_t>(kind)) return nullptr;
  version = r.u16();
  const uint32_t n = r.u32();
  // nicht n + 4 rechnen: auf dem ESP32 ist size_t 32 Bit breit und würde überlaufen
  if (!r.ok() || r.remaining() < 4 || n > r.remaining() - 4) return nullptr;
  const uint8_t* d = blob.data() + kBlobKopf;
  Reader pruef(d + n, 4);
  if (pruef.u32() != crc32(d, n)) return nullptr;
  laenge = n;
  return d;
}

bool unwrapBlob(const std::vector<uint8_t>& blob, char kind, uint16_t& version, std::vector<uint8_t>& payload) {
  size_t n = 0;
  const uint8_t* d = blobInhalt(blob, kind, version, n);
  if (!d) return false;
  payload.assign(d, d + n);
  return true;
}

}  // namespace tafflyn
