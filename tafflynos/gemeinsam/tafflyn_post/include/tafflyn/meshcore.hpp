// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Ein Endgerät im MeshCore-Netz (github.com/meshcore-dev/MeshCore, MIT): schickt Textnachrichten an Kontakte, bestätigt
// eigene und merkt sich Wege. Es leitet nichts für andere weiter. MeshCore verschlüsselt schwach (AES-128-ECB, 2 Byte
// Prüfwert), darum reisen Briefe darin noch einmal versiegelt (postamt.hpp).
// Eigene Umsetzung ohne Funktreiber und ohne Uhr, damit sie sich am PC gegen das echte MeshCore prüfen lässt.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace tafflyn {

using MeshKnoten = std::array<uint8_t, 32>;                // öffentlicher Schlüssel, die Adresse im Netz
constexpr size_t kMeshPaket = 255, kMeshText = 160;

struct LoraEinstellung {
  uint32_t hz = 869618000;
  uint32_t bandbreite = 62500;
  uint8_t sf = 8, cr = 8;                                  // cr: 5 bis 8 für 4/5 bis 4/8
  int8_t dbm = 22;
};
uint16_t loraVorspann(uint8_t sf);
uint32_t loraLuftzeitMs(const LoraEinstellung& e, size_t bytes);

struct MeshPaket {
  uint8_t kopf = 0, wegLaenge = 0;                         // wegLaenge: obere 2 Bit Größe je Eintrag − 1, unten Anzahl
  std::vector<uint8_t> weg, inhalt;
  bool lies(const uint8_t* d, size_t n);
  std::vector<uint8_t> schreib() const;
  uint8_t art() const { return (kopf >> 2) & 15; }
  bool flut() const { return (kopf & 3) < 2; }
};

class MeshFunk {
 public:
  struct Kontakt {
    MeshKnoten id{};
    std::array<uint8_t, 32> geheim{};
    bool wegBekannt = false;
    uint8_t wegLaenge = 0;
    std::vector<uint8_t> weg;
  };
  struct Rahmen { std::vector<uint8_t> d; uint32_t ab = 0; uint8_t rang = 0; };

  explicit MeshFunk(const std::array<uint8_t, 32>& saat);  // die Saat ist der geheime Schlüssel
  static bool saatGut(const std::array<uint8_t, 32>& saat);  // MeshCore hält zwei Anfangsbytes frei
  const MeshKnoten& ich() const { return ich_; }

  std::function<void(uint8_t* d, size_t n)> zufall;
  std::function<bool(const MeshKnoten& von, const std::string& text)> text;  // false = nicht angenommen, dann ohne Bestätigung
  std::function<void(uint32_t ack)> bestaetigt;            // ein vorher gesendeter Text ist angekommen

  void kontakte(const std::vector<MeshKnoten>& k);         // nur ihnen wird zugehört, bekannte Wege bleiben
  const std::vector<Kontakt>& kontakte() const { return kontakte_; }
  // Andere Nutzer, die sich im Netz vorstellen: Ohne ihren Schlüssel lässt sich keine Nachricht von ihnen lesen
  static constexpr size_t kFremdeMax = 32;
  std::function<bool(const MeshKnoten& von, const std::string& name, uint32_t zeit, const std::string& text)> fremd;  // wie text
  void fremde(bool an, const std::vector<MeshKnoten>& bekannte);
  bool kennt(const MeshKnoten& id) { return finde(id) != nullptr; }
  void vergissWeg(const MeshKnoten& an);

  // Legt einen Text in den Ausgang. warteMs: so lange ab dem Senden auf die Bestätigung warten. false = kein Kontakt, zu lang
  bool sende(const MeshKnoten& an, uint32_t zeit, uint8_t versuch, const std::string& text, uint32_t ms, uint32_t& ack, uint32_t& warteMs);
  void vorstellen(const std::string& name, uint32_t zeit, uint32_t ms, bool weit);  // damit andere uns als Kontakt aufnehmen können

  void empfange(const uint8_t* d, size_t n, uint32_t ms);
  bool naechster(uint32_t ms, std::vector<uint8_t>& d);    // was jetzt in die Luft soll
  size_t wartend() const { return ausgang_.size(); }
  LoraEinstellung lora;                                    // nur für die Wartezeiten

 private:
  struct Fremder : Kontakt { std::string name; uint32_t ms = 0; bool gerechnet = false; };
  Kontakt* finde(const MeshKnoten& id);
  Fremder* merke(const MeshKnoten& id, uint32_t ms);
  bool bereit(Fremder& f);                                 // Schlüsseltausch erst, wenn er gebraucht wird
  bool lies(Kontakt& k, const MeshPaket& p, uint32_t ms, const Fremder* f);
  bool gesehen(const MeshPaket& p);
  std::vector<uint8_t> packe(const Kontakt& k, const std::vector<uint8_t>& klar) const;
  void hinaus(MeshPaket&& p, uint32_t ab, uint8_t rang);
  void anKontakt(MeshPaket&& p, const Kontakt& k, uint32_t ab, uint8_t rang);
  void wegZurueck(const Kontakt& k, const MeshPaket& p, uint8_t zusatzArt, const std::vector<uint8_t>& zusatz, uint32_t ab, bool direkt);
  void inhaltFuerMich(Kontakt& k, const MeshPaket& p, std::vector<uint8_t>& klar, uint32_t ms, const Fremder* f);

  std::array<uint8_t, 64> geheim_{};
  MeshKnoten ich_{};
  std::vector<Kontakt> kontakte_;
  std::vector<Fremder> fremde_;
  bool fremdeAn_ = false;
  std::vector<Rahmen> ausgang_;
  std::array<uint64_t, 128> gesehen_{};
  size_t gesehenAb_ = 0;
};

}  // namespace tafflyn
