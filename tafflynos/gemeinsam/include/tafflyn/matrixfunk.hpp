// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Funk zwischen Matrix-Uhr und Basis (docs/63-matrix-uhr.md). Die Uhr sucht sich ihre Basis selbst und meldet ihr, was eingestellt
// ist. Die Basis schickt Änderungen, bis die Uhr sie bestätigt. Ohne Arduino, IDF und STL: läuft auf ESP8266, ESP32 und TafflynOS.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "tafflyn/crypto.hpp"

namespace tafflyn {

constexpr uint16_t kMatrixNetzId = 0xFA55;  // eigenes „Netz“: Tafflyns halten die Uhr sonst für einen Artgenossen
constexpr uint8_t kMatrixStand = 0x75;      // Uhr an Basis
constexpr uint8_t kMatrixSetze = 0x76;      // Basis an Uhr
constexpr uint8_t kMatrixAngebot = 0x77;    // Basis an Uhr: Es gibt neue Firmware
constexpr uint8_t kMatrixHole = 0x79;       // Uhr an Basis: Diese Teile fehlen (0x78 gehört den Sicherungen)
constexpr uint8_t kMatrixTeil = 0x7A;       // Basis an Uhr
constexpr size_t kMatrixPaket = 80;         // länger ist keines außer kMatrixTeil
constexpr size_t kMatrixTeilPaket = 250;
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
  uint16_t frei = 0;                        // KB, 0 = ältere Firmware
  uint32_t laufzeit = 0;                    // Sekunden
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

// ---------------------------------------------------------------- Firmware per Funk
// Datei „tafflyns-matrixuhr-esp8266-vX.Y.Z-update.bin“: Kopf und Abbild (firmware/matrixuhr/updatedatei.py). Die Uhr holt sie der Reihe
// nach in Blöcken, fehlende Teile fragt sie nach. Der Kopf ist unterschrieben, die Uhr prüft ihn selbst, bevor sie etwas schreibt
constexpr size_t kUhrTeil = 192, kUhrTeile = 8, kUhrBlock = kUhrTeil * kUhrTeile;

constexpr const char* kUhrBoard = "esp8266";

struct UhrBildKopf {
  static constexpr size_t kBytes = 128, kSigniert = 64;  // danach die Unterschrift: ECDSA P-256 über SHA-256, r und s
  static constexpr uint32_t kHoechstens = 0xF0000;       // so viel passt neben die laufende Firmware
  uint32_t version = 0, groesse = 0;        // 1.23.0 = 0x011700; Größe des Abbilds ohne Kopf
  uint8_t sha[32] = {};
  bool lies(const uint8_t* d);              // d fasst kBytes. false = keine Firmware für diese Uhr
};
uint32_t uhrVersion(const char* text);      // „1.23.0“, 0 = keine

struct UhrAngebot { uint32_t basis = 0, uhr = 0, version = 0, bytes = 0; };  // bytes: die ganze Datei
struct UhrHole { uint32_t uhr = 0, basis = 0, version = 0; uint16_t block = 0; uint8_t fehlt = 0; };
struct UhrTeil { uint32_t basis = 0, uhr = 0, version = 0; uint16_t nr = 0; const uint8_t* daten = nullptr; size_t n = 0; };
size_t baue(uint8_t* ziel, const UhrAngebot& a, uint16_t nr, const Gruppenschluessel& g);
size_t baue(uint8_t* ziel, const UhrHole& h, uint16_t nr, const Gruppenschluessel& g);
size_t baue(uint8_t* ziel, const UhrTeil& t, uint16_t nr, const Gruppenschluessel& g);  // ziel fasst kMatrixTeilPaket
bool lies(const uint8_t* d, size_t n, const Gruppenschluessel& g, UhrAngebot& a);
bool lies(const uint8_t* d, size_t n, const Gruppenschluessel& g, UhrHole& h);
bool lies(const uint8_t* d, size_t n, const Gruppenschluessel& g, UhrTeil& t);          // daten zeigt in d

// Was der Lader vom Gerät braucht. Stellen zählen ab dem Anfang des Abbilds
class IUhrFlash {
 public:
  virtual bool echt(const uint8_t kopf[UhrBildKopf::kBytes]) = 0;       // Unterschrift
  virtual bool schreibe(uint32_t stelle, const uint8_t* d, size_t n) = 0;  // der Reihe nach, n durch 4 teilbar
  virtual bool lies(uint32_t stelle, uint8_t* d, size_t n) = 0;
  virtual void uebernimm(uint32_t groesse) = 0;                         // Neustart in die neue Firmware
 protected:
  ~IUhrFlash() = default;
};

// Seite der Uhr
class UhrLader {
 public:
  static constexpr uint32_t kStill = 30000;      // so lange kommt nichts: Schluss, beim nächsten Angebot geht es an derselben Stelle weiter
  static constexpr uint32_t kSperre = 3600000;   // eine Datei, die nicht passt, eine Stunde lang nicht noch einmal
  void start(uint32_t uhr, uint32_t version, IUhrFlash* flash) { uhr_ = uhr, version_ = version, flash_ = flash; }
  void angebot(const UhrAngebot& a, uint32_t ms);
  void teil(const UhrTeil& t, uint32_t ms);
  size_t tick(uint8_t* ziel, const Gruppenschluessel& g, uint32_t ms);  // Länge der Anfrage, die jetzt hinaus soll. ziel fasst kMatrixPaket
  bool laeuft() const { return lage_ != Lage::Ruhe; }
  uint8_t prozent() const { return lage_ == Lage::Prueft ? 100 : bytes_ ? static_cast<uint8_t>(ab_ * 100ull / bytes_) : 0; }

 private:
  enum class Lage : uint8_t { Ruhe, Laedt, Prueft };
  size_t blockBytes() const { return bytes_ - ab_ < kUhrBlock ? bytes_ - ab_ : kUhrBlock; }
  void naechster(uint32_t ms);
  bool fertigerBlock();
  void verwirf(uint32_t ms);
  IUhrFlash* flash_ = nullptr;
  uint32_t uhr_ = 0, version_ = 0;
  Lage lage_ = Lage::Ruhe;
  uint32_t basis_ = 0, neu_ = 0, bytes_ = 0;     // was gerade kommt
  uint32_t ab_ = 0;                              // alles davor ist geschrieben
  uint8_t fehlt_ = 0, versuch_ = 0;
  bool kam_ = false;                             // auf die letzte Anfrage kam etwas
  uint16_t nr_ = 0;
  uint32_t gehoert_ = 0, gefragt_ = 0;
  uint32_t schlecht_ = 0, schlechtMs_ = 0;
  uint8_t soll_[32] = {};
  Sha256 sha_;
  alignas(4) uint8_t block_[kUhrBlock];
};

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
    uint8_t bietet = 0;                     // so viele Angebote stehen aus
    uint16_t block = 0;
    uint8_t fehlt = 0;                      // diese Teile von block will sie noch
    uint8_t doppelt = 0;                    // diese danach noch einmal: Sie musste nachfragen, der Empfang ist schlecht
    uint8_t mies = 0;                       // für so viele Blöcke gilt das noch
    uint16_t frei = 0;                      // wie in UhrStand
    uint32_t laufzeit = 0;
    uint32_t holtMs = 0, stelle = 0;        // stelle: alles davor hat sie. 0 = holt nichts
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

  // Firmware für die Uhren. bytes = Größe der ganzen Datei, 0 = gerade keine
  void firmware(uint32_t version, uint32_t bytes);
  uint32_t neue() const { return bytes_ ? neu_ : 0; }
  bool veraltet(const Uhr& u) const { return neue() && uhrVersion(u.fw) < neu_; }
  int prozent(const Uhr& u, uint32_t ms) const;  // -1 = holt gerade nichts
  bool holt(uint32_t ms) const;             // irgendeine
  // Das nächste Teil, nach dem eine Uhr gefragt hat: so oft rufen, bis 0 kommt. lies() füllt d aus der Datei, false = noch nicht da
  using Lies = bool (*)(void* wer, uint32_t stelle, uint8_t* d, size_t n);
  size_t teil(uint8_t* ziel, Lies lies, void* wer, uint32_t ms);  // ziel fasst kMatrixTeilPaket

  uint32_t fassung() const { return fassung_; }     // steigt mit allem, was die Oberfläche wissen will
  bool holeSichern() { const bool s = sichern_; sichern_ = false; return s; }
  size_t packe(uint8_t* ziel) const;        // kBytes genügen
  void lade(const uint8_t* p, size_t n);

 private:
  Uhr* such(uint32_t id);
  uint32_t ich_ = 0, fassung_ = 0;
  uint32_t neu_ = 0, bytes_ = 0;
  uint16_t nr_ = 0;
  size_t n_ = 0;
  bool sichern_ = false;
  Uhr u_[kMax];
};

}  // namespace tafflyn
