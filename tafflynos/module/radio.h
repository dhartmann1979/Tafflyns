// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Radio auf dem Sonos: Er holt den Sender selbst aus dem Internet, die Basis sagt ihm nur, welchen.
// Sender findet man über das freie Verzeichnis radio-browser.info. Mitgeliefert wird keiner
#pragma once
#include "senderbild.h"
#include "wetter.h"

class Radio {
 public:
  static constexpr int kSender = 12;
  enum class Lage : uint8_t { Unbekannt, Aus, Pause, Laedt, Spielt };
  // stand: 0 = noch nicht nachgesehen, 1 = Logo und Seite geprüft, 2 = auch die Webcam, 3 = Webcam von Hand
  struct Sender { char name[64] = "", url[256] = "", logo[256] = "", seite[256] = "", kam[256] = ""; char stand = 0; };
  struct Fund { Sender s; char land[40] = "", art[32] = ""; };
  Radio(Http& h, char* p, size_t max) : http_(h), p_(p), max_(max) {}
  Sender sender[kSender];
  int n = 0;
  bool (*neuer)(void*) = nullptr;  // Ist inzwischen etwas anderes gewünscht? Dann wartet spiele nicht länger auf den Ton
  void* wer = nullptr;
  char sonos[72] = "";  // auch mit Port, oder die Kennung eines anderen Lautsprechers
  static bool taugt(const char* name, const char* url);

  // Alle warten auf das Netz
  bool spiele(int nr);
  bool pause();     // und wieder weiter
  bool naechster(int schritt = 1);
  bool laut(int v);
  bool schaue();    // was läuft gerade?
  // Auf anderen Lautsprechern spielt CMusikDienst, hier steht dann nur, was dort läuft. quelle: Name des Senders
  void zeige(Lage lage, const char* quelle, const char* titel, const char* name, int laut, const char* fehler);
  int nr() const { return nr_; }
  // Leerer Name: was in Deutschland am meisten gehört wird
  static bool suche(Http& h, const char* name, char* p, size_t max, Fund* funde, int* n, int hoechstens, char* fehler, size_t fmax);
  void json(Schreiber& s) const;
  void bild(Schreiber& s, int i) const;  // Logo und Webcam eines Senders
  bool spielt() const { return nr_ >= 0 && lage_ >= Lage::Laedt; }  // einen Sender von uns
  const char* fehler() const { return fehler_; }

 private:
  int seife(const char* dienst, const char* aktion, const char* innen);
  bool feld(const char* name, char* z, size_t max) const;  // aus der letzten Antwort, entschärft
  bool scheitere(int status);
  int lage(char* z, size_t max);
  char senden_[5000], lesen_[5000];
  Http& http_;
  char* p_;
  size_t max_;
  Lage lage_ = Lage::Unbekannt;
  int nr_ = -1, laut_ = -1;
  char titel_[160] = "", name_[40] = "", nameVon_[72] = "", fehler_[160] = "";
};
