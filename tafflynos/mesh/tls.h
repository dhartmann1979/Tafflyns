// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Verschlüsselung (TLS 1.2, BearSSL) und WebSocket als Schichten auf einer Leitung. Beide warten nie.
#pragma once
#include <bearssl.h>

#include "plattform.h"

class Tls : public Leitung {
 public:
  explicit Tls(Leitung& u) : u_(u) {}
  bool beginne(const char* host, uint32_t unixzeit, const char* sprache = nullptr);  // u ist frisch verbunden. host muss im Zertifikat stehen
  bool bereit();                                      // Handschlag fertig
  int fehler() const { return br_ssl_engine_last_error(&c_.eng); }  // 0 = keiner, 62 = Zertifikat unbekannt
  bool verbunden() override;
  int lies(uint8_t* z, int max) override;
  bool schreibe(const uint8_t* d, int n) override;
  void trenne() override { u_.trenne(); }

  void jeder() { jeder_ = true; }                     // vor beginne: nimmt auch selbst gemachte Zertifikate. Nur für Geräte im Heimnetz

 private:
  struct Egal { const br_x509_class* art; br_x509_decoder_context d; bool erstes; } egal_;
  static const br_x509_class kEgal;
  bool jeder_ = false;
  void pumpe();
  Leitung& u_;
  br_ssl_client_context c_;
  br_x509_minimal_context x_;
  const char* alpn_ = nullptr;
  uint8_t puffer_[BR_SSL_BUFSIZE_BIDI];
};

class WebSocket : public Leitung {
 public:
  explicit WebSocket(Leitung& u) : u_(u) {}
  bool beginne(const char* host, const char* pfad);
  bool bereit();
  bool verbunden() override { return !zu_ && u_.verbunden(); }
  int lies(uint8_t* z, int max) override;
  bool schreibe(const uint8_t* d, int n) override { return rahmen(2, d, n); }
  void trenne() override { u_.trenne(); }

 private:
  bool rahmen(uint8_t art, const uint8_t* d, int n);
  int byte();  // -1 = nichts da
  Leitung& u_;
  bool offen_ = false, zu_ = true;
  uint8_t e_[512], kopf_[10], ping_[125];
  int da_ = 0, ab_ = 0, k_ = 0;
  uint32_t rest_ = 0;
  uint8_t art_ = 0, pingN_ = 0;
  char zeile_[64];
  uint8_t zn_ = 0;
  bool erste_ = true;
};
