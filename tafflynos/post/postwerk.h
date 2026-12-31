// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Die Eltern-Post in TafflynOS: Postamt, Poststelle und MeshCore-Endgerät der ESP32-Basen (tafflyn_post, docs/40-post.md) unverändert,
// hier nur zusammengesteckt. Drinnen gibt es std::string und std::vector, nach außen nichts davon: Circle kennt sie nicht
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace postwerk {
class Werk {
 public:
  struct Umwelt {
    bool (*speichere)(const uint8_t* d, size_t n);  // erst wenn es sicher liegt, true
    bool (*funke)(const uint8_t* d, int n);         // ein fertiges MeshCore-Paket. false = gerade nicht
    void (*zufall)(uint8_t* d, size_t n);
    unsigned (*uhr)();                              // Unixzeit, 0 = unbekannt
    unsigned (*frage)(unsigned wesen, const char* s, unsigned n);  // Auftrag an ein Tafflyn (NestFern::Tun), 0 = geht gerade nicht
  };
  Werk(const Umwelt& u, const uint8_t* stand, size_t n);  // n 0 = zum ersten Mal
  void gehoert(const uint8_t* d, int n, unsigned ms);     // jedes Paket aus der Luft
  void takt(unsigned ms, bool funkBereit);
  void funkwerte(unsigned hz, unsigned bandbreite, int sf, int cr);
  void hier(int i, int zahl, unsigned id, const char* name, bool da);  // wer hier wohnt: alle nacheinander, zahl 0 = niemand. da: in Reichweite
  void bote(unsigned ms);                           // bringt den Tafflyns ihre Post, einmal je Sekunde
  void antwort(unsigned wesen, unsigned nr, bool gut, const uint8_t* d, size_t n, unsigned ms);  // zu frage(). gut = false: das Tafflyn kann es nicht
  void stumm(unsigned wesen, unsigned nr, unsigned ms);  // es war nicht zu erreichen
  // Leer = hat geklappt, sonst der Grund
  const char* freund(const char* karte, const char* name);
  const char* freundWeg(unsigned id);
  const char* schreibe(unsigned freund, unsigned an, const char* text, unsigned ms, unsigned von = 0);  // von: ein Tafflyn, 0 = der Mensch
  const char* gelesen(const char* nr);
  const char* nochmal(const char* nr, unsigned ms);
  const char* loesche(const char* nr);
  unsigned ungelesen() const;
  size_t vonWem(char* ziel, size_t max) const;       // Absender des neuesten ungelesenen Briefs, leer = keiner
  size_t json(char* ziel, size_t max) const;  // für /post-stand, 0 = passt nicht
  // Für TafflynOS Mini (docs/65-abgleich.md): Felder mit |, Zeilen mit ~, was nicht mehr passt, fehlt
  size_t freundeKurz(char* ziel, size_t max) const;  // Kennung|Name|gemeldet|Tafflyn-Kennung|Name|…
  size_t briefeKurz(char* ziel, size_t max) const;   // Nummer|Freund|Lage|Zeit|von|an|Text, neuester zuerst

 private:
  struct Innen;
  Innen* i_;
};
}  // namespace postwerk
