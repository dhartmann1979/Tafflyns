// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Der Fährmann entscheidet, was über die MQTT-Brücke geht und was nicht. Ziel: Lücken schließen, ohne das Funknetz zu belasten.
//  1. Kein Kreis: Was über die Brücke kam, geht nie über sie zurück. Und 15 Minuten lang fährt kein Paket zweimal.
//  2. Funk zuerst: Er merkt sich, wen er auch durch die Luft hört. Dessen Pakete wartet er ab. Kommen sie per Funk an, bleibt die Kopie liegen.
//  3. Einer genügt: Stehen mehrere Brücken in Hörweite, warten sie verschieden lang. Sobald eine gesendet hat, lassen die anderen es.
//  4. Gezielt statt überall: Pakete mit festem Weg fahren nur, wenn die nächste Station an der Brücke steht.
//  5. Sendezeit einteilen: Je voller der Kanal, desto weniger kommt von drüben: 6 % der Zeit, solange es ruhig ist, 1 % bei Gedränge.
//     Wird es knapp, bleiben zuerst Vorstellungen liegen, dann Gruppen, dann Nachrichten. Pakete mit festem Weg fahren zuletzt noch.
//  6. Nahes bleibt nahe: Suchrufe an direkte Nachbarn und Pakete, die schon viele Stationen hinter sich haben, fahren nicht mit.
// Nur Logik, keine Verbindung: pruefen_faehrmann.cpp spielt damit ganze Netze durch.
#pragma once
#include <stddef.h>
#include <stdint.h>

class Faehrmann {
 public:
  struct Zahlen { uint32_t hin, her, luft, doppelt, knapp, fremd; };  // hinüber, herüber, kam schon per Funk, schon gefahren, Sendezeit, nicht für drüben

  void ich(const uint8_t* id4) { for (int i = 0; i < 4; ++i) ich_[i] = id4[i]; }
  void mitglied(const uint8_t* id4, bool da);  // wer an der Brücke steht
  void alleWeg() { mN_ = 0; }
  void gehoert(const uint8_t* d, int n, uint32_t dauerMs, uint32_t ms);                               // Paket aus der Luft
  bool hinueber(const uint8_t* d, int n, uint32_t dauerMs, uint32_t ms);                              // gerade gefunkt: soll es über die Brücke?
  void herueber(const uint8_t* d, int n, const uint8_t* von4, uint32_t dauerMs, uint32_t zufall, uint32_t ms);  // kam über die Brücke
  int naechstes(uint8_t* z, bool funk, uint32_t ms);                                // was jetzt ins Netz darf. 0 = nichts
  const Zahlen& zahlen() const { return z_; }
  float voll() const { return belegt_; }                                            // wie voll der Kanal ist, 0 bis 1, über rund fünf Minuten
  bool hoere(const uint8_t* id4, uint32_t ms) const;                                // höre ich dieses Mitglied auch durch die Luft?

 private:
  static constexpr int kMerken = 1024, kWarten = 24, kMitglieder = 16, kVorst = 64;
  static constexpr uint32_t kGedaechtnis = 15 * 60000, kHoerweite = 6 * 3600000;
  static constexpr int32_t kTopf = 30000;  // ms Sendezeit auf einmal
  enum : uint8_t { Luft = 1, Her = 2, Hin = 4, Gezaehlt = 8 };
  struct Merk { uint8_t h[8]; uint32_t ms, dauer; uint8_t art, von[4]; };
  struct Wart { uint8_t h[8], n, d[255], klasse; uint32_t ab, dauer; };
  struct Mitglied { uint8_t id[4]; uint32_t gehoert; bool jemals; float auchFunk; };
  struct Blick { uint8_t h[8]; uint8_t art, laenge, zahl, groesse; bool direkt; const uint8_t *weg, *inhalt; int m; };
  static bool lies(const uint8_t* d, int n, Blick& b);
  Merk* finde(const uint8_t* h, uint32_t ms);
  Merk* merke(const uint8_t* h, uint32_t ms);
  Mitglied* wer(const uint8_t* id4);
  bool anBruecke(const uint8_t* hash, uint8_t n) const;
  void zaehle(uint32_t ms);
  uint8_t ich_[4] = {};
  Merk g_[kMerken] = {};
  int gN_ = 0, zN_ = 0;
  Wart w_[kWarten] = {};
  Mitglied m_[kMitglieder] = {};
  int mN_ = 0;
  struct { uint8_t id[4]; uint32_t ms; bool da; } vorst_[kVorst] = {};
  int vN_ = 0;
  int32_t topf_ = kTopf;
  uint32_t topfAb_ = 0, luftNeu_ = 0;
  float belegt_ = 0;
  bool topfDa_ = false;
  Zahlen z_ = {};
};
