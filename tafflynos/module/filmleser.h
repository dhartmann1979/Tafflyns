// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Geht den Filmordner einer NAS durch und schreibt das Programm fürs Kino: Filme, Serien und eigene Videos mit Plakaten und nfo-Angaben, die daneben liegen.
// Unverändertes wird nicht noch einmal gelesen
#pragma once
#include "filmliste.h"
#include "smb.h"

// Ein Film auf der NAS, blockweise gelesen, auch über 4 GB
class SmbRolle : public Filmrolle {
 public:
  explicit SmbRolle(Smb& s) : s_(s) {}
  ~SmbRolle() override { zu(); delete[] p_; }
  bool auf(const char* pfad);  // ab der Freigabe
  void zu() { s_.schliesse(d_); n_ = 0; }
  size_t lies(uint64_t ab, void* z, size_t n) override;
  bool abgerissen() const { return fehler_; }

 private:
  Smb& s_;
  Smb::Datei d_;
  uint8_t* p_ = nullptr;
  uint64_t ab_ = 0;
  uint32_t n_ = 0;
  bool fehler_ = false;
};

class FilmLeser {
 public:
  typedef void Ruf(void*);
  // db: führt einen Zugriff auf das Programm aus, auf dem Pi auf dem Stapel von SQLite
  FilmLeser(Smb& s, Filmliste& v, void (*db)(Ruf*, void*)) : s_(s), v_(v), db_(db) {}
  bool laufe(const SmbZiel& z, uint16_t port = 445);  // wartet auf das Netz. false: fehler() sagt, warum, das alte Programm bleibt
  const char* fehler() const { return fehler_; }
  volatile uint32_t gelesen = 0, neu = 0, fassung = 0;
  volatile bool halt = false;  // aufhören, zum Beispiel weil der Zugang geändert wurde

 private:
  // Namen eines Ordners hintereinander, davor je 12 Byte Größe und Zeit
  struct Liste { char* p = nullptr; size_t n = 0, max = 0; ~Liste() { delete[] p; } bool dazu(const char* t, uint64_t groesse = 0, uint32_t zeit = 0); };
  struct Stueck { const char* name = nullptr; uint64_t groesse = 0; uint32_t zeit = 0; };
  static bool naechstes(const Liste& l, size_t* ab, Stueck* s);
  static Stueck neben(const Liste& l, const char* stamm, size_t n, const char* const* enden);
  template <class F> void db(F f) { db_([](void* q) { (*static_cast<F*>(q))(); }, &f); }
  bool ordner(const char* o, const char* oben);  // oben: Plakat des Ordners darüber, für Staffeln
  bool film(const char* o, const Stueck& f, bool allein, const char* plakat);
  bool ganz(const char* pfad, uint8_t* z, uint32_t n);
  bool voll(char* z, size_t max, const char* pfad) const;
  uint32_t hole(const char* quelle, uint32_t groesse);
  Smb& s_;
  Filmliste& v_;
  void (*db_)(Ruf*, void*);
  const char* wurzel_ = "";
  Liste offen_, filme_, bei_, unter_;
  char fehler_[160] = "";
};
