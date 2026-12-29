// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Google Home über den Google Assistant Service (gRPC, v1alpha2): ein Satz hin, gesprochene Antwort zurück. Kostenlos, braucht einen eigenen
// OAuth-Zugang des Menschen (Google Cloud, Art „Desktop-App“). HTTP/2 nur so weit, wie ein einzelner Aufruf es braucht
#pragma once
#include "http.h"

class Google {
 public:
  explicit Google(Netzleitung& n, Http& h) : netz_(n), http_(h), tls_(n) {}
  char id[160] = "", geheim[80] = "", dauer[520] = "";  // dauer: Refresh-Token, kommt aus tausche()
  bool da() const { return dauer[0]; }
  // Code aus der Anmeldung im Browser gegen den dauerhaften Zugang tauschen. 200 = geschafft
  int tausche(const char* code, char* p, size_t max);
  void vergiss() { dauer[0] = marke_[0] = 0; }
  // 200 = beantwortet. text: was Google schreibt, oft leer. ton: 16 kHz, was Google sagt
  int frage(const char* satz, char* text, size_t textMax, int16_t* ton, size_t tonMax, size_t* tonN, char* p, size_t max);

  static constexpr const char* kZurueck = "http://127.0.0.1:8571/";  // dorthin schickt Google den Browser. Es muss dort niemand antworten
  static const char* dienst;       // nur für Prüfungen änderbar
  static const char* anmeldung;

 private:
  int hole(const char* felder, char* p, size_t max);
  bool rahmen(uint8_t art, uint8_t flags, uint32_t strom, const uint8_t* d, size_t n);
  Netzleitung& netz_;
  Http& http_;
  Tls tls_;
  char marke_[400] = "";           // gilt etwa eine Stunde
  uint32_t bis_ = 0;
};
bool istBefehl(const char* satz);  // „Mach das Licht an“, nicht „Wie wird das Wetter?“
