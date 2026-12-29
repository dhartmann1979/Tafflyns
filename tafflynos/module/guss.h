// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Google-Lautsprecher (Nest, Home, alles mit Google Cast) direkt im Heimnetz, ohne Konto: TLS auf Port 8009, darin kleine Protobuf-Pakete mit JSON.
// Hält die Verbindung zum zuletzt bedienten Gerät ein paar Sekunden. Was spielt, spielt auch danach weiter
#pragma once
#include "boxen.h"

class Guss {
 public:
  explicit Guss(Netzleitung& n) : netz_(n), tls_(n) {}
  ~Guss() { delete[] p_; delete[] a_; }
  // Alle warten auf das Netz. ip auch mit Port
  bool schaue(const char* ip, Box& b, BoxStand& s);
  bool laut(const char* ip, int v);
  bool stumm(const char* ip, bool an);
  bool tu(const char* ip, const char* was);     // PLAY, PAUSE, STOP
  bool springe(const char* ip, int sekunde);
  bool weiter(const char* ip, int schritt);
  bool modus(const char* ip, bool zufall, bool wieder);
  bool lade(const char* ip, const BoxTitel* t, int n, int start);
  bool dahinter(const char* ip, const BoxTitel* t, int n);
  bool sender(const char* ip, const char* name, const char* url, const char* logo);
  bool ansage(const char* ip, const char* url, unsigned dauerMs, int laut);  // stellt nur die Lautstärke wieder her
  // Antwort auf kFrage lesen (mDNS, Gruppe 224.0.0.251, Port 5353). Gibt die Zahl der Lautsprecher darin zurück, Gruppen zählen mit
  static const uint8_t kFrage[40];
  static int finde(const uint8_t* p, size_t n, const char* ip, Box* z, int hoechstens);
  void ruhe();                                  // ab und zu: Verbindung auflegen, wenn niemand mehr etwas will
  void auflegen();

 private:
  static constexpr size_t kMax = 48 * 1024;
  bool verbinde(const char* ip);
  bool raus(const char* raum, const char* ziel, const char* text);
  bool frage(const char* raum, const char* ziel, const char* form, ...) __attribute__((format(printf, 4, 5)));  // wartet auf die Antwort mit derselben Nummer
  bool lies(uint32_t frist);                    // nächste Nachricht nach t_, beantwortet Lebenszeichen selbst
  bool empfaenger();                            // welche App läuft, wie laut
  bool medien();                                // was spielt, Nummer der Sitzung
  bool starte();                                // unsere App, falls eine andere läuft
  bool teil(const char* form, ...) __attribute__((format(printf, 2, 3)));
  void eintrag(const BoxTitel& t);
  Netzleitung& netz_;
  Tls tls_;
  char ip_[24] = "", app_[20] = "", weg_[64] = "";  // weg_: Adresse der laufenden App
  bool offen_ = false, abonniert_ = false;
  char* p_ = nullptr;                           // eine Nachricht, wird erst beim ersten Lautsprecher angelegt
  char* a_ = nullptr;                           // Text zum Senden
  size_t n_ = 0;
  const char* t_ = "";                          // JSON der letzten Nachricht
  uint32_t nr_ = 0, zuletzt_ = 0;
  int sitzung_ = 0, laut_ = -1;
  bool stumm_ = false;
};
