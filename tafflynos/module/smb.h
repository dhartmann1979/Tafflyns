// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Liest Dateien von einer NAS: SMB 2.0.2 bis 3.0.2 mit NTLMv2 und Unterschrift. Kann nur lesen, Schreiben gibt es hier nicht.
// Verschlüsselte Freigaben und SMB 1 gehen nicht. Alle Aufrufe warten auf das Netz, eine Verbindung gehört immer nur einer Aufgabe
#pragma once
#include "../sprache/http.h"

struct SmbZiel {
  char host[64] = "", freigabe[80] = "", ordner[200] = "", nutzer[64] = "", passwort[64] = "";  // ordner: in der Freigabe, mit „/“ getrennt, oder leer
  bool lies(const char* pfad);  // „//192.168.178.20/musik/alben“, auch mit „\“ oder „smb://“
};

class Smb {
 public:
  enum class Lage : uint8_t { Gut, Netz, Anmeldung, Freigabe, Verboten, Alt, Geheim, Weg, Kaputt };  // Weg: Datei oder Ordner gibt es nicht
  static constexpr uint32_t kStueck = 65536;
  explicit Smb(Netzleitung& n) : netz_(n) {}
  ~Smb() { trenne(); delete[] p_; }
  bool verbinde(const SmbZiel& z, uint16_t port = 445);
  void trenne();
  bool da() { return netz_.verbunden() && baum_; }
  Lage lage() const { return lage_; }
  static const char* text(Lage l);

  struct Datei { uint8_t id[16]; uint64_t groesse = 0; bool offen = false; };
  bool oeffne(const char* pfad, Datei* d, bool ordner = false);  // pfad ab der Freigabe, UTF-8
  int lies(Datei& d, uint64_t ab, void* z, uint32_t n);          // -1 = Fehler, 0 = Ende
  void schliesse(Datei& d);

  struct Eintrag { char name[400]; uint64_t groesse, zeit; bool ordner; };
  // Ein Ordner Stück für Stück. Dazwischen dürfen Dateien gelesen werden
  class Liste {
   public:
    explicit Liste(Smb& s) : s_(s) {}
    ~Liste() { s_.schliesse(d_); delete[] p_; }
    bool oeffne(const char* pfad) { return s_.oeffne(pfad, &d_, true); }
    bool naechster(Eintrag* e);  // false: Ende, oder s.lage() ist nicht Gut
   private:
    Smb& s_;
    Datei d_;
    uint8_t* p_ = nullptr;
    uint32_t n_ = 0, ab_ = 0;
    bool erstes_ = true, ende_ = false;
  };

 private:
  friend class Liste;
  static constexpr uint32_t kPlatz = kStueck + 1024, kSenden = 2600;
  uint8_t* anfang(uint16_t befehl, uint32_t laenge);             // Platz für den Inhalt, genullt
  bool ruf(uint32_t laenge, uint32_t* status, uint32_t frist = 15000);  // schickt ab und wartet auf die Antwort in p_
  bool genau(uint8_t* z, uint32_t n, uint32_t ab, uint32_t frist);
  bool anmelden(const SmbZiel& z);
  void unterschreibe(uint8_t* m, uint32_t n);
  bool scheitere(Lage l) { lage_ = l; return false; }
  Netzleitung& netz_;
  uint8_t s_[kSenden];
  uint8_t* p_ = nullptr;  // letzte Antwort ab dem Kopf
  uint32_t n_ = 0;
  uint16_t dialekt_ = 0, befehl_ = 0;
  uint32_t baum_ = 0, lesen_ = 0;
  uint64_t nr_ = 0, sitzung_ = 0;
  uint8_t schluessel_[16];
  bool signiert_ = false;
  Lage lage_ = Lage::Gut;
};
