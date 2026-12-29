// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Besuch: Tafflyns aus der Tafflyns-App (Handy, PC) sind auf TafflynOS zu sehen und treffen über die Funkbrücke die Tafflyns auf den Geräten.
// UDP im Heimnetz, ohne Anmeldung (docs/55-besuch.md). Ohne Standardbibliothek, wie draht.hpp
//   App -> Rundruf: Suche. Basis -> App: Hier (Name). Danach App -> Basis: Gast alle zwei Sekunden, Funk in beide Richtungen, zum Schluss Weg.
//   Jede Minute Ahnen: seine Familie für den Stammbaum, in Stücken. Ältere Basen überhören das
//   Frage und Antwort: Auszug aus der App in Tafflyns Welt, siehe unten
//   App -> Rundruf: MiniSuche. TafflynOS Mini -> App: MiniHier (Kennung, Name). Danach sprechen App-Tafflyns mit ihr dasselbe wie ein Gerät
//   (nest.hpp): Nest in beide Richtungen, dazu Funk. Auf Suche antwortet sie nicht, ältere Apps hielten sie sonst für TafflynOS
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "tafflyn/draht.hpp"

namespace tafflyn::besuch {

constexpr uint16_t kPort = 4291;
constexpr size_t kKopf = 4;           // 'T' 'G' Fassung Art
constexpr size_t kMax = 600;
enum class Art : uint8_t { Suche = 1, Hier, Gast, Funk, Weg, Ahnen, Frage, Antwort, Rueckweg, MiniSuche, MiniHier, Nest };

// Was die Basis zeigt. Texte sind UTF-8, enden mit 0 und sind nach liesGast() sauber
struct Gast {
  uint32_t id = 0;
  uint8_t stufe = 0, form = 0, ton = 0, satt = 0, hell = 0, anhang = 255, beruf = 0, lehrling = 0;  // wie Bewohner in draht.hpp
  uint8_t akku = 255, merkmal = 0, art = 0;       // merkmal: 1 = schläft, 2 = lädt, 4 = möchte ausziehen und darf, 8 = lässt sich von der Basis pflegen (gast_pflege.hpp), 16 = das Licht ist aus. art: des Gedankens (Moment::Art)
  uint32_t tutSeit = 0;                           // Sekunden
  uint16_t regungNr = 0, regungVor = 0;           // Zehntelsekunden
  uint8_t bildLen = 0, bild[64] = {};             // Aussehen für den Zeichner
  char name[25] = "", wo[33] = "", tut[61] = "", gedanke[161] = "", regung[24] = "";
};
size_t kopf(uint8_t* z, Art a);                                    // 4
bool lies(const uint8_t* p, size_t n, Art& a);
size_t baueGast(uint8_t* z, const Gast& g);                        // Ziel kMax, mit Kopf
bool liesGast(const uint8_t* p, size_t n, Gast& g);                // mit Kopf

// Nur was Tafflyns einander sagen, kommt über den Besuch hinaus oder herein. Nie Basen, Fernwartung, Updates, Module, Radio
bool darf(const uint8_t* paket, size_t n);
inline uint32_t absender(const uint8_t* p) { return p[8] | p[9] << 8 | p[10] << 16 | static_cast<uint32_t>(p[11]) << 24; }
// Unterschreibt ein Paket aus der Gruppe „von“ neu für die Gruppe „nach“ (Passwörter, leer = öffentliche Gruppe). false: gehört nicht dorthin
bool umschreiben(uint8_t* p, size_t n, const char* von, const char* nach);
bool echt(const uint8_t* p, size_t n, const char* gruppe);  // aus dieser Gruppe und unverfälscht

// Ein Paket zwischen einem Tafflyn und seiner Basis (nest.hpp) oder ihr Ruf: Das geht als Art::Nest
bool istNest(const uint8_t* paket, size_t n);
inline uint32_t empfaenger(const uint8_t* p) { return p[20] | p[21] << 8 | p[22] << 16 | static_cast<uint32_t>(p[23]) << 24; }
constexpr size_t kMiniName = 24;
size_t baueMiniHier(uint8_t* z, uint32_t id, const char* name);     // Ziel kMax

// HIMMEL (himmel.hpp) von der Basis für Gäste, in der öffentlichen Gruppe. Ziel: kHimmelPaket Byte. Rückgabe: Länge
constexpr size_t kHimmelPaket = 25 + 1 + 22 + 8;
size_t baueHimmel(uint8_t* z, const uint8_t himmel[22], uint32_t absender, uint16_t nr, uint32_t zeit);

// Ahnen: Kennung, Anfang dieses Stücks, Länge des Ganzen, dann ein Stück von ahnenJson()
struct AhnenTeil { uint32_t id = 0; size_t ab = 0, gesamt = 0, n = 0; const char* text = nullptr; };
constexpr size_t kAhnenMax = 6000, kAhnenTeil = 500;
bool liesAhnen(const uint8_t* p, size_t n, AhnenTeil& t);          // mit Kopf

// Rueckweg: Basis -> App, wer aus Tafflyns Welt auf einen leeren Platz zurück möchte (draht::Rueckweg). Holt die App es, gehen dieselben
// Fragen und Antworten in die andere Richtung: 7 Koffer, 17 „es wohnt jetzt hier“ mit der neuen Fassung (u32). id ist dabei die Kennung
size_t baueRueckweg(uint8_t* z, const draht::Rueckweg& r);         // Ziel kMax, mit Kopf
bool liesRueckweg(const uint8_t* p, size_t n, draht::Rueckweg& r);

// ---- Auszug aus der App (docs/56-umzug-welt.md): derselbe Ablauf wie bei einem Gerät (einzug.hpp), nur ohne Funkbrücke
//   Frage:   id u32, Nummer u16, was u8, ab u32, Schlüssel der Basis 32, Länge u8, Daten, Siegel 8
//   Antwort: id u32, Nummer u16, Lage u8, Länge des Ganzen u32, ab u32, Schlüssel der App 32, Siegel 8, Stück verschlüsselt
// was 0 (id 0): Diese Basis nimmt Ausgewachsene auf. 7: Koffer, 17: Abreise wie NestFern. Die Basis fragt nach dem ersten fehlenden Stück,
// die App schickt ab dort bis zu kSchub Stücke. Ein Schlüsseltausch je Umzug: Mithören hilft nicht, und nur wer den Koffer bekam, kann abreisen lassen
constexpr size_t kStueck = 480, kSchub = 12, kKofferMax = 160 * 1024, kFrageDaten = 64;
constexpr size_t kFrageKopf = kKopf + 4 + 2 + 1 + 4 + 32 + 1, kAntwortKopf = kKopf + 4 + 2 + 1 + 4 + 4 + 32 + 8, kSiegel = 8;

// Pflegen von der Basis aus (gast_pflege.hpp), mit denselben Fragen und Antworten und einem eigenen Schlüsseltausch:
// kGruss bringt nur die Schlüssel. Danach kZustand (JSON) und kTun (Auftrag als Text), beide gesiegelt. Ihre Nummern beginnen bei kPflegeNr und steigen,
// so läuft kein Auftrag zweimal und keine alte Frage noch einmal
constexpr uint8_t kZustand = 1, kTun = 6, kGruss = 127;             // die ersten beiden wie NestFern
constexpr uint16_t kPflegeNr = 0x8000;
constexpr uint8_t kPflegbar = 8, kDunkel = 16;                      // in Gast::merkmal

struct Schloss {
  uint8_t k[32] = {};
  void setze(const uint8_t geheim[32], const uint8_t fremd[32]);
  void strom(uint8_t* d, size_t n, uint16_t nr, uint32_t ab) const;  // ver- und entschlüsselt, ab ein Vielfaches von kStueck
  void siegel(uint8_t aus[kSiegel], const uint8_t* a, size_t an, const uint8_t* b, size_t bn) const;
};
struct Frage { uint32_t id = 0, ab = 0; uint16_t nr = 0; uint8_t was = 0, l = 0; const uint8_t *schluessel = nullptr, *daten = nullptr, *siegel = nullptr; size_t vorSiegel = 0; };
bool liesFrage(const uint8_t* p, size_t n, Frage& f);               // mit Kopf
size_t baueAngebot(uint8_t* z);                                     // Ziel kMax

// Wer antwortet: merkt sich, mit wem es geht. Eine 17 gilt nur von dem, der den Koffer bekam
class Geber {
 public:
  bool nimm(const uint8_t* p, const Frage& f, const uint8_t zufall[32], bool pflege = false);  // false = nicht antworten. zufall: 32 frische Byte. pflege: statt Koffer und Abreise
  size_t antwort(uint8_t* z, const Frage& f, uint8_t lage, const uint8_t* d, size_t gesamt, uint32_t ab) const;  // Ziel kMax, d = das Ganze. 0 = nichts mehr
  bool neu() { const bool n = neu_; neu_ = false; return n; }        // seit dem letzten Mal ein anderer

 private:
  uint8_t pub_[32] = {}, fremd_[32] = {};
  bool kennt_ = false, neu_ = false;
  Schloss s_;
};

// Wer fragt: holt eine Antwort in Stücken
class Holer {
 public:
  ~Holer() { delete[] puffer_; }
  void beginne(uint32_t id, uint16_t nr, uint8_t was, const uint8_t* d, size_t n, const uint8_t geheim[32]);
  size_t frage(uint8_t* z);                                         // die nächste Bitte, Ziel kMax
  bool nimm(const uint8_t* p, size_t n, bool& weiter);              // true = neues Stück. weiter: gleich noch einmal fragen
  bool fertig() const { return lage_ != 0; }
  bool kennt() const { return kennt_; }
  size_t hat() const { return luecke() * kStueck; }                 // so viel ist am Stück da
  uint8_t lage() const { return lage_; }                            // wie Fern in draht.hpp: 1 Antwort, 2 Absage
  uint32_t id() const { return id_; }
  uint16_t nr() const { return nr_; }
  const uint8_t* daten() const { return puffer_; }
  size_t laenge() const { return gesamt_; }

 private:
  size_t luecke() const;
  uint32_t id_ = 0, gesamt_ = 0;
  size_t schub_ = 0;                                                // hier begann der laufende Schub
  uint16_t nr_ = 0;
  uint8_t was_ = 0, lage_ = 0, kommt_ = 0, l_ = 0, d_[kFrageDaten], ich_[32], pub_[32], fremd_[32];
  bool kennt_ = false;                                              // Schlüssel der App
  Schloss s_;
  uint8_t* puffer_ = nullptr;                                       // endet mit 0, eine Absage ist Text
  bool da_[kKofferMax / kStueck + 1];
};

}  // namespace tafflyn::besuch
