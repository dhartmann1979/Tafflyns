// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// „Draht“ zwischen der Pi-Basis und einer Funkbrücke (ESP32) im Heimnetz: Pakete über UDP, Port 4290 (docs/51-pi-basis.md).
// Ohne Standardbibliothek, weil derselbe Quelltext auf dem ESP32 und in der Pi-Firmware ohne Betriebssystem läuft.
//
//   Finden:   Suche (Rundruf der Basis) -> Hier (Name, Board, Version der Brücke)
//   Koppeln:  Fest (Prüfsumme des Basis-Schlüssels) -> PubB -> PubP, dann zeigen beide dieselbe sechsstellige Zahl.
//             Ein Mensch bestätigt sie an beiden Seiten. Wer sich dazwischensetzt, bekommt zwei verschiedene Zahlen.
//   Sitzung:  Gruss -> Willkommen, daraus ein frischer Schlüssel. Danach tragen alle Daten Zähler und Prüfsumme
// Der Inhalt ist nicht verschlüsselt: Er geht ohnehin offen über ESP-NOW.
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace tafflyn::draht {

constexpr uint16_t kPort = 4290;
constexpr size_t kKopf = 10;                    // 'T' 'D' Fassung Art, danach die Kennung des Absenders
constexpr size_t kDatenKopf = kKopf + 4 + 1;    // Zähler, Inhalt
constexpr size_t kMac = 16;
constexpr size_t kInhaltMax = 1024;
constexpr size_t kPaketMax = kDatenKopf + kInhaltMax + kMac;

enum class Art : uint8_t { Suche = 1, Hier, Fest, PubB, PubP, Ja, Nein, Gruss, Willkommen, Daten = 16 };
enum class Inhalt : uint8_t {
  FunkRein = 1,   // Brücke -> Basis: Empfang (int8), Absender (6), Paket
  FunkRaus = 2,   // Basis -> Brücke: Paket
  Stand = 3,      // Brücke -> Basis: freier Speicher (u32), kleinster (u32), Laufzeit s (u32), Kanal (u8), Tafflyns in der Nähe (u8)
                  // Basis -> Brücke: leer, als Lebenszeichen
  Meldung = 4,    // Basis -> Brücke: Text fürs Display (UTF-8)
  Nachbarn = 5,   // Brücke -> Basis: je Tafflyn Empfang (int8), Sekunden seit dem letzten Ruf (u8), Länge und Name
};

struct Paket {
  Art art;
  uint8_t von[6];
  const uint8_t* daten;
  size_t n;
};
bool lies(const uint8_t* p, size_t n, Paket& aus);
// Ziel braucht kKopf + n Byte. Rückgabe: Länge
size_t baue(uint8_t* ziel, Art art, const uint8_t von[6], const void* daten = nullptr, size_t n = 0);

struct Hier { bool gekoppelt; char name[25], board[25], version[17]; };
size_t baueHier(uint8_t* ziel, const uint8_t von[6], const Hier& h);  // Ziel: kPaketMax
bool liesHier(const Paket& p, Hier& h);

struct Schluessel { uint8_t k[32]; };
// Gemeinsamer Schlüssel nach dem Austausch, auf beiden Seiten gleich. false: der fremde Schlüssel ist unbrauchbar
bool vereinbare(Schluessel& aus, const uint8_t geheim[32], const uint8_t fremd[32], const uint8_t idP[6], const uint8_t idB[6], const uint8_t pubP[32], const uint8_t pubB[32]);
void festlegung(uint8_t aus[32], const uint8_t pubP[32]);
uint32_t zahl(const Schluessel& s);                       // 0 .. 999999
void jaBeweis(uint8_t aus[kMac], const Schluessel& s);    // so zeigt die Brücke, dass sie bestätigt hat
bool jaGilt(const Paket& p, const Schluessel& s);

// Eine Sitzung nach dem Koppeln. Jede Seite hat ihre eigene Zählung
class Sitzung {
 public:
  void setze(const Schluessel& s, bool basis) { s_ = s; basis_ = basis; offen_ = false; }
  bool offen() const { return offen_; }
  void schliesse() { offen_ = false; }
  // Basis: gruss() senden, Willkommen in empfangen() geben. zufall: 16 frische Zufallsbytes
  size_t gruss(uint8_t* ziel, const uint8_t von[6], const uint8_t zufall[16]);
  // Brücke: beantwortet einen Gruss, Ziel kPaketMax. 0 = Prüfsumme falsch
  size_t willkommen(uint8_t* ziel, const uint8_t von[6], const Paket& gruss, const uint8_t zufall[16]);
  bool nimmWillkommen(const Paket& p);
  size_t sende(uint8_t* ziel, const uint8_t von[6], Inhalt i, const void* daten, size_t n);  // 0 = zu lang oder zu
  bool empfange(const uint8_t* roh, size_t len, const Paket& p, Inhalt& i, const uint8_t*& daten, size_t& n);

 private:
  void oeffne(const uint8_t a[16], const uint8_t b[16]);
  void mac(uint8_t aus[kMac], const uint8_t* p, size_t n, bool vonBasis) const;
  Schluessel s_{}, frisch_{};
  uint8_t zufall_[16] = {};
  uint32_t raus_ = 0, rein_ = 0;
  uint32_t fenster_ = 0;  // UDP vertauscht Pakete: die letzten 32 Zähler, jeder gilt einmal
  bool basis_ = false, offen_ = false;
};

}  // namespace tafflyn::draht
