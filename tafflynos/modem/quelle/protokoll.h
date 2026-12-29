// SPDX-License-Identifier: MIT. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Spricht das Modem-Protokoll von openHop Modem (Fassung 0.8, MIT, github.com/openhop-dev/openhop_modem, docs/protocol.md):
//   0xAA | Befehl | Länge (2, klein zuerst) | Inhalt | CRC-16/CCITT über Befehl, Länge und Inhalt
// Dazu ein eigener Befehl für die Anzeige (kAnzeige). Ohne Arduino, damit es am PC gegen echtes openHop geprüft werden kann.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace modem {

constexpr uint16_t kPort = 5055;
// Eigene Befehle, openHop kennt sie nicht
constexpr uint8_t kAnzeige = 0xB0, kAnzeigeDa = 0xB1;  // siehe Modem::anzeige
constexpr uint8_t kDrehen = 0xB2;                      // Viertelumdrehungen (1), Antwort kAnzeigeDa
constexpr uint8_t kBild = 0xB4, kBildDa = 0xB5;        // ab Byte (2) -> ab Byte (2) | Breite (2) | Höhe (2) | Bildnummer (1) | Bit 0: E-Ink, Bit 1 und 2: Drehung, Bit 3: Farbe, gepackt wie in vorschau.h, zu Ende ist es beim ersten kurzen Stück | Daten
constexpr uint8_t kWer = 0xB6, kWerDa = 0xB7;          // -> Text: Board wie in den Dateinamen, |, Fassung, |, 1 = nimmt neue Firmware an
// Neue Firmware: 1 | was (0 Prüfsummen samt Unterschrift, 1 Firmware) | Größe (4), dann 2 | ab Byte (4) | Daten, zuletzt 3. Antwort jedes Mal: Ergebnis (1) | nächstes Byte (4)
constexpr uint8_t kErneuern = 0xB8, kErneuernDa = 0xB9;
enum class Neu : uint8_t { Gut, KannNicht, Groesse, Unterschrift, NichtNeuer, Schreiben, Summe };

struct Einstellung {
  uint32_t hz = 0, breite = 0;
  uint8_t sf = 0, cr = 0;
  int8_t dbm = 0;
  uint16_t wort = 0x12;
  uint8_t vorlauf = 16;
};

// Der Funk des Boards
class Funk {
 public:
  virtual ~Funk() {}
  virtual bool setze(Einstellung& e) = 0;  // darf die Leistung auf das kürzen, was das Board kann
  virtual int empfange(uint8_t* ziel, int max, int16_t& rssi, int16_t& snr10) = 0;  // 0 = nichts
  virtual bool sende(const uint8_t* d, int n) = 0;  // startet nur
  virtual bool fertig() = 0;                        // true genau einmal, wenn das Senden zu Ende ist
  virtual void abbruch() = 0;
  virtual bool belegt() = 0;                        // jemand funkt gerade
  virtual uint32_t dauerUs(int n) = 0;
  virtual int16_t rauschen10() = 0;                 // dBm mal 10
  virtual uint32_t fehler() { return 0; }
  virtual bool kannVerstaerken() { return false; }
  virtual bool verstaerke(bool) { return false; }
  virtual bool verstaerkt() { return false; }
};

// Was TafflynMesh zur Anzeige schickt
struct Lage {
  bool da = false;
  uint16_t nachbarn = 0, promille = 0;  // Sendezeit in der letzten Stunde
  uint32_t heute = 0;
  char name[25] = "";
};
enum class Was : uint8_t { Nichts, Post, Weiter, Hallo };
struct Ereignis {
  Was was = Was::Nichts;
  uint8_t stationen = 0;
  int16_t rssi = 0;
  char von[25] = "", an[25] = "";
  uint32_t nr = 0;
};
struct WlanWunsch { char ssid[33], passwort[64], token[33], name[33]; uint16_t port; };

// Alles andere am Board
class Geraet {
 public:
  virtual ~Geraet() {}
  virtual const char* version() = 0;
  virtual uint16_t akkuMv() { return 0xFFFF; }
  virtual int8_t grad() { return -128; }
  virtual uint32_t speicher(bool kleinster) { (void)kleinster; return 0; }
  virtual int wlanDbm() { return 0; }  // Empfang im Heimnetz, 0 = nicht verbunden
  virtual size_t wlanStand(uint8_t* ziel, size_t max) { (void)ziel; (void)max; return 0; }  // Inhalt von WIFI_STATUS, 0 = kein WLAN
  virtual bool wlanSetze(const WlanWunsch&) { return false; }  // merken, danach startet das Modem neu
  virtual void wlanVergiss() {}
  virtual void neustart() {}
  virtual const char* boardName() { return ""; }
  virtual bool erneuerbar() { return false; }
  virtual Neu erneuere(const uint8_t* d, uint16_t n, uint32_t& weiter) { (void)d; (void)n; weiter = 0; return Neu::KannNicht; }
  virtual bool drehe(uint8_t viertel) { (void)viertel; return false; }
  // Kopiert einen Teil des gezeigten Bildes, eine Zeile beginnt immer mit einem neuen Byte. 0 = kein Display oder zu Ende
  struct Schirm { uint16_t w, h; uint8_t nr, art; };
  virtual size_t schirm(Schirm& s, uint16_t ab, uint8_t* ziel, size_t max) { (void)s, (void)ab, (void)ziel, (void)max; return 0; }
};

// Bekommt jedes gehörte und jedes gesendete Paket zu sehen
class Zuhoerer {
 public:
  virtual ~Zuhoerer() {}
  virtual void paket(const uint8_t* d, int n, int16_t rssi, int16_t snr10, uint32_t us, bool raus, uint32_t ms) = 0;
};

class Modem;
// Eine Verbindung: USB oder WLAN
class Sitzung {
 public:
  virtual ~Sitzung() {}
  virtual bool schreibe(const uint8_t* d, size_t n) = 0;  // ganz oder gar nicht
  void beginne(const char* token) { stand_ = 0; token_ = token; an_ = true; darf_ = !token || !token[0]; weg_ = false; }
  void beende() { an_ = false; }
  bool an() const { return an_; }
  bool rauswerfen() const { return weg_; }  // falsches Token

 private:
  friend class Modem;
  uint8_t stand_ = 0, befehl_ = 0, inhalt_[300];
  uint16_t len_ = 0, da_ = 0, crc_ = 0;
  const char* token_ = nullptr;
  bool an_ = false, darf_ = false, weg_ = false;
};

class Modem {
 public:
  Modem(Funk& f, Geraet& g) : f_(f), g_(g) {}
  void nimm(Sitzung& s, const uint8_t* d, size_t n, uint32_t ms);
  void takt(Sitzung* const* s, int n, uint32_t ms);  // so oft wie möglich
  void vergiss(Sitzung& s) { if (sender_ == &s) sender_ = nullptr; }  // Verbindung weg, ein laufendes Paket geht noch raus

  const Lage& lage() const { return lage_; }
  const Ereignis& ereignis() const { return ereignis_; }
  const Einstellung& einstellung() const { return e_; }
  bool bereit() const { return gesetzt_; }
  uint32_t empfangen() const { return rx_; }
  uint32_t gesendet() const { return tx_; }
  int16_t rssi() const { return rssi_; }
  uint32_t sekunden() const { return sek_; }
  Funk& funk() { return f_; }
  Geraet& geraet() { return g_; }
  void zuhoerer(Zuhoerer* z) { hoert_ = z; }

 private:
  void befehl(Sitzung& s, uint8_t c, const uint8_t* p, uint16_t n, uint32_t ms);
  bool antworte(Sitzung& s, uint8_t c, const void* p = nullptr, uint16_t n = 0);
  void fehler(Sitzung& s, uint8_t f) { antworte(s, 0xFE, &f, 1); }
  void anzeige(Sitzung& s, const uint8_t* p, uint16_t n);

  Funk& f_;
  Geraet& g_;
  Zuhoerer* hoert_ = nullptr;
  Einstellung e_;
  Lage lage_;
  Ereignis ereignis_;
  bool gesetzt_ = false, horchen_ = false;  // vor dem Senden erst hören, wenn der Auftraggeber es nicht selbst tut
  Sitzung* sender_ = nullptr;
  uint8_t warte_[255];
  uint16_t warteN_ = 0;
  bool funkt_ = false;
  uint32_t seit_ = 0, frist_ = 0, naechster_ = 0, neustart_ = 0, sek_ = 0, altMs_ = 0, restMs_ = 0;
  uint8_t versuche_ = 0;
  uint32_t rx_ = 0, tx_ = 0;
  int16_t rssi_ = 0, snr_ = 0;
};

uint16_t pruefsumme(uint16_t crc, const uint8_t* d, size_t n);

}  // namespace modem
