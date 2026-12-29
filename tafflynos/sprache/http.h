// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// HTTP-Aufrufe und JSON lesen, für die Sprache. Die Aufrufe warten, darum immer aus einer eigenen Aufgabe
#pragma once
#include "mqttnetz.h"

namespace plattform {
void warte(uint32_t ms);  // andere Aufgaben laufen weiter
unsigned long ms();
}  // namespace plattform

// Zeigt in einen JSON-Text hinein, ohne ihn zu kopieren
class Json {
 public:
  Json() {}
  explicit Json(const char* t) : p_(t) { leer(); }
  explicit operator bool() const { return p_ != nullptr; }
  Json operator[](const char* name) const;  // Feld eines Objekts
  Json operator[](int i) const;             // Stelle einer Liste
  Json erstes() const;                      // erster Eintrag eines Objekts, dann weiter() und name()
  Json weiter() const;
  bool name(char* z, size_t max) const;
  bool text(char* z, size_t max) const;     // Text ohne Anführungszeichen, als UTF-8. false: kein Text oder gekürzt
  int zahl(int sonst = 0) const;
  bool ist(const char* t) const;
  size_t roh(char* z, size_t max) const;    // der Wert, wie er dasteht. 0 = passt nicht
  char art() const { return p_ ? *p_ : 0; }

 private:
  void leer();
  static const char* ueber(const char* p);
  const char* p_ = nullptr;
  const char* n_ = nullptr;  // Name im Objekt
};
// Hängt Text als JSON-Zeichenkette an, mit Anführungszeichen
size_t jsonText(char* z, size_t n, size_t max, const char* t);

class Http {
 public:
  explicit Http(Netzleitung& n) : netz_(n), tls_(n) {}
  struct Teil { const void* d; size_t n; };
  // url: http:// oder https://. kopf: weitere Zeilen, jede mit \r\n. Gibt den Status zurück, 0 = keine Verbindung oder Antwort zu groß.
  // Die Antwort endet mit einem Nullbyte. strom: aufhören, sobald ein Ereignis „complete“ oder „error“ samt Daten da ist (Server-Sent Events)
  int ruf(const char* art, const char* url, const char* kopf, const Teil* t, int teile, char* z, size_t max, size_t* n, uint32_t frist = 30000, bool strom = false, char* ziel = nullptr, size_t zmax = 0);  // ziel: bekommt die Adresse einer Weiterleitung
  int hole(const char* url, const char* kopf, char* z, size_t max, size_t* n, uint32_t frist = 30000, bool strom = false) { return ruf("GET", url, kopf, nullptr, 0, z, max, n, frist, strom); }
  int sende(const char* url, const char* kopf, const char* text, char* z, size_t max, uint32_t frist = 30000);

  volatile size_t laenge = 0;  // so viel kommt mit der laufenden Antwort, 0 = unbekannt. *n wächst dabei mit

 private:
  Netzleitung& netz_;
  Tls tls_;
};
