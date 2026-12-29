// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// MQTT für TafflynMesh: Observer (meldet gehörte Pakete im Format von MeshCoreToMQTT, wie openHop) und MQTT-Modul (überbrückt Funklücken)
#pragma once
#include "faehrmann.h"
#include "mqtt.h"
#include "tls.h"

class Netzleitung : public Leitung {
 public:
  virtual bool verbinde(const char* host, uint16_t port) = 0;  // darf warten
};

struct MqttZiel {
  char host[64] = "", nutzer[64] = "", passwort[64] = "";
  uint16_t port = 1883;
  bool tls = false, ws = false;
  bool unterschrift = false;  // statt mit Passwort mit dem Schlüssel des Repeaters anmelden, so wollen es die öffentlichen Observer-Netze
};

// Hält die Verbindung: TCP, darauf TLS und WebSocket nach Wunsch, darauf MQTT
class MqttZugang {
 public:
  enum class Lage : uint8_t { Aus, Sucht, Da, Name, Passwort, Zertifikat, Uhr };
  MqttZugang(Netzleitung& n, const MqttZiel& z) : netz_(n), ziel_(z), tls_(n), ws_tcp_(n), ws_tls_(tls_) {}
  bool takt(uint32_t ms, const char* kennung, const char* willeThema = "", const char* wille = "", bool bleibt = false);  // true: gerade angemeldet
  void trenne() { mqtt.beende(); netz_.trenne(); schritt_ = 0; wieder_ = 0; warte_ = 0; lage_ = Lage::Aus; }
  Lage lage() const { return lage_; }
  Mqtt mqtt;

 private:
  bool scheitere(uint32_t ms, Lage l);
  Leitung& oben() { return ziel_.ws ? ws() : ziel_.tls ? static_cast<Leitung&>(tls_) : netz_; }
  WebSocket& ws() { return ziel_.tls ? ws_tls_ : ws_tcp_; }
  Netzleitung& netz_;
  const MqttZiel& ziel_;
  Tls tls_;
  WebSocket ws_tcp_, ws_tls_;
  uint8_t schritt_ = 0;
  uint32_t ab_ = 0, wieder_ = 0, warte_ = 0;
  Lage lage_ = Lage::Aus;
};

class Observer {
 public:
  struct Wahl { MqttZiel ziel; char ort[4] = ""; bool bleibt = false; };  // Ort: Flughafenkürzel. bleibt: der Server merkt sich den Zustand
  Observer(Netzleitung& n, const Wahl& w) : wahl_(w), z_(n, wahl_.ziel) {}
  void takt(uint32_t ms);
  void ende() { if (z_.mqtt.da()) zustand(false); z_.trenne(); }
  MqttZugang::Lage lage() const { return z_.lage(); }
  uint32_t gemeldet() const { return gemeldet_; }

 private:
  void thema(const char* was);
  void zustand(bool da);
  const Wahl wahl_;
  MqttZugang z_;
  char thema_[128], text_[1500];
  uint32_t nr_ = 0, zustandAb_ = 0, angemeldet_ = 0, gemeldet_ = 0;
};

// Das MQTT-Modul: ein zweites „Modem“ neben dem Funk. Was TafflynMesh funkt, hören auch alle anderen mit derselben Brücke, als stünden sie daneben.
// So wächst über Funklücken hinweg ein Netz zusammen. Was mitfährt, entscheidet der Fährmann (faehrmann.h). Themen: tafflyn/mesh/<Brücke>/funk und …/da/<Kennung> (Name, vom Server gemerkt).
// Nachricht: „T1“ | Absender (4) | Unixzeit (4) | Paket | Prüfsumme (8, HMAC-SHA256 mit dem Geheimwort)
class MqttModul : public Zweitmodem {
 public:
  struct Wahl { MqttZiel ziel; char bruecke[25] = "", geheim[33] = ""; };
  MqttModul(Netzleitung& n, const Wahl& w) : wahl_(w), z_(n, wahl_.ziel) { z_.mqtt.empfaenger(post, this); }
  void takt(uint32_t ms);
  void ende();
  MqttZugang::Lage lage() const { return z_.lage(); }
  struct Fund { char kennung[9], name[33]; };
  int funde() const { return n_; }  // wer sonst noch an der Brücke ist
  const Fund& fund(int i) const { return a_[i]; }
  // TafflynOS Mini an derselben Brücke (firmware/components/tafflyn_core/include/tafflyn/minitunnel.hpp). Hier fahren nur fertige Pakete
  using MiniHoerer = void (*)(void* wer, const char* mini, const uint8_t* d, size_t n);
  void hoerer(MiniHoerer f, void* wer) { mini_ = f, miniWer_ = wer; }
  bool istMini(int i) const;  // beherrscht den Abgleich über den Server
  bool zurMini(const char* mini, const uint8_t* d, size_t n);
  const char* geheim() const { return wahl_.geheim; }
  const Faehrmann& faehrmann() const { return f_; }

  bool da() override { return z_.mqtt.da() && plattform::uhrzeit(); }
  void gehoert(const uint8_t* d, int n, uint32_t dauer) override { f_.gehoert(d, n, dauer, ms_); }
  void sende(const uint8_t* d, int n, uint32_t dauer) override;
  int empfange(uint8_t* z, bool funk) override { return f_.naechstes(z, funk, ms_); }

 private:
  static void post(void* ich, const char* thema, const uint8_t* d, size_t n) { static_cast<MqttModul*>(ich)->post(thema, d, n); }
  void post(const char* thema, const uint8_t* d, size_t n);
  void siegel(const uint8_t* d, size_t n, uint8_t* ziel);
  const Wahl wahl_;
  MqttZugang z_;
  Faehrmann f_;
  Fund a_[16];
  int n_ = 0;
  char minis_[16][9];
  int m_ = 0;
  MiniHoerer mini_ = nullptr;
  void* miniWer_ = nullptr;
  uint32_t ms_ = 0;
  char da_[80] = "";
};
