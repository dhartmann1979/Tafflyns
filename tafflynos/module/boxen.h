// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Alle Sonos-Lautsprecher im Haus, direkt über das Heimnetz: Räume, Gruppen, Lautstärke, Warteschlange. Kein Konto, keine Cloud.
// Ein Raum genügt, er kennt die anderen
#pragma once
#include "wetter.h"

struct Box { enum { kSonos, kGoogle, kDlna, kHaus, kEcho }; Box() {} char ip[24] = "", id[72] = "", name[48] = "", chef[72] = ""; char typ = kSonos; int laut = -1; bool stumm = false; int bass = 99, hoehen = 99; bool fuelle = false; char marke[40] = "", sender[64] = ""; uint32_t senderAb = 0; bool ruft = false; };  // Box() {}: sonst lägen die festen Felder voll ausgeschrieben im Kernel, 50 KB. 99: noch nicht gelesen. marke: Hersteller und Modell. sender: den haben wir dort gestartet, senderAb: wann. ruft: unterbricht für Ansagen selbst
   // ip: mit Port. chef: wer die Gruppe führt
struct BoxStand {
  enum class Lage : uint8_t { Unbekannt, Aus, Pause, Laedt, Spielt } lage = Lage::Unbekannt;
  char titel[120] = "", kuenstler[100] = "", album[100] = "", bild[200] = "", quelle[160] = "", lied[12] = "";
  int stelle = 0, dauer = 0, nr = 0, von = 0;  // s, Platz in der Warteschlange
  bool schlange = false, zufall = false, wieder = false;
};
struct BoxTitel { char url[96], bild[96], titel[80], kuenstler[64], album[64]; const char* art; int dauer; };

void lied(char* z, const char* url);  // „00c0ffee“ oder „n00c0ffee“, wenn die Adresse auf ein eigenes Lied zeigt, sonst leer

class Boxen {
 public:
  static constexpr int kBoxen = 16;
  Boxen(Http& h, char* p, size_t max) : http_(h), p_(p), max_(max) {}
  Box b[kBoxen];
  BoxStand st[kBoxen];  // gilt nur für den Chef einer Gruppe
  int n = 0;
  int finde(const char* id) const;
  int chefVon(int i) const { const int c = i < 0 ? -1 : finde(b[i].chef); return c < 0 ? i : c; }

  // Alle warten auf das Netz. false: fehler() sagt, warum
  bool lies(const char* ip);        // Räume und Gruppen neu holen
  bool lautLesen(int i);
  bool schaue(int chef);            // was läuft in dieser Gruppe?
  bool laut(int i, int v);
  bool stumm(int i, bool an);
  bool klangLesen(int i);           // Bass, Höhen, Loudness
  bool bass(int i, int v);          // -10 bis 10
  bool hoehen(int i, int v);
  bool fuelle(int i, bool an);      // Loudness: füllt leise Musik unten und oben auf
  bool tauf(int i, const char* name);
  bool dazu(int i, int chef);
  bool allein(int i);
  bool weiter(int chef, int schritt);
  bool pause(int chef);             // und wieder weiter
  bool springe(int chef, int sekunde);
  bool modus(int chef, bool zufall, bool wieder);
  bool leeren(int chef);
  bool anhaengen(int chef, const BoxTitel& t);
  struct Favorit { char id[16], name[80], art[60], bild[200]; };
  int favoriten(int i, Favorit* f, int max);     // aus der Sonos-App, auch von Spotify und YouTube Music. -1 = ging nicht
  bool favorit(int chef, const char* id);
  bool abspielen(int chef, int nr);  // ab diesem Platz der Warteschlange, erster = 1
  const char* fehler() const { return fehler_; }
  void vergissFehler() { fehler_[0] = 0; }

 private:
  int seife(const char* ip, const char* pfad, const char* dienst, const char* aktion, const char* innen);
  int spieler(int i, const char* aktion, const char* innen = "") { return seife(b[i].ip, "/MediaRenderer/AVTransport", "AVTransport", aktion, innen); }
  int regler(int i, const char* aktion, const char* innen) { return seife(b[i].ip, "/MediaRenderer/RenderingControl", "RenderingControl", aktion, innen); }
  bool feld(const char* name, char* z, size_t max) const;
  bool gut(int status);
  Http& http_;
  char* p_;
  size_t max_;
  char fehler_[160] = "";
};
