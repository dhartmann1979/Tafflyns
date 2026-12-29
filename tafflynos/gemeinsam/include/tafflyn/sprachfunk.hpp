// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Sprachbefehl vom Tafflyn an TafflynOS und die gesprochene Antwort zurück, über ESP-NOW durch die Funkbrücke
// (docs/52-sprachbefehle.md). Beide Seiten benutzen dieselbe Klasse. Ohne Standardbibliothek und ohne eigene Sperre.
//
//   Ruf (Zufall W) -> Bereit (Zufall W und B). Daraus ein Schlüssel nur für dieses Gespräch: Ein Mitschnitt gilt nie wieder.
//   Dann Ton hin, Ton zurück, je 25 ms ein Paket mit IMA-ADPCM. Alles ist verschlüsselt und trägt Zähler und Prüfsumme.
//   Verlust: Wer hört, meldet alle 80 ms, was ihm fehlt. Nur das kommt noch einmal.
// Der gemeinsame Schlüssel stammt vom Bekanntmachen mit der Brücke (nest.hpp), TafflynOS bekommt ihn von ihr (draht.hpp).
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "tafflyn/adpcm.hpp"

namespace tafflyn::sprachfunk {

constexpr int kWerte = 400;                 // je Stück, 25 ms bei 16 kHz
constexpr size_t kTon = kWerte / 2 + 3;     // Byte
constexpr size_t kPaketMax = 250;
constexpr int kStuecke = 800;               // 20 s, das Längste in einer Richtung
constexpr size_t kSpeicher = kStuecke * kTon;

// Gehört das Paket hierher? von und an: Kennung von Tafflyn oder Brücke
bool lies(const uint8_t* d, size_t n, uint32_t& von, uint32_t& an, bool& ruf);

enum class Lage : uint8_t {
  Ruhe,
  Ruft,       // nur Tafflyn: wartet auf Bereit
  Hin,        // Tafflyn -> Basis: der Befehl
  Denkt,      // die Basis arbeitet
  Zurueck,    // Basis -> Tafflyn: die Antwort
  Fertig,     // Antwort ist ganz da (Tafflyn: vielleicht noch nicht ausgespielt)
  Fehler,     // niemand antwortet mehr
};

class Gespraech {
 public:
  using Senden = bool (*)(void* wer, const uint8_t* d, size_t n);
  // speicher: kSpeicher Byte, darf erst zum Gespräch belegt werden. Mit weniger Stücken (mindestens 64) läuft er im Kreis:
  // Neues hat erst Platz, wenn Altes angekommen oder abgeholt ist
  Gespraech(Senden s, void* wer) : senden_(s), wer_(wer) {}
  void speicher(uint8_t* p, int stuecke = kStuecke) { ton_ = p, platz_ = stuecke; }

  // Tafflyn: neues Gespräch. zufall: 8 frische Zufallsbyte
  void rufe(uint32_t ich, uint32_t basis, const uint8_t key[32], const uint8_t zufall[8], uint32_t ms);
  // Basis: ein Ruf ist da (lies() sagt ruf). false: falscher Schlüssel, oder ein anderes Gespräch läuft noch
  bool nimmAn(const uint8_t* d, size_t n, uint32_t ich, uint32_t tafflyn, const uint8_t key[32], const uint8_t zufall[8], uint32_t ms);
  void schluss() { lage_ = Lage::Ruhe; }
  void brichAb();                                         // sagt der Gegenseite Bescheid

  bool empfang(const uint8_t* d, size_t n, uint32_t ms);  // true = gehörte hierher
  void tick(uint32_t ms);                                 // etwa alle 10 ms

  // Reden: Tafflyn in Hin (schon ab Ruft), Basis in Denkt. Genau kWerte Werte. false = voll
  bool ton(const int16_t* pcm);
  // Mehr kommt nicht. Die Basis gibt mit, was sie gesagt hat (für die Sprechblase), auch wenn sie keine Stimme hat
  void ende(bool gut = true, const char* text = "");
  // Hören: der Reihe nach, wartet nicht. 0 = gerade nichts da, -1 = alles geholt
  int hole(int16_t* pcm);
  int vorrat() const { return lueckenlos_ - geholt_; }    // Stücke
  int stuecke() const { return gesamt_; }                  // des Gehörten, -1 = noch nicht bekannt, 0 = nur Text
  bool ganz() const { return gesamt_ >= 0 && lueckenlos_ == gesamt_; }

  bool gut() const { return gut_; }                       // zur Antwort, sobald gesagt() nicht leer oder ganz() ist
  const char* gesagt() const { return text_; }

  static constexpr size_t kText = 180;
  Lage lage() const { return lage_; }
  uint32_t partner() const { return partner_; }
  struct Zaehler { uint32_t gesendet = 0, nochmal = 0, verworfen = 0; } zaehler;

  static constexpr uint32_t kRufMs = 2500, kStilleMs = 6000;

 private:
  struct Seite { uint8_t k[32]; uint32_t zaehler; uint32_t fenster; };
  void schluesselAus(const uint8_t key[32], const uint8_t zB[8], bool basis);
  bool paket(uint8_t art, const uint8_t* d, size_t n);
  bool rufPaket(uint8_t art, const uint8_t* d, size_t n);
  void quittung(uint32_t ms);
  void beginne(bool redet);
  uint8_t* stueck(int i) { return ton_ + static_cast<size_t>(i % platz_) * kTon; }
  bool da(int i) const { return bit_[i / 32] >> (i % 32) & 1; }

  Senden senden_;
  void* wer_;
  uint8_t* ton_ = nullptr;
  int platz_ = kStuecke;
  Lage lage_ = Lage::Ruhe;
  bool basis_ = false, redet_ = false;
  uint32_t ich_ = 0, partner_ = 0;
  uint8_t key_[32] = {}, zW_[8] = {}, zB_[8] = {};
  Seite raus_{}, rein_{};
  Adpcm adpcm_;
  uint32_t seit_ = 0, gehoert_ = 0, letzter_ = 0, meldung_ = 0;
  // Reden
  int voll_ = 0, naechstes_ = 0, bestaetigt_ = 0;
  bool endeDa_ = false, gut_ = true;
  char text_[kText + 1] = {};
  uint32_t fehlt_ = 0;                      // Bit i: bestaetigt_ + i fehlt drüben
  int gesehen_ = 0;                         // so weit reicht, was die Gegenseite schon gehört hat
  uint16_t wann_[64] = {};                  // letztes Senden je Stück im Fenster, untere 16 Bit der Zeit
  // Hören
  uint32_t bit_[(kStuecke + 31) / 32] = {};
  int lueckenlos_ = 0, hoechstes_ = 0, geholt_ = 0, gesamt_ = -1;
};

// Findet das Ende des Befehls, während er schon unterwegs ist
class SatzEnde {
 public:
  // nameSchonDa: Hinter dem Namen kam noch nichts, es darf also erst einmal still sein
  void beginne(float grundDb, bool wartetAufSatz) { grund_ = grundDb, wartet_ = wartetAufSatz, still_ = laut_ = alles_ = 0; }
  // Pegel eines Blocks und seine Dauer. true = jetzt aufhören
  bool block(float db, unsigned dauerMs);
  void grund(float db) { grund_ = db; }     // Grundrauschen vom Zuhören
  bool leer() const { return wartet_; }     // es kam gar nichts

 private:
  float grund_ = -50;
  bool wartet_ = false;
  unsigned still_ = 0, laut_ = 0, alles_ = 0;
};

}  // namespace tafflyn::sprachfunk
