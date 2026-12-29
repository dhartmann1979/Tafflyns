// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Die Poststelle (docs/40-post.md): bringt versiegelte Päckchen der Hauptbasis über LoRa zum Knoten eines Freundes und
// hebt angekommene auf, bis die Hauptbasis sie sicher hat. Lesen kann sie keins. Verhalten wie das openHop-Plugin.
// Plattformunabhängig (POSIX-Dateien) und ohne eigene Sperre.
#pragma once

#include <deque>

#include "tafflyn/post.hpp"

namespace tafflyn {

class Poststelle {
 public:
  static constexpr size_t kEinMax = 500, kAusMax = 100, kOhneQuittung = 4;
  static constexpr int kVersuche = 3;                      // danach entscheidet die Basis, ob sie es noch einmal will
  static constexpr uint32_t kVerfallMs = 24 * 3600000, kStundeMs = 3600000;
  static constexpr uint32_t kLuftMs = kStundeMs / 10;      // 869,4 bis 869,65 MHz: höchstens 10 % Sendezeit
  static constexpr size_t kFremdMax = 8, kTexteStunde = 60;               // und nicht mehr, als das Netz verträgt

  Poststelle(MeshFunk& f, std::string ordner);             // ordner leer = Lager nur im Arbeitsspeicher. Was dabei verloren geht, fordert die Basis nach
  std::function<bool(const PostNachricht&)> melde;         // an die Basis; false = gerade nicht

  bool beginne();                                          // liest das Lager; false = kein Speicher
  void empfange(const PostNachricht& m, uint32_t ms);      // von der Basis
  void tick(uint32_t ms, bool verbunden);
  bool darfFunken(uint32_t ms) const;                      // Sendezeit übrig?
  void gefunkt(uint32_t luftMs, uint32_t ms);              // jede eigene Aussendung, auch Bestätigungen

  bool fremde() const { return fremde_; }                  // dann soll sich der Knoten im Netz vorstellen
  size_t liegen() const { return ein_.size(); }            // warten auf die Basis
  size_t wartend() const;                                  // warten auf den Funk
  uint32_t empfangen() const { return empfangen_; }
  uint32_t gesendet() const { return gesendet_; }          // angekommene
  uint32_t gescheitert() const { return gescheitert_; }
  uint32_t luftLetzteStunde(uint32_t ms) const;
  uint32_t zeit(uint32_t ms) const { return uhr_ ? uhr_ + (ms - uhrMs_) / 1000 : 0; }  // 0 = unbekannt

 private:
  struct Aus {
    std::string nr;
    uint8_t teil = 0;
    MeshKnoten an{};
    std::vector<uint8_t> d;
    std::string text;                                      // statt d: Antwort an einen anderen MeshCore-Nutzer
    PostStand stand = PostStand::Wartet;
    std::string grund;
    bool gemeldet = false;
    int versuche = 0;
    uint32_t zeit = 0, faellig = 0, seit = 0, ack = 0;
    bool offen() const { return stand == PostStand::Wartet || stand == PostStand::Gesendet; }
  };
  struct Ein { uint32_t lnr = 0; bool gemeldet = false; uint32_t ms = 0; std::vector<uint8_t> d{}; };  // d: nur ohne Ordner
  // Nur im Arbeitsspeicher: Bestätigt wird erst, wenn die Basis gerade da ist
  struct Fremd { PostNachricht m; bool gemeldet = false; uint32_t ms = 0; };
  bool fremdAngekommen(const MeshKnoten& von, const std::string& name, uint32_t zeit, const std::string& text);
  bool angekommen(const MeshKnoten& von, const std::string& text);
  bool lies(uint32_t lnr, PostNachricht& m) const;
  std::string pfad(uint32_t lnr) const;
  void vergiss(uint32_t lnr) const;
  void setze(Aus& a, PostStand s, const char* grund = "");
  void aufgeben(const PostNachricht& m, uint32_t ms);
  void ohneAntwort(uint32_t ms);
  Aus* laufend();
  uint32_t stempel(uint32_t ms);

  MeshFunk& f_;
  std::string ordner_;
  std::vector<Aus> aus_;
  std::deque<Ein> ein_;
  std::deque<Fremd> fremd_;
  std::array<uint32_t, 16> fremdGesehen_{};
  size_t fremdAb_ = 0;
  uint32_t fremdNr_ = 0;
  bool fremde_ = false;
  std::array<uint64_t, 256> gesehen_{};
  size_t gesehenAb_ = 0;
  struct Luft { uint32_t ms, dauer; bool text; };
  std::deque<Luft> luft_;
  uint32_t lnr_ = 0, uhr_ = 0, uhrMs_ = 0, letzteZeit_ = 0, wartenBis_ = 0;
  std::string laufNr_;                                     // wartet auf seine Bestätigung, laufTeil_ 0 = keins
  uint8_t laufTeil_ = 0;
  bool verbunden_ = false;
  uint32_t empfangen_ = 0, gesendet_ = 0, gescheitert_ = 0;
};

}  // namespace tafflyn
