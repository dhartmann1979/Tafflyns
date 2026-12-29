// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Andere MeshCore-Nutzer, die den Tafflyns schreiben (docs/40-post.md): Wer schreibt, wer antwortet und wie oft. Ab Werk aus.
// Die Antwort selbst denkt sich das Tafflyn aus. Nachrichten liegen nur im Arbeitsspeicher.
#pragma once

#include "tafflyn/post.hpp"
#include "tafflyn/serial.hpp"

namespace tafflyn {

struct PostTafflyn { uint32_t id = 0; std::string name; };

class Funkfreunde {
 public:
  static constexpr size_t kBekannteMax = 16, kNachrichtenMax = 10, kText = 160;
  static constexpr int kJeTag = 4, kAlleAmTag = 20;        // Antworten: hält die Sendezeit klein und beendet Gespräche mit Automaten
  static constexpr uint32_t kPauseS = 60, kAndereS = 1800, kVerfallS = 86400, kSpaeterMs = 5 * 60000;

  struct Bekannter {
    MeshKnoten id{};
    std::string name;                                      // wie er sich im Netz nennt
    bool gesperrt = false;
    uint8_t heute = 0;                                     // Antworten am Tag „tag“
    uint32_t tag = 0, zuletzt = 0;                         // Unix-Tag und Zeit der letzten Antwort
    uint32_t wesen = 0;                                    // wer ihm zuletzt geantwortet hat
  };
  struct Nachricht {
    enum class Lage : uint8_t { Wartet, Geschrieben, Unterwegs, Angekommen, Gescheitert, Stumm, Count } lage = Lage::Wartet;
    uint32_t nr = 0, lnr = 0, zeit = 0;
    MeshKnoten von{};
    std::string text, antwort, wer;                        // wer: Name des Tafflyns, das antwortet
    uint32_t wesen = 0;                                    // 0 = egal
    bool genannt = false;                                  // „Bolli: …“
    size_t ab = 0;                                         // dort beginnt die Nachricht nach der Anrede
    uint32_t versuchtMs = 0;
  };
  struct Frage { uint32_t nr = 0; bool erst = false, schluss = false; std::string text; };

  bool an = false;

  void kommt(const PostNachricht& m, const std::vector<PostTafflyn>& hier, uint32_t zeit);
  bool fuer(uint32_t wesen, uint32_t zeit, uint32_t ms, Frage& f);  // die nächste für dieses Tafflyn
  bool geantwortet(uint32_t nr, uint32_t wesen, const std::string& name, const std::string& text, uint32_t zeit, uint32_t ms);  // text leer = gerade nicht
  bool naechste(PostNachricht& m);                         // was zum Postweg soll
  void unterwegs(const std::string& nr);
  bool stand(const PostNachricht& m);                      // false = gehört nicht hierher

  const std::vector<Nachricht>& nachrichten() const { return n_; }  // älteste zuerst
  const std::vector<Bekannter>& bekannte() const { return b_; }
  const Bekannter* bekannter(const MeshKnoten& id) const;
  std::vector<MeshKnoten> zuhoeren() const;                // kennt der Postweg nach einem Neustart sonst nicht mehr
  bool sperre(const MeshKnoten& id, bool ja);
  bool loesche(uint32_t nr);                               // 0 = alle

  void packen(Writer& w) const;
  void laden(Reader& r);

 private:
  Nachricht* finde(uint32_t nr);
  std::vector<Bekannter> b_;
  std::vector<Nachricht> n_;
  uint32_t zaehler_ = 0;
};
const char* funkLageText(Funkfreunde::Nachricht::Lage l);

}  // namespace tafflyn
