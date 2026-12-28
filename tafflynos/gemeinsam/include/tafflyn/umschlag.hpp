// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Post, die auf der Basis liegt (docs/40): Das Tafflyn zeigt einen Umschlag und liest den ältesten Brief vor, sobald jemand
// da ist. Die Basis fragt über die Fernwartung (nest.hpp) nach und hakt ihn dann ab.
//   post <neu> <nr> <erhalten>  neu: ungelesene Briefe für dieses Tafflyn, nr: der älteste (16 Hex-Stellen, 0 = keiner)
//   erhalten: der Brief, dessen kurze Antwort schon angekommen ist. Fehlt die Angabe, kennt die Basis keine kurzen Antworten
//   postteil <nr> <teil> <teile> :<stück von „Absender\nText“>. Kennt das Tafflyn „postkarte“, dann „Absender\t<id>\t<beilage hex>\nText“
//   Antwort auf beides: „<nr> <nr>“, der Brief, der hier ganz da ist, und der zuletzt vorgelesene. Hat jemand am Tafflyn eine kurze
//   Antwort angetippt, folgt „ <nr> <welche>“, bis die Basis sie hat
// In die andere Richtung (docs/47) holt die Basis ab, was das Tafflyn an ferne Freunde geschrieben hat:
//   fernpost <quittung> <id>:<name>;<id>:<name>…  quittung: Nummer des abgeholten Briefs, mit Minus = nicht zustellbar, 0 = keiner
//   Antwort: „<nr> <an> <text>“, solange ein Brief wartet, sonst „0“. Mit Beilage (Freizeit::beilage) hängt „\n<hex>“ daran
//   postkarte <quittung> <adresse hex>  Adresse dieses Haushalts, „-“ = keine. Kennt ein Tafflyn den Auftrag, versteht es auch Beilagen
//   Antwort: „<nr> <id> <adresse hex> <name>“ von einem Besucher, bis nr quittiert ist, sonst „0“
//   fremd <zum ersten Mal> <heute zuletzt> <nachricht>  von einem anderen MeshCore-Nutzer (docs/40), Antwort: was es zurückschreibt
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "tafflyn/anschrift.hpp"

namespace tafflyn {

class NestDienst;

// Beim Tafflyn. Nicht im Spielstand: Nach einem Neustart bringt die Basis den Brief wieder
constexpr int kKurzantworten = 4;
const char* kurzantwort(int i);                            // 1 bis kKurzantworten, sonst leer

struct Umschlag {
  static constexpr int kTeile = 6;
  int neu = 0;
  uint64_t nr = 0, gelesen = 0;                            // nr: der hier liegt, gelesen: der zuletzt vorgelesene
  std::string von, text;                                   // leer, bis alle Stücke da sind
  uint32_t vonId = 0;                                      // 0 = ein Mensch, oder eine ältere Basis
  std::vector<uint8_t> beilage;                            // was der Brief beibringt
  size_t stelle = 0;                                       // so viele Happen sind vorgelesen
  uint32_t versucht = 0;
  bool kurz = false;                                       // die Basis nimmt kurze Antworten an
  uint64_t kurzNr = 0;                                     // auf diesen Brief hat jemand hier geantwortet
  int kurzWas = 0;

  bool antworte(int was);                                  // auf den zuletzt vorgelesenen Brief. false = geht nicht
  void erhalten(uint64_t brief) { kurz = true; if (brief && brief == kurzNr) kurzNr = 0, kurzWas = 0; }
  void lage(int n, uint64_t aeltester);
  bool stueck(uint64_t brief, int teil, int teile, const std::string& d);  // false = Unsinn
  std::string antwort() const;
  bool wartet() const { return !text.empty() && nr != gelesen; }
  int offen() const { return neu > 0 && nr && nr == gelesen ? neu - 1 : neu; }

 private:
  std::vector<std::string> d_;
};

std::string briefNummer(uint64_t nr);                      // 16 Hex-Stellen
uint64_t briefNummer(const std::string& s);                // 0 = keine

// Bei der Basis: bringt jedem Tafflyn seine Post, eins nach dem anderen
class UmschlagBote {
 public:
  struct Post { int neu = -1; uint64_t nr = 0; std::string von, text; uint32_t vonId = 0; std::vector<uint8_t> beilage{}; };  // neu < 0: Diese Basis hat keine Post
  static constexpr uint32_t kNachsehenMs = 10 * 60000, kPauseMs = 2 * 60000, kStummMs = 6 * 3600000, kDaMs = 180000, kAbholenMs = 20 * 60000, kFremdMs = 60000, kKurzMs = 3600000;
  static constexpr size_t kStueck = 150, kListe = 170;

  struct Geraet { uint32_t id = 0; bool fern = false; uint32_t kontaktVor = UINT32_MAX; };  // wie NestDienst::Geraet
  struct Funk {                                            // der Weg zum Tafflyn
    std::function<std::vector<Geraet>()> geraete;
    std::function<uint16_t(uint32_t wesen, const std::string& auftrag)> frage;  // NestFern::Tun, 0 = geht gerade nicht
  };
  explicit UmschlagBote(Funk f) : d_(std::move(f)) {}
  explicit UmschlagBote(NestDienst& d);                    // umschlag_nest.cpp
  std::function<Post(uint32_t wesen)> fuer;
  std::function<void(uint64_t nr)> gelesen;
  std::function<bool(uint64_t nr, const std::string& text)> kurz;  // am Tafflyn beantwortet, leer = kann diese Basis nicht
  std::function<std::vector<Ferner>()> ferne;              // Tafflyns bei Freunden, leer = kein Postamt offen
  // Brief eines Tafflyns von hier aufgeben. 1 = angenommen, 0 = gerade nicht, später noch einmal, -1 = geht nie
  std::function<int(uint32_t von, uint32_t an, const std::string& text, const std::vector<uint8_t>& beilage)> aufgeben;
  // Brieffreunde: false = hier gibt es keine Post. d lauter 0 = nicht tauschen
  std::function<bool(Postadresse& d)> adresse;
  std::function<void(uint32_t wesen, const Adresse& a)> besuch;  // das Tafflyn bringt die Adresse eines Besuchers mit
  // Nachrichten anderer MeshCore-Nutzer
  struct Fremd { uint32_t nr = 0; bool erst = false, schluss = false; std::string text; };
  std::function<bool(uint32_t wesen, Fremd& f)> fremd;     // false = keine für dieses Tafflyn
  std::function<void(uint32_t nr, uint32_t wesen, const std::string& antwort)> fremdFertig;  // leer = es kann gerade nicht

  void tick(uint32_t ms, bool ruhig);                      // einmal je Sekunde
  struct Stueck { uint32_t wesen = 0; uint16_t nr = 0; bool letztes = true, ok = true; };
  bool stueck(const Stueck& s, const std::vector<uint8_t>& daten, uint32_t ms);  // true = gehörte hierher
  template <class F> bool stueck(const F& s, uint32_t ms) { return stueck(Stueck{s.wesen, s.nr, s.ab + s.n >= s.teile, s.ok}, s.daten, ms); }  // NestDienst::FernStueck
  bool fehler(uint32_t wesen, uint16_t nr, uint32_t ms);
  bool laeuft() const { return auftrag_ != 0; }

 private:
  struct Haus {
    uint32_t wesen = 0, ms = 0, wartenMs = 0;              // seit ms so lange nichts schicken
    int gesagt = -1;
    uint64_t gesagtNr = 0, dort = 0, bringt = 0, gelesen = 0, kurz = 0;
    uint32_t gelesenMs = 0;
    int teil = 0;
    bool neuling = true;
    uint32_t abholMs = 0, runde = 0;
    bool besucht = false;
    int quittung = 0;                                      // dem Tafflyn noch zu sagen
    uint32_t karteMs = 0, karteWarten = 0, karteQuittung = 0, fremdMs = 0;
    bool brieffreund = false;                              // kennt „postkarte“
    int zuletzt = 0;                                       // schon angenommen, falls die Quittung verloren ging
  };
  Haus& haus(uint32_t wesen);
  Funk d_;
  std::vector<Haus> haeuser_;
  uint32_t wer_ = 0;
  uint16_t auftrag_ = 0;
  enum class Was : uint8_t { Lage, Teil, Abholen, Karte, Fremd } was_ = Was::Lage;
  uint32_t fremdNr_ = 0;
  bool frage(uint32_t wesen, Was was, const std::string& s);
  bool tausche(uint32_t wesen, Haus& h, uint32_t ms);
  void getauscht(uint32_t wesen, Haus& h, uint32_t ms);
  bool holeAb(uint32_t wesen, Haus& h, uint32_t ms);
  void abgeholt(uint32_t wesen, Haus& h);
  std::string antwort_;
};

}  // namespace tafflyn
