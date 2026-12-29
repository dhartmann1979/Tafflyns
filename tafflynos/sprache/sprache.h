// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Zuhören, verstehen, schalten, antworten. Reihenfolge einer Frage:
//  1. Hören: Aufnahme -> Text (ein Space bei Hugging Face oder ein Dienst mit der Schnittstelle von OpenAI)
//  2. Schalten: Home Assistant versucht den Satz zuerst selbst. Das kostet nichts und bleibt im Haus
//     Findet er nichts oder gibt es ihn noch nicht, versucht es Google Home
//  3. Denken: Nur was Home Assistant nicht versteht, geht an ein Sprachmodell
//  Gehör, Denken und Stimme haben je einen Ersatz. Ist das kostenlose Kontingent leer, springt er still ein
//  4. Sprechen: Antwort -> Ton (wieder Space oder Dienst), den holt sich der Sonos ab
// Jeder Dienst ist austauschbar und ab Werk leer. Ohne Eintrag verlässt nichts das Haus
#pragma once
#include "google.h"

struct Dienst {
  char url[128] = "";       // „https://….hf.space“ = Space, sonst Grundadresse wie „https://router.huggingface.co/v1“
  char modell[80] = "";     // beim Denken nötig, beim Sprechen auch „Modell|Stimme“
  char schluessel[128] = "";
  bool da() const { return url[0]; }
  bool space() const;
  bool gemini() const;      // eigene Schnittstelle von Google, „…googleapis.com/v1beta“
};
struct SpracheWahl {
  Dienst hoeren, denken, sprechen, ersatz[3];  // ersatz in derselben Reihenfolge
  char haus[128] = "", hausSchluessel[256] = "";  // Home Assistant, zum Beispiel http://192.168.178.20:8123
  char sonos[72] = "";  // IP-Adresse eines Sonos oder Kennung eines anderen Lautsprechers („g-…“, siehe musikdienst.h)
  char name[25] = "";       // wer antwortet
  uint8_t laut = 30;        // Lautstärke für Ansagen, 0 = nicht ändern
};

class Sprache {
 public:
  enum class Lage : uint8_t { Ruhe, Hoert, Versteht, Denkt, Spricht, Fehler };
  Sprache(Netzleitung& n, char* puffer, size_t max) : http_(n), google(n, http_), p_(puffer), max_(max) {}

  // Geliehen: Er muss da sein, solange eine der Anfragen läuft. 0 = zurückgenommen, dann geht auch der Ton von Google Home
  void puffer(char* p) { p_ = p; if (!p) delete[] ton_, ton_ = nullptr; }

 private:
  Http http_;

 public:
  Google google;
  SpracheWahl wahl;
  char wesen[1200] = "";    // wie er redet, kommt von der SD-Karte

  // Alle warten, bis sie fertig sind. false: siehe fehler()
  bool hoere(const int16_t* d, size_t n, unsigned hz, char* text, size_t max);
  bool antworte(const char* frage, char* antwort, size_t max);
  bool sprich(const char* text, uint8_t* wav, size_t max, size_t* n);  // Ergebnis ist eine WAV-Datei
  bool sonosSpiele(const char* url, unsigned dauerMs);                 // danach läuft die Musik weiter
  bool sonosName(const char* ip, char* z, size_t max);
  struct { bool haus = true, google = true, denken = true; } an;  // ausgeschaltete Module: Die Einträge bleiben, gefragt wird dort niemand
  bool mitHaus() const { return an.haus && wahl.haus[0]; }
  bool mitGoogle() const { return an.google && google.da(); }
  bool mitDenken() const { return an.denken && wahl.denken.da(); }
  bool geschaltet() const { return geschaltet_; }                      // die letzte Antwort kam von Home Assistant
  const char* fehler() const { return fehler_; }
  void neuGewaehlt() { leer_[0] = leer_[1] = leer_[2] = 0; }           // andere Dienste, andere Kontingente
  // Tauscht den Code aus der Anmeldung bei Google. nullptr = gut
  const char* googleCode(const char* code);
  // Zustand nach außen: kein Fehler (0) oder dieser
  void melde(const char* f) { lage = f ? Lage::Fehler : Lage::Ruhe; if (f && f != fehler_) { size_t i = 0; for (; f[i] && i + 1 < sizeof fehler_; ++i) fehler_[i] = f[i]; fehler_[i] = 0; } }
  volatile Lage lage = Lage::Ruhe;

 private:
  bool scheitere(const char* wer, int status);
  void kopf(char* z, size_t max, const Dienst& d);
  bool space(const Dienst& d, const char* text, const char* datei, char* z, size_t max, bool ton);
  bool haus(const char* frage, char* antwort, size_t max, bool* unverstanden);
  bool modell(const Dienst& d, const char* frage, char* antwort, size_t max);
  int seife(const char* dienst, const char* aktion, const char* innen);
  bool hoereMit(const Dienst& d, const int16_t* t, size_t n, unsigned hz, char* text, size_t max);
  bool sprichMit(const Dienst& d, const char* text, uint8_t* wav, size_t max, size_t* n);
  bool googleHome(const char* frage, char* antwort, size_t max);
  template <class F> bool nacheinander(int teil, const Dienst& erster, F f);
  uint32_t leer_[3] = {};         // bis dahin ist beim ersten Dienst nichts zu holen
  int16_t* ton_ = nullptr;        // Antwort von Google Home
  int status_ = 0;
  char* p_;
  size_t max_;
  char fehler_[160] = "";
  char verlauf_[2][2][300] = {};  // die letzten zwei Fragen mit Antwort
  int vN_ = 0;
  bool geschaltet_ = false;
};
// Nimmt den gerufenen Namen vorn weg: „Nimo, mach das Licht an“ -> „mach das Licht an“. Auch wenn ihn das Gehör falsch schreibt
void ohneNamen(char* satz, const char* name);
size_t wavKopf(uint8_t* z, size_t bytes, unsigned hz);  // 44 Byte, ein Kanal, 16 Bit
