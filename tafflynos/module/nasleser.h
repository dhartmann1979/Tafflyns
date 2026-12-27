// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Geht die Freigabe einer NAS Ordner für Ordner durch und trägt Lieder und Cover ins Verzeichnis ein. Unverändertes wird nicht noch einmal gelesen
#pragma once
#include "sammlung.h"
#include "smb.h"

// Eine Datei auf der NAS, blockweise gelesen
class NasQuelle : public Quelle {
 public:
  explicit NasQuelle(Smb& s) : s_(s) {}
  ~NasQuelle() override { zu(); delete[] p_; }
  bool auf(const char* pfad);     // ab dem Ordner der Musik
  void zu() { s_.schliesse(d_); n_ = 0; }
  size_t lies(uint32_t ab, void* z, size_t n) override;
  bool abgerissen() const { return fehler_; }

 private:
  Smb& s_;
  Smb::Datei d_;
  uint8_t* p_ = nullptr;
  uint32_t ab_ = 0, n_ = 0;
  bool fehler_ = false;
};
int musikart(const char* pfad);   // 0 mp3, 1 m4a, 2 flac, 3 aac, 4 wav, 5 ogg, sonst -1

class NasLeser {
 public:
  typedef void Ruf(void*);
  // db: führt einen Zugriff auf das Verzeichnis aus, auf dem Pi auf dem Stapel von SQLite
  NasLeser(Smb& s, Sammlung& v, void (*db)(Ruf*, void*)) : s_(s), v_(v), db_(db) {}
  bool laufe(const SmbZiel& z, uint16_t port = 445);  // wartet auf das Netz. false: fehler() sagt, warum, das alte Verzeichnis bleibt
  const char* fehler() const { return fehler_; }
  volatile uint32_t gelesen = 0, neu = 0, fassung = 0;
  volatile bool halt = false;     // aufhören, zum Beispiel weil der Zugang geändert wurde

 private:
  struct Liste { char* p = nullptr; size_t n = 0, max = 0; ~Liste() { delete[] p; } bool dazu(const char* t); };
  struct Bild { char name[400] = "", quelle[460] = ""; int rang = 99; uint32_t groesse = 0; };
  template <class F> void db(F f) { db_([](void* q) { (*static_cast<F*>(q))(); }, &f); }
  bool ordner(const char* o);
  bool lied(const char* pfad, uint32_t groesse, uint32_t zeit);
  bool bild(const char* o, const char* name, const char* quelle, uint32_t groesse);
  bool ganz(const char* pfad, uint8_t* z, uint32_t n);
  bool voll(char* z, size_t max, const char* pfad) const;
  Smb& s_;
  Sammlung& v_;
  void (*db_)(Ruf*, void*);
  const char* wurzel_ = "";
  Liste offen_, spaeter_;
  char fehler_[160] = "";
};
