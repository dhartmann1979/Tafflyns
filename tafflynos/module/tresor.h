// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Sicherung der Einstellungen. Zwei Schichten:
//  Paket: „TFP1“, je Datei Namenslänge (1 Byte), Name, Länge (4, klein zuerst), Inhalt; am Ende 0 und SHA-256 über alles davor
//  Tresor: „TAFFLYN1“, Runden (4), Salz (16), Nonce (12), Paket mit ChaCha20-Poly1305, Siegel (16), SHA-256 über alles davor.
//          Der Schlüssel kommt mit PBKDF2-HMAC-SHA256 aus dem Passwort. Die letzte Prüfsumme trennt „beschädigt“ von „falsches Passwort“
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace tresor {
constexpr size_t kMehr = 88;          // so viel ist der Tresor größer als das Paket
constexpr size_t kMax = 0x38000;      // größtes Paket
enum class Was : uint8_t { Gut, KeineSicherung, Beschaedigt, FalschesPasswort };
const char* wort(Was w);

struct Packer {
  uint8_t* z;
  size_t max, n = 0;
  bool gut = true;
  void anfang();
  void datei(const char* name, const void* d, size_t l);
  size_t ende();  // 0 = hat nicht gepasst
};
// Geht erst durch, wenn alles stimmt: Prüfsumme, Längen und jeder Name
Was pruefe(const uint8_t* p, size_t n);
struct Leser {  // nur nach pruefe()
  const uint8_t* p;
  size_t o = 4;
  char name[80] = "";
  const uint8_t* d = nullptr;
  size_t l = 0;
  bool naechste();
};
bool erlaubt(const char* name);  // nur Einstellungen, nie Programm oder Figuren. Name wie „mesh/modem.txt“

// Beide rechnen am Platz und lassen andere Aufgaben zwischendurch dran
size_t schliesse(uint8_t* z, size_t n, size_t max, const char* passwort);  // Paket in z -> Tresor in z
Was oeffne(uint8_t* z, size_t n, const char* passwort, size_t* paket);     // Tresor in z -> Paket ab z
}  // namespace tresor
