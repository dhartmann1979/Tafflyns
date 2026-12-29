// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Spotify fernsteuern (Web API mit der eigenen Kennung des Benutzers, braucht Premium) und Links zu YouTube Music merken.
// Der Ton läuft nie über die Basis: Spotify spielt auf seinen Geräten, YouTube im offiziellen Spieler im Browser
#pragma once
#include "wetter.h"

class Spotify {
 public:
  static const char* const kZurueck;  // dorthin schickt Spotify nach dem Anmelden. Dort lauscht niemand, die Adresse wird kopiert
  Spotify(Http& h, char* p, size_t max) : http_(h), p_(p), max_(max) {}
  void puffer(char* p) { p_ = p; }    // geliehen: muss da sein, solange eine der Anfragen läuft
  struct Stand { bool spielt = false; char titel[120] = "", kuenstler[100] = "", bild[160] = ""; } stand;
  char kennung[40] = "", geraet[80] = "", geraetName[60] = "";

  bool lade(char* text);              // aus merke, verändert text
  bool merke(Schreiber& s) const;
  bool da() const { return dauer_[0]; }
  void vergiss();
  const char* fehler() const { return fehler_; }

  bool anmeldung(const char* kenn, char* url, size_t max);  // Adresse zum Anmelden
  // Alle Folgenden warten auf das Netz. neu: danach merken, die Anmeldung hat sich geändert
  bool code(const char* adresse);
  bool schaue();
  bool tu(const char* was);           // previous, next, pause: hält an oder spielt weiter
  bool spiele(const char* uri);
  bool nimm(const char* id, const char* name);  // Gerät, auf dem es spielt
  bool listen(Schreiber& s);          // [{uri,n,k,bild}]
  bool suche(const char* wonach, Schreiber& s);
  bool geraete(Schreiber& s);         // [{id,n,an}]
  bool neu = false;

 private:
  bool marke(const char* felder);
  int ruf(const char* art, const char* pfad, const char* inhalt = nullptr);
  bool gut(int status);
  void eintrag(Schreiber& s, Json o, const char* art, bool* erstes);
  Http& http_;
  char* p_;
  size_t max_;
  char pruefer_[65] = "", zustand_[17] = "", wartet_[40] = "", dauer_[700] = "", zugang_[900] = "", fehler_[200] = "";
  uint32_t bis_ = 0;
};

struct YouTube {
  static constexpr int kMax = 60;
  struct Link { char id[80] = "", name[64] = "", art[48] = "", bild[128] = ""; };  // id: „l“ und eine Playlist oder „v“ und ein Video
  Link l[kMax];
  int n = 0;
  static bool lies(const char* link, char* id, size_t max);  // aus einem geteilten Link
  static bool frage(Http& h, char* p, size_t max, Link* l);  // Name und Bild
  void lade(char* text);
  bool merke(Schreiber& s) const;
};
