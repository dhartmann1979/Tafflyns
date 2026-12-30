// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Funk zwischen Matrix-Uhr und Basis (docs/63-matrix-uhr.md). Die Uhr sucht sich ihre Basis selbst und meldet ihr, was eingestellt
// ist. Die Basis schickt Änderungen, bis die Uhr sie bestätigt. Ohne Arduino, IDF und STL: läuft auf ESP8266, ESP32 und TafflynOS.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "tafflyn/crypto.hpp"
#include "tafflyn/uhrwarnung.hpp"

namespace tafflyn {

constexpr uint16_t kMatrixNetzId = 0xFA55;  // eigenes „Netz“: Tafflyns halten die Uhr sonst für einen Artgenossen
constexpr uint8_t kMatrixStand = 0x75;      // Uhr an Basis
constexpr uint8_t kMatrixSetze = 0x76;      // Basis an Uhr
constexpr uint8_t kMatrixAngebot = 0x77;    // Basis an Uhr: Es gibt neue Firmware
constexpr uint8_t kMatrixHole = 0x79;       // Uhr an Basis: Diese Teile fehlen (0x78 gehört den Sicherungen)
constexpr uint8_t kMatrixTeil = 0x7A;       // Basis an Uhr
constexpr uint8_t kMatrixWarnung = 0x7B;    // Basis an alle ihre Uhren: Wetterwarnungen
constexpr size_t kMatrixPaket = 80;         // länger sind nur kMatrixTeil und kMatrixWarnung
constexpr size_t kMatrixTeilPaket = 250;
constexpr size_t kPaketKopf = 25, kPaketMac = 8;

enum UhrZeigt : uint8_t { kZeigtDatum = 1, kZeigtWetter = 2, kZeigtHunger = 4, kZeigtPost = 8, kZeigtBesuch = 16, kZeigtEi = 32, kZeigtAlles = 63 };

// Ab Uhr-Firmware 1.32.0. Ältere Fassungen auf beiden Seiten kennen das nicht, siehe UhrEinstellung::neu
struct UhrMehr {
  static constexpr size_t kBytes = 10;
  static constexpr uint32_t kAlle = 0xFFFFFF;
  uint32_t wechsel = kAlle;                 // ein Bit je Übergang, 0 = harter Wechsel. Unbekannte Bits bleiben gesetzt: Neues ist gleich dabei
  uint32_t spass = kAlle;                   // ein Bit je Überraschung
  uint8_t oft = 1;                          // Überraschungen: 0 selten, 1 ab und zu, 2 oft, 3 ständig
  uint8_t wetter = 2;                       // großes Wetter: 0 nie, 1 unter den Überraschungen, 2 auch im Wechsel
  bool wetterUhr = true;                    // Regen, Schnee und Blitze rund um die Uhrzeit
  bool stunde = true;                       // Kuckuck zur vollen Stunde
  bool morgen = true;                       // Vorhersage für morgen im Wechsel
  uint8_t zeit = 1;                         // so lange steht die Uhrzeit: 0 5, 1 10, 2 20, 3 30 Sekunden
  uint8_t sekunden = 0;                     // 0 keine, 1 der Doppelpunkt blinkt, 2 eine Linie wächst
  uint8_t tempo = 1;                        // Übergänge: 0 langsam, 1 normal, 2 schnell
  uint8_t warnung = 2;                      // Laufschrift ab dieser Stufe: 0 nie, 1 jede, 2 markantes Wetter, 3 nur Unwetter
  uint8_t laeufe = 3;                       // so oft läuft eine Warnung hintereinander durch, 1 bis 5
  uint8_t warnAlle = 1;                     // und das alle: 0 15, 1 30, 2 60, 3 180 Minuten
  uint8_t laufschrift = 1;                  // 0 langsam, 1 normal, 2 schnell
  uint8_t anderes = 1;                      // so lange stehen Datum, Wetter und so weiter: 0 3, 1 5, 2 8, 3 12 Sekunden
  uint8_t nachtHell = 0;                    // 0..15
  bool warnNachts = true;                   // bei Unwetter auch in der Nacht
  bool gueltig() const { return wechsel <= kAlle && spass <= kAlle && oft < 4 && wetter < 3 && zeit < 4 && sekunden < 3 && tempo < 3 && warnung < 4 &&
                                laeufe >= 1 && laeufe <= 5 && warnAlle < 4 && laufschrift < 3 && anderes < 4 && nachtHell < 16; }
  bool operator==(const UhrMehr& a) const {
    return wechsel == a.wechsel && spass == a.spass && oft == a.oft && wetter == a.wetter && wetterUhr == a.wetterUhr && stunde == a.stunde && morgen == a.morgen &&
           zeit == a.zeit && sekunden == a.sekunden && tempo == a.tempo && warnung == a.warnung && laeufe == a.laeufe && warnAlle == a.warnAlle &&
           laufschrift == a.laufschrift && anderes == a.anderes && nachtHell == a.nachtHell && warnNachts == a.warnNachts;
  }
  void packe(uint8_t* p) const;
  bool lies(const uint8_t* p);              // false = ungültig, dann unverändert
};

struct UhrEinstellung {
  static constexpr size_t kBytes = 5;       // ohne mehr, das reist getrennt
  uint8_t hell = 3;                         // am Tag, 0..15
  uint8_t von = 22, bis = 7;                // Nacht in Stunden, gleich = keine Nacht
  uint8_t zeigt = kZeigtAlles;
  bool nachtAus = false;                    // nachts dunkel statt gedimmt
  bool gedreht = false;
  bool ernst = false;                       // keine Überraschungen. Ältere Fassungen überlesen das Bit
  bool neu = false;                         // mehr gilt: Beide Seiten kennen es
  UhrMehr mehr;
  bool gueltig() const { return mehr.gueltig() && hell < 16 && von < 24 && bis < 24 && zeigt <= kZeigtAlles; }
  bool operator==(const UhrEinstellung& a) const {
    return hell == a.hell && von == a.von && bis == a.bis && zeigt == a.zeigt && nachtAus == a.nachtAus && gedreht == a.gedreht && ernst == a.ernst &&
           (!neu || !a.neu || mehr == a.mehr);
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

// Vorführen: Anfang des Bereichs und die Nummer aus Spass, Wetterart oder Uebergang. 0 = nichts
enum UhrZeig : uint8_t { kZeigSpass = 1, kZeigWetter = 65, kZeigWechsel = 129, kZeigWarnung = 255 };

struct UhrWarnungen {                       // der ganze Stand, auch leer: Dann ist alles vorbei
  static constexpr size_t kMax = 3;
  uint32_t basis = 0, stand = 0;            // stand: Uhrzeit der Basis. Älteres als das Letzte gilt nicht
  size_t n = 0;
  UhrWarnung w[kMax];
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
  uint8_t zeig = 0;                         // sofort zeigen, siehe UhrZeig
};
// Rückgabe: Länge, ziel fasst kMatrixPaket
size_t baue(uint8_t* ziel, const UhrStand& s, uint16_t nr, const Gruppenschluessel& g);
size_t baue(uint8_t* ziel, const UhrSetze& s, uint16_t nr, const Gruppenschluessel& g);
size_t baue(uint8_t* ziel, const UhrWarnungen& w, uint16_t nr, const Gruppenschluessel& g);  // ziel fasst kMatrixTeilPaket
bool lies(const uint8_t* d, size_t n, const Gruppenschluessel& g, UhrWarnungen& w);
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
  static constexpr size_t kSatz = 4 + 16 + 2 * UhrEinstellung::kBytes + 1;
  static constexpr size_t kBytes = 2 * kMax * kSatz;  // je Uhr ein Satz, dahinter je einer für UhrMehr
  struct Uhr {
    uint32_t id = 0;
    char fw[16] = "";
    UhrEinstellung ist, soll;
    bool offen = false, blinken = false;    // noch nicht bestätigt
    uint8_t zeig = 0;                       // dito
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
  size_t tick(uint32_t ms, uint8_t* ziel);  // Länge des Pakets, das jetzt hinaus soll, 0 = keines. ziel fasst kMatrixTeilPaket
  // Regelmäßig rufen, solange bekannt ist, was gilt. Die schwersten zuerst, jetzt ist die Uhrzeit
  void warnungen(const UhrWarnung* w, size_t n, uint32_t jetzt);
  size_t zahl() const { return n_; }
  const Uhr& uhr(size_t i) const { return u_[i]; }
  bool setze(uint32_t id, const UhrEinstellung& e);
  bool finde(uint32_t id, uint32_t ms);     // false = nicht erreichbar
  bool zeige(uint32_t id, uint8_t was, uint32_t ms);  // UhrZeig. false = nicht erreichbar oder zu alt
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
  static constexpr uint32_t kWarnAlle = 60000;
  UhrWarnungen warn_;                       // stand 0 = unbekannt
  uint32_t warnMs_ = 0;
  bool warnNeu_ = false, warnFrisch_ = false;  // frisch: seit dem letzten Paket bestätigt
  uint32_t ich_ = 0, fassung_ = 0;
  uint32_t neu_ = 0, bytes_ = 0;
  uint16_t nr_ = 0;
  size_t n_ = 0;
  bool sichern_ = false;
  Uhr u_[kMax];
};

}  // namespace tafflyn
