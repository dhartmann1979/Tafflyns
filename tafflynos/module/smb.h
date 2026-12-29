// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Liest Dateien von einer NAS: SMB 2.0.2 bis 3.0.2 mit NTLMv2 und Unterschrift. Kann nur lesen, Schreiben gibt es hier nicht.
// Kann die NAS nichts davon, geht es mit SMB 1 weiter, auch dort mit NTLMv2, mit NTLMv1 nur auf Wunsch (SmbZiel::cifs). Verschlüsselte Freigaben gehen nicht. Alle Aufrufe warten auf das Netz, eine Verbindung gehört immer nur einer Aufgabe
#pragma once
#include "../sprache/http.h"

struct SmbZiel {
  char host[64] = "", freigabe[80] = "", ordner[200] = "", nutzer[64] = "", passwort[64] = "";
  bool cifs = false;  // darf die alte Anmeldung NTLMv1 benutzen, wenn die NAS nichts Besseres annimmt
  // ordner: in der Freigabe, mit „/“ getrennt, oder leer
  bool lies(const char* pfad);  // „//192.168.178.20/musik/alben“, auch mit „\“ oder „smb://“
};

class Smb {
 public:
  enum class Lage : uint8_t { Gut, Netz, Anmeldung, Freigabe, Verboten, Alt, Geheim, Weg, Kaputt, Uralt, Klartext };  // Weg: Datei oder Ordner gibt es nicht
  static constexpr uint32_t kStueck = 65536;
  explicit Smb(Netzleitung& n) : netz_(n) {}
  ~Smb() { trenne(); delete[] p_; }
  bool verbinde(const SmbZiel& z, uint16_t port = 445);
  void trenne();
  bool da() { return netz_.verbunden() && baum_; }
  Lage lage() const { return lage_; }
  bool alt() const { return alt_; }  // Die letzte gelungene Verbindung lief über SMB 1
  static const char* text(Lage l);
  void meldung(char* z, size_t max) const;  // text(lage()), bei abgelehnter Anmeldung mit dem Code der NAS

  struct Datei { uint8_t id[16]; uint64_t groesse = 0; bool offen = false; };
  bool oeffne(const char* pfad, Datei* d, bool ordner = false);  // pfad ab der Freigabe, UTF-8
  int lies(Datei& d, uint64_t ab, void* z, uint32_t n);          // -1 = Fehler, 0 = Ende
  void schliesse(Datei& d);

  struct Eintrag { char name[400]; uint64_t groesse, zeit; bool ordner; };
  // Ein Ordner Stück für Stück. Dazwischen dürfen Dateien gelesen werden
  class Liste {
   public:
    explicit Liste(Smb& s) : s_(s) {}
    ~Liste() { if (sucht_) s_.sucheZu(nummer_); s_.schliesse(d_); delete[] p_; }
    bool oeffne(const char* pfad) { return s_.eins_ ? suche(pfad) : s_.oeffne(pfad, &d_, true); }
    bool naechster(Eintrag* e);  // false: Ende, oder s.lage() ist nicht Gut
   private:
    friend class Smb;
    bool suche(const char* pfad);  // SMB 1: der nächste Schwung nach p_, nullptr = dieselbe Suche weiter
    Smb& s_;
    Datei d_;
    uint8_t* p_ = nullptr;
    uint32_t n_ = 0, ab_ = 0;
    uint32_t zuletzt_ = 0, zahl_ = 0, spur_ = 0;  // SMB 1: letzter Eintrag, wie viele noch kommen, Prüfzahl seines Namens
    uint16_t nummer_ = 0;
    bool erstes_ = true, ende_ = false, sucht_ = false;
  };

 private:
  friend class Liste;
  static constexpr uint32_t kPlatz = kStueck + 1024, kSenden = 2600;
  uint8_t* anfang(uint16_t befehl, uint32_t laenge);             // Platz für den Inhalt, genullt
  bool ruf(uint32_t laenge, uint32_t* status, uint32_t frist = 15000);  // schickt ab und wartet auf die Antwort in p_
  bool tausche(uint32_t n, uint32_t* status, uint32_t frist);    // dasselbe mit der ganzen Länge samt Kopf
  bool empfange(uint32_t* status, uint32_t ab, uint32_t frist);
  bool weg(Lage l) { trenne(); return scheitere(l); }
  bool genau(uint8_t* z, uint32_t n, uint32_t ab, uint32_t frist);
  bool anmelden(const SmbZiel& z);
  void unterschreibe(uint8_t* m, uint32_t n);
  bool zwei(const SmbZiel& z, uint16_t port, bool* stumm);  // stumm: nimmt an, sagt aber nichts
  // SMB 1. Die Stelle für Daten zählt ab dem Kopf
  enum class Art : uint8_t { Brief, Neu, Alt };  // NTLMv2 in NTLMSSP, NTLMv2 blank, NTLMv1
  bool eins(const SmbZiel& z, uint16_t port, Art art);
  bool einsReihum(const SmbZiel& z, uint16_t port);
  bool anmelden1(const SmbZiel& z, const uint8_t* aufgabe, uint32_t marke, uint8_t modus, Art art);
  uint8_t* anfang1(uint8_t befehl, uint8_t worte);            // Platz für die Worte
  bool ruf1(uint32_t ende, uint32_t* status, uint8_t worte = 0, uint32_t frist = 15000);  // worte: so viele braucht eine gute Antwort
  int lies1(const Datei& d, uint64_t ab, uint8_t* z, uint32_t n);
  void sucheZu(uint16_t nummer);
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
  bool eins_ = false, alt_ = false;
  uint8_t antwort_[52];  // SMB 1 ohne NTLMSSP: gehört mit zum Schlüssel
  uint32_t antwortLen_ = 0, faehig_ = 0;
  uint64_t ersteNr_ = 0;  // SMB 1 zählt die Unterschriften ab der Anmeldung
  uint16_t zeichen_ = 0;  // Flags2
  Lage lage_ = Lage::Gut;
  uint32_t abgelehnt_ = 0;
  bool mit1_ = false;  // der letzte Versuch ging mit SMB 1
};
