// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Funk zwischen Matrix-Uhr und Basis (docs/63-matrix-uhr.md). Die Uhr sucht sich ihre Basis selbst und meldet ihr, was eingestellt
// ist. Die Basis schickt Änderungen, bis die Uhr sie bestätigt. Ohne Arduino, IDF und STL: läuft auf ESP8266, ESP32 und TafflynOS.
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace tafflyn {

constexpr uint16_t kMatrixNetzId = 0xFA55;  // eigenes „Netz“: Tafflyns halten die Uhr sonst für einen Artgenossen
constexpr uint8_t kMatrixStand = 0x75;      // Uhr an Basis
constexpr uint8_t kMatrixSetze = 0x76;      // Basis an Uhr
constexpr size_t kMatrixPaket = 80;         // länger ist keines
constexpr size_t kPaketKopf = 25, kPaketMac = 8;

enum UhrZeigt : uint8_t { kZeigtDatum = 1, kZeigtWetter = 2, kZeigtHunger = 4, kZeigtPost = 8, kZeigtBesuch = 16, kZeigtEi = 32, kZeigtAlles = 63 };

struct UhrEinstellung {
  static constexpr size_t kBytes = 5;
  uint8_t hell = 3;                         // am Tag, 0..15
  uint8_t von = 22, bis = 7;                // Nacht in Stunden, gleich = keine Nacht
  uint8_t zeigt = kZeigtAlles;
  bool nachtAus = false;                    // nachts dunkel statt gedimmt
  bool gedreht = false;
  bool ernst = false;                       // keine Überraschungen. Ältere Fassungen überlesen das Bit
  bool gueltig() const { return hell < 16 && von < 24 && bis < 24 && zeigt <= kZeigtAlles; }
  bool operator==(const UhrEinstellung& a) const {
    return hell == a.hell && von == a.von && bis == a.bis && zeigt == a.zeigt && nachtAus == a.nachtAus && gedreht == a.gedreht && ernst == a.ernst;
  }
  void packe(uint8_t* p) const;
  bool lies(const uint8_t* p);              // false = ungültig, dann unverändert
};

// Gruppenpasswort der Tafflyns als Schlüssel, wie MeshNode::setGroupKey
class Gruppenschluessel {
 public:
  Gruppenschluessel() { setze(""); }
  void setze(const char* passwort);         // höchstens 32 Byte zählen
  uint16_t netz() const { return netz_; }
  void siegel(const uint8_t* d, size_t n, uint8_t mac[kPaketMac]) const;
  bool echt(const uint8_t* d, size_t n) const;  // Aufbau und Siegel eines ganzen Pakets
 private:
  uint8_t s_[40];
  size_t n_ = 0;
  uint16_t netz_ = 0;
};

struct UhrStand {
  uint32_t uhr = 0, basis = 0;              // basis: der sie folgt
  uint32_t frage = 0;                       // muss im nächsten Setzen stehen, danach gilt eine neue: Aufgezeichnetes wirkt nicht
  UhrEinstellung e;
  char fw[16] = "";
};
struct UhrSetze {
  uint32_t basis = 0, uhr = 0, frage = 0;
  UhrEinstellung e;
  bool blinken = false;
};
// Rückgabe: Länge, ziel fasst kMatrixPaket
size_t baue(uint8_t* ziel, const UhrStand& s, uint16_t nr, const Gruppenschluessel& g);
size_t baue(uint8_t* ziel, const UhrSetze& s, uint16_t nr, const Gruppenschluessel& g);
bool lies(const uint8_t* d, size_t n, const Gruppenschluessel& g, UhrStand& s);
bool lies(const uint8_t* d, size_t n, const Gruppenschluessel& g, UhrSetze& s);

// Seite der Basis: welche Uhren ihr folgen
class MatrixUhren {
 public:
  static constexpr size_t kMax = 4;
  static constexpr uint32_t kDa = 100000;   // die Uhr meldet sich alle 30 s
  static constexpr size_t kBytes = kMax * (4 + 16 + 2 * UhrEinstellung::kBytes + 1);
  struct Uhr {
    uint32_t id = 0;
    char fw[16] = "";
    UhrEinstellung ist, soll;
    bool offen = false, blinken = false;    // noch nicht bestätigt
    bool gehoert = false;                   // seit dem Start der Basis
    uint32_t ms = 0, frage = 0, gesendet = 0, versuche = 0;
    bool da(uint32_t jetzt) const { return gehoert && jetzt - ms < kDa; }
  };

  void setzeId(uint32_t id) { ich_ = id; }
  Gruppenschluessel schluessel;

  bool paket(const uint8_t* d, size_t n, uint32_t ms);  // true = gehörte hierher
  size_t tick(uint32_t ms, uint8_t* ziel);  // Länge des Pakets, das jetzt hinaus soll, 0 = keines
  size_t zahl() const { return n_; }
  const Uhr& uhr(size_t i) const { return u_[i]; }
  bool setze(uint32_t id, const UhrEinstellung& e);
  bool finde(uint32_t id, uint32_t ms);     // false = nicht erreichbar
  bool entferne(uint32_t id);               // Meldet sie sich wieder, ist sie wieder gekoppelt

  uint32_t fassung() const { return fassung_; }     // steigt mit allem, was die Oberfläche wissen will
  bool holeSichern() { const bool s = sichern_; sichern_ = false; return s; }
  size_t packe(uint8_t* ziel) const;        // kBytes genügen
  void lade(const uint8_t* p, size_t n);

 private:
  Uhr* such(uint32_t id);
  uint32_t ich_ = 0, fassung_ = 0;
  uint16_t nr_ = 0;
  size_t n_ = 0;
  bool sichern_ = false;
  Uhr u_[kMax];
};

}  // namespace tafflyn
