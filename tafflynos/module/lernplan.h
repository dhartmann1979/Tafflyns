// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Wann TafflynOS ein Tafflyn nach Blättern seines Tagebuchs fragt und wann es ihm etwas zum Vorlesen bringt (docs/27-tagebuch.md, docs/33-nachschlagen.md).
// Ein Tafflyn hört nur etwa einmal je Minute zu, darum läuft immer höchstens eine Frage. Kennt weder Netz noch Datenbank, prüfen mit pruefen.sh
#pragma once
#include "nachschlagen.h"

struct Lernumwelt {
  unsigned (*frage)(uint32_t id, uint8_t was, const char* text, unsigned n);  // Nummer, 0 = geht gerade nicht
  bool (*fertig)(unsigned nr, uint8_t* lage, const uint8_t** d, unsigned* n);  // Lage wie in tafflyn/draht.hpp: 1 Antwort, 2 Absage, 3 nicht erreicht, 4 Stück fehlt, 6 nicht erlaubt
  unsigned (*lesen)(const char* name, void* z, unsigned max);                 // Ablage der Datenbank, 0 = fehlt
  bool (*schreiben)(const char* name, const void* p, unsigned n);
  bool (*loeschen)(const char* name);
  void (*liste)(const char* anfang, void (*fund)(const char* name, unsigned groesse, void* p), void* p);  // nach Namen geordnet
};
struct Lernwesen { uint32_t id; const char* name; bool schlaeft; };           // bekannt und gerade in Reichweite

class Blaetter {
 public:
  static constexpr int kWesen = 40, kJe = 90;
  static constexpr unsigned kMax = 8000;
  explicit Blaetter(const Lernumwelt& u) : u_(u) {}
  void takt(uint32_t t, const Lernwesen* w, int n, bool frei);  // t: Sekunden seit dem Start. frei: Niemand sonst braucht den Funk
  const char* hole(uint32_t t, uint32_t id, const Lernwesen* w, int n);  // ein Mensch möchte sie jetzt, leer = kommt
  uint32_t holt() const;                                        // für wen, 0 = niemand
  void json(Schreiber& s);                                      // "tage":{…},"holt":…,"hinweis":{…}
  unsigned blatt(uint32_t id, unsigned tag, uint8_t* z, unsigned max);

 private:
  struct Stand { uint32_t id, wieder, kennung; bool schlief, wunsch, gemerkt; };
  struct Kopf { uint32_t kennung, stand; uint16_t tag; bool fertig; };
  Stand* fuer(uint32_t id);
  void laden();
  void merken();
  void antwort(uint32_t t, uint8_t lage, const uint8_t* d, unsigned n);
  Kopf neuestes(uint32_t kennung);
  static bool pruefe(const uint8_t* d, unsigned n, Kopf& k);
  void sag(uint32_t id, const char* text);
  Lernumwelt u_;
  Stand s_[kWesen] = {};
  bool geladen_ = false;
  unsigned nr_ = 0;
  uint32_t wer_ = 0, hinweisFuer_ = 0;
  Kopf gefragt_ = {};
  char hinweis_[128] = "";
};

class Vorleser {
 public:
  explicit Vorleser(const Lernumwelt& u) : u_(u) {}
  struct Wunsch { uint32_t id; uint8_t thema, hobby; char name[25]; };
  // Wer ist dran? Danach kommt genau einmal nichts() oder bringe()
  bool wunsch(uint32_t t, const Lernwesen* w, int n, Wunsch& z);
  void nichts(uint32_t t);
  void bringe(uint32_t t, const Nachschlag::Fund& f);
  bool takt(uint32_t t, const Lernwesen* w, int n, bool frei);  // true: Es hat den Text bekommen, er steht in fund()
  const Nachschlag::Fund& fund() const { return f_; }
  const char* jetzt(uint32_t t, uint32_t id, const Lernwesen* w, int n);
  void vergiss();                                               // Modul aus

 private:
  struct Stand { uint32_t id, wieder, zuletzt; uint8_t thema, hobby; };
  Stand* fuer(uint32_t t, uint32_t id);
  void pause(uint32_t t, uint32_t dauer);
  Lernumwelt u_;
  Stand s_[Blaetter::kWesen] = {};
  enum { Ruhe, Sucht, Bereit, Unterwegs } lage_ = Ruhe;
  unsigned nr_ = 0;
  uint32_t seit_ = 0;
  Wunsch w_ = {};
  Nachschlag::Fund f_;
};
