// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Einzug in Tafflyns Welt (docs/56-umzug-welt.md): Ein ausgewachsenes Tafflyn zieht vom Gerät auf TafflynOS, das Gerät wird frei.
// Ohne Standardbibliothek, weil derselbe Quelltext in TafflynOS und in den Tests läuft.
//
//   TafflynOS                                 Gerät
//   Bitte (Vollsicherung)          -->
//   prüft den Koffer, speichert    <--        Koffer
//   merkt „gefragt“, dann Abreise  -->        schreibt „ausgezogen“, antwortet noch 15 s auf Wiederholungen, startet leer neu
//   merkt „wohnt hier“             <--        ja
//
// Zurück geht es umgekehrt: Das leere Gerät holt den Koffer in Stücken, packt ihn aus, zählt die Fassung hoch und meldet sich damit.
//
// Es gibt nie zwei und nie keins: Bis zum „ja“ gilt der Koffer nicht, danach löscht ihn nichts mehr. Geht die Antwort verloren, fragt
// TafflynOS weiter und sieht nach, wer dort inzwischen lebt. Lebt ein Bewohner auf seinem Gerät weiter (Fehler bis 1.17.1), holt „beginne“
// den neueren Koffer von dort und lässt es noch einmal abreisen. Meldet sich das Gerät nicht mehr, entscheidet der Mensch, der es vor sich hat.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "tafflyn/draht.hpp"

namespace tafflyn {

constexpr unsigned kAusgewachsenTage = 35;                   // letzte Stufe, ab hier darf es ausziehen (EvolutionRules::grossAfter)
constexpr uint32_t kAbreiseAb = 1 << 16 | 17 << 8 | 2;          // Tafflyns 1.17.2: Ältere Geräte sagen Ja zur Abreise und behalten es trotzdem
constexpr char kWeltName[] = "Tafflyns Welt";                 // Ziel des Umzugs, steht auch auf dem Display des Geräts

// Kopf einer Vollsicherung (SicherungKopf in sicherung.hpp), geprüft samt Prüfsumme über alles
struct KofferKopf { uint32_t kennung, id, fassung, roh; uint8_t stufe, form; unsigned tage; char name[25]; };
bool liesKoffer(const uint8_t* d, size_t n, KofferKopf& k);

struct EinzugEintrag {
  enum Lage : uint8_t { Frei = 0, Abreise = 1, Wohnt = 2,
                       Zurueck = 3,   // Der Mensch sagt, es ist noch auf dem Gerät. Gespeichert, nie umnummerieren
                       Rueckweg = 4 };  // Es wohnt noch hier und wartet auf ein leeres Gerät. gefragt: Der ganze Koffer ging hinaus
  uint32_t kennung = 0, id = 0, fassung = 0;                 // das Tafflyn, sein letztes Gerät, siehe sicherung.hpp
  uint32_t seit = 0;                                         // Unix-Zeit des Einzugs
  uint8_t lage = Frei;
  uint8_t gefragt = 0;                                       // die Abreise ging hinaus und niemand weiß, ob sie ankam
  uint8_t stufe = 0, form = 0, ton = 0, satt = 0, hell = 0, anhang = 255, beruf = 0, lehrling = 0;  // wie Bewohner in draht.hpp
  uint8_t bildLen = 0, bild[64] = {};
  char name[25] = "";
  uint8_t vonApp = 0;                                        // kam aus einer App, nicht von einem Gerät
  uint32_t an = 0;                                           // Rückweg: Nur dieses Gerät (oder diese App) bekommt den Koffer, 0 = noch offen
};

class IEinzugHaus {
 public:
  virtual ~IEinzugHaus() = default;
  virtual unsigned frage(uint32_t id, uint8_t was, const uint8_t* d, size_t n) = 0;  // Fernwartung, Nummer des Auftrags, 0 = Brücke weg
  // Speichern gilt ganz oder gar nicht und ist bei true sicher auf der Karte
  virtual bool legeKoffer(uint32_t kennung, const uint8_t* d, size_t n) = 0;
  virtual bool loescheKoffer(uint32_t kennung) = 0;
  virtual bool merke(const EinzugEintrag* l, size_t n) = 0;
  virtual void aussehen(uint32_t id, EinzugEintrag& e) = 0;
  virtual uint32_t uhr() = 0;                                // Unix-Zeit, 0 = unbekannt
};

class Einzug {
 public:
  static constexpr size_t kPlaetze = 200;
  static constexpr uint32_t kFrischS = 120, kNochmalS = 5, kAufgebenS = 600;
  static constexpr unsigned kVersuche = 4;
  explicit Einzug(IEinzugHaus& h) : h_(h) {}
  void lade(const EinzugEintrag* l, size_t n);               // nach dem Start

  const char* beginne(uint32_t id, uint32_t s);              // "" = es geht los, sonst warum nicht. s = Laufzeit in Sekunden
  void tick(uint32_t s);
  // Antwort der Fernwartung, lage wie Inhalt::Fern in draht.hpp: 1 Antwort, 2 Absage, 3 nicht erreicht, 4 abgerissen, 5 unklar, 6 geht nicht
  bool antwort(unsigned nr, uint8_t lage, const uint8_t* d, size_t n, uint32_t s);  // true = gehörte hierher
  // Der Mensch sieht am Gerät nach: ja = es ist dort ausgezogen, nein = es ist noch dort
  const char* entscheide(uint32_t kennung, bool ausgezogen);

  // ---- Rückweg auf ein leeres Gerät. Hier gestrichen wird es erst, wenn es dort sicher gespeichert ist
  const char* zurueck(uint32_t kennung);                     // Der Mensch holt es zurück. "" = es wartet jetzt auf ein leeres Gerät
  const char* bleibtDoch(uint32_t kennung);
  const EinzugEintrag* rueckweg() const;                     // wer wartet, höchstens eines
  // Darf „an“ den Koffer bis zum Byte „bis“ von „gesamt“ haben? Das letzte Stück gibt es erst, wenn das auf der Karte steht
  bool gib(uint32_t kennung, uint32_t an, size_t bis, size_t gesamt, uint32_t s);
  bool angekommen(uint32_t kennung, uint32_t fassung);       // Es lebt dort, mit höherer Fassung. true = hier gestrichen
  // Wer den Koffer gerade bekommt. 0 = noch niemand, oder er hat vor dem letzten Stück aufgegeben
  uint32_t vergeben(uint32_t s) const { const EinzugEintrag* e = rueckweg(); return e && (e->gefragt || s - gabSeit_ < 60) ? e->an : 0; }
  bool ungewiss(const EinzugEintrag& e, uint32_t s) const { return e.lage == EinzugEintrag::Rueckweg && e.gefragt && s - gabSeit_ > kAufgebenS; }

  enum class Schritt : uint8_t { Ruhe, Packt, Reist };
  Schritt schritt() const { return schritt_; }
  uint32_t wer() const { return wer_; }                      // Gerät, von dem gerade jemand umzieht
  const char* meldung() const { return meldung_; }           // für den Menschen, leer = alles gut
  const EinzugEintrag* eintraege() const { return l_; }
  size_t anzahl() const { return n_; }
  bool offen(const EinzugEintrag& e) const { return e.lage == EinzugEintrag::Abreise && e.gefragt; }

 private:
  EinzugEintrag* finde(uint32_t kennung);
  bool merke() { return h_.merke(l_, n_); }
  void frageKoffer(uint32_t s);
  void frageAbreise(EinzugEintrag& e, uint32_t s);
  void nimm(const uint8_t* d, size_t n, uint32_t s);
  void nachgesehen(EinzugEintrag& e, uint8_t lage, const uint8_t* d, size_t n, uint32_t s);
  void siehNach(uint32_t s);
  void bleibt(const char* warum, size_t n = 0);              // der Umzug findet nicht statt
  void wohnt(EinzugEintrag& e);
  void sage(const char* text, size_t n = 0);
  void entferne(EinzugEintrag* e);
  IEinzugHaus& h_;
  EinzugEintrag l_[kPlaetze];
  size_t n_ = 0;
  Schritt schritt_ = Schritt::Ruhe;
  uint32_t gabSeit_ = 0;                                     // das letzte Stück auf dem Rückweg
  uint32_t wer_ = 0, kennung_ = 0, seit_ = 0, zuletzt_ = 0, gepackt_ = 0;
  unsigned nr_ = 0, versuche_ = 0;
  bool frisch_ = false;                                      // der Koffer ist aus diesem Lauf
  bool sieht_ = false;                                       // die laufende Frage klärt nur, wer dort lebt
  bool vorher_ = false;                                      // war schon vor dieser Frage unklar
  char meldung_[200] = "";
};

// Was die Basis über einen Bewohner sagt, der zurück möchte. false: Der Koffer ist beschädigt
bool rueckwegAus(const EinzugEintrag& e, const uint8_t* koffer, size_t n, draht::Rueckweg& r);

}  // namespace tafflyn
