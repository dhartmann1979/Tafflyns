// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Die Post auf der Hauptbasis (docs/40-post.md): Freunde, Briefe, Versiegeln, Teilen, Quittungen. Der Funk dazwischen
// (Poststelle oder openHop) sieht nur Zufallsbytes. Plattformunabhängig und ohne eigene Sperre.
#pragma once

#include <functional>

#include "tafflyn/funkfreunde.hpp"
#include "tafflyn/post.hpp"
#include "tafflyn/serial.hpp"
#include "tafflyn/siegel.hpp"

namespace tafflyn {

constexpr size_t kPostText = 480;
constexpr const char* kFreundCode = "TF1";                 // Karte zum Austauschen: nichts Geheimes
constexpr const char* kPostwegCode = "TP1";                // Koppeln ohne ESP-NOW: enthält den Schlüssel
constexpr const char* kFunkPost = "TP1:";

// Der Code, mit dem sich ein openHop-Plugin koppelt. Die Prüfsumme geht hier nur über ID und Schlüssel
std::string postwegCode(uint32_t modul, const std::array<uint8_t, 32>& k);

struct PostFreund {
  std::array<uint8_t, 32> pub{};                           // die andere Hauptbasis
  Siegelschluessel k{};                                    // gehört nur diesen beiden
  MeshKnoten knoten{};                                     // ihre Poststelle
  std::string name;                                        // selbst vergeben, höchstens 24 Byte
  std::vector<PostTafflyn> tafflyns;                       // wer dort wohnt, kommt von drüben
  bool gemeldet = false;                                   // von drüben kam schon etwas, das sich öffnen ließ
  uint8_t kann = 0;                                        // Bit 0: versteht Briefe mit Beilage. Sagt der Haushalt drüben
  uint32_t id() const { return static_cast<uint32_t>(pub[0]) << 24 | static_cast<uint32_t>(pub[1]) << 16 | static_cast<uint32_t>(pub[2]) << 8 | pub[3]; }
  uint32_t pruefzahl() const;                              // sechs Ziffern, auf beiden Basen gleich
};

struct PostBrief {
  enum class Lage : uint8_t { Wartet, Unterwegs, Zugestellt, Gescheitert, Neu, Gelesen, Count };
  uint64_t nr = 0;
  uint32_t freund = 0;                                     // PostFreund::id
  uint32_t von = 0, an = 0, zeit = 0;                      // Tafflyns; 0 = der Mensch, 0 = alle dort
  Lage lage = Lage::Wartet;
  std::string text;
  std::vector<uint8_t> beilage{};                          // was ein Tafflyn dem anderen beibringt (Freizeit::beilage)
  bool eigen() const { return lage < Lage::Neu; }
};
const char* postLageText(PostBrief::Lage l);

// Ein Haushalt, dessen Adresse ein Tafflyn von einem Besuch mitgebracht hat. Freund wird er erst, wenn ein Mensch zustimmt
struct PostAnfrage {
  std::array<uint8_t, 32> pub{};
  MeshKnoten knoten{};
  std::vector<PostTafflyn> tafflyns;                       // wen man dort schon kennt
  std::string durch;                                       // welches Tafflyn von hier ihn getroffen hat
  uint32_t id() const { return static_cast<uint32_t>(pub[0]) << 24 | static_cast<uint32_t>(pub[1]) << 16 | static_cast<uint32_t>(pub[2]) << 8 | pub[3]; }
};

class Postamt {
 public:
  static constexpr size_t kAnfragenMax = 8, kAbgelehntMax = 16, kBeilageMax = 96;
  static constexpr int kSelbstAmTag = 8;                   // Briefe, die Tafflyns von hier zusammen in 24 Stunden schreiben
  static constexpr uint32_t kWechselS = 4 * 3600, kAufhebenS = 3 * 86400;        // was Tafflyns einander schrieben, wenn es eng wird
  static constexpr size_t kBriefeMax = 60, kBytesMax = 16 * 1024, kHalbMax = 8;
  static constexpr uint32_t kTageMax = 7;                  // danach gilt ein Brief als gescheitert

  std::function<bool(const PostNachricht&)> sende;         // an den Postweg; false = gerade nicht
  std::function<bool(const std::vector<uint8_t>&)> speichere;  // erst wenn es sicher liegt, true
  std::function<void(uint8_t* d, size_t n)> zufall;
  std::function<uint32_t()> uhr;                           // Unix-Zeit, 0 = unbekannt
  std::function<void()> geaendert;                         // Anzeige auffrischen

  bool laden(const std::vector<uint8_t>& d);               // false = unlesbar, dann beginnt es leer
  void einrichten();                                       // eigenen Schlüssel würfeln, wenn es noch keinen gibt
  bool eingerichtet() const { return geheim_ != std::array<uint8_t, 32>{}; }

  void postweg(bool da, const MeshKnoten& knoten);         // knoten nur Nullen = der Funk ist noch nicht bereit
  bool postwegDa() const { return da_; }
  bool postwegBereit() const { return da_ && knoten_ != MeshKnoten{}; }
  void freundeNochmal() { freundeNeu_ = true; }            // dem Postweg noch einmal sagen, was er wissen muss
  void tafflyns(const std::vector<PostTafflyn>& t);        // wer hier wohnt; Freunde erfahren es

  std::string karte() const;                               // eigener Freundschaftscode, leer ohne Postweg
  const char* freundDazu(const std::string& code, const std::string& name, uint32_t& id);  // nullptr = gut, sonst der Grund
  bool freundWeg(uint32_t id);                             // samt seinen Briefen
  const std::vector<PostFreund>& freunde() const { return freunde_; }
  const PostFreund* freund(uint32_t id) const;

  // Brieffreunde (docs/47)
  bool adressenTauschen() const { return tauschen_; }
  void adressenTauschen(bool an);
  std::vector<uint8_t> adresse() const;                    // Schlüssel und Knoten wie in karte(), leer = kein Postweg
  void besuch(const std::vector<uint8_t>& adresse, const PostTafflyn& wer, const std::string& durch);
  const std::vector<PostAnfrage>& anfragen() const { return anfragen_; }
  const char* anfrageJa(uint32_t id, const std::string& name);  // name leer = „Zuhause von …“
  bool anfrageNein(uint32_t id);                           // und nie wieder fragen, außer jemand gibt den Code ein
  // Ein Tafflyn von hier schreibt. 1 = angenommen, 0 = später noch einmal, -1 = geht nie
  int aufgeben(uint32_t von, uint32_t an, const std::string& text, const std::vector<uint8_t>& beilage, uint32_t ms);

  Funkfreunde funkfreunde;                                 // andere MeshCore-Nutzer
  void funkfreundeAn(bool an);
  void gemerkt() { schmutzig(); }                          // an funkfreunde hat sich etwas geändert

  const char* schreibe(uint32_t freund, uint32_t von, uint32_t an, const std::string& text, uint32_t ms, const std::vector<uint8_t>& beilage = {});
  const std::vector<PostBrief>& briefe() const { return briefe_; }  // ältester zuerst
  bool gelesen(uint64_t nr);
  bool ungelesen(uint64_t nr);                             // doch noch einmal als neu zeigen
  bool nochmal(uint64_t nr, uint32_t ms);                  // einen gescheiterten
  bool loesche(uint64_t nr);
  size_t ungelesen() const;
  // Was dieses Tafflyn als Nächstes lesen soll, nullptr = nichts. Alle paar Stunden ein anderer der ungelesenen: So lernt es auch dann
  // aus allen, wenn lange niemand zum Vorlesen da ist
  const PostBrief* dran(uint32_t wesen, int& wieviele) const;
  bool voll() const;                                       // dann bleibt neue Post beim Postweg liegen
  const std::string& meldung() const { return meldung_; }  // warum der Postweg zuletzt nicht weiterkam, leer = alles gut

  void empfange(const PostNachricht& m, uint32_t ms);
  void tick(uint32_t ms);

 private:
  enum class Art : uint8_t { Brief = 1, BriefMit = 2, Quittung = 0x80, Haushalt = 0x81 };
  struct Sendung {                                         // was versiegelt unterwegs ist
    uint64_t nr = 0;
    uint32_t freund = 0;
    Art art = Art::Brief;
    std::vector<uint8_t> d;
    uint8_t versuch = 0, stufe = 0;                        // versuch: verändert das Päckchen, sonst hielte der Postweg es für doppelt
    uint8_t offen = 0;                                     // Bits: diese Teile müssen noch zum Postweg
    uint8_t da = 0;                                        // Bits: bis zum Knoten des Freundes gekommen
    uint32_t faellig = 0;                                  // nächstes Nachfassen
    int teile() const { return static_cast<int>((d.size() + kNutz - 1) / kNutz); }
  };
  struct Halb {                                            // noch nicht vollständig angekommen
    uint64_t nr = 0;
    uint32_t freund = 0, zeit = 0, ms = 0;
    uint8_t anzahl = 0, da = 0, gefragt = 0;
    std::vector<uint8_t> d;
    size_t letzter = 0;                                    // Länge des letzten Teils
  };
  static constexpr size_t kNutz = kPostPaket - kPostKopf;
  static constexpr size_t kKlarKopf = 14;                  // Fassung, Art, von, an, Zeit
  static constexpr size_t kGesehen = 64;

  std::vector<uint8_t> packen() const;
  void ladenAnhang(Reader& r);
  const char* aufnehmen(PostFreund f, const std::string& name);
  void schickeBrief(const PostFreund& f, const PostBrief& b, uint32_t ms);
  size_t bytes() const;
  uint64_t neueNr();
  void verschicke(const PostFreund& f, Art art, uint32_t von, uint32_t an, uint32_t zeit, const uint8_t* text, size_t n, uint64_t nr, uint32_t ms);
  void quittiere(const PostFreund& f, uint64_t nr, uint8_t fehlt, uint32_t ms);
  void stand(const PostNachricht& m, uint32_t ms);
  bool angekommen(PostFreund& f, uint64_t nr, const std::vector<uint8_t>& klar, uint32_t ms);  // false = kein Platz
  void paeckchen(const PostNachricht& m, uint32_t ms);
  void fertig(uint64_t nr, PostBrief::Lage l);
  void haushalt(uint32_t ms);
  PostFreund* finde(uint32_t id);
  PostBrief* brief(uint64_t nr);
  void schmutzig() { schmutz_ = true; }
  std::vector<uint8_t> dazu(const std::array<uint8_t, 32>& absender, uint64_t nr) const;

  std::array<uint8_t, 32> geheim_{}, pub_{};
  MeshKnoten knoten_{};
  bool da_ = false, freundeNeu_ = false, schmutz_ = false, haushaltNeu_ = false;
  uint32_t letzteZeit_ = 0, gespeichertMs_ = 0, freundeMs_ = 0, haushaltMs_ = 0;
  std::string meldung_;
  std::vector<PostFreund> freunde_;
  std::vector<PostBrief> briefe_;
  std::vector<Sendung> sendungen_;
  std::vector<Halb> halbe_;
  std::vector<uint64_t> gesehen_;                          // zuletzt vollständig angekommene
  std::vector<uint32_t> quittungen_;                       // lnr, erst nach dem Speichern abzuhaken
  std::vector<PostTafflyn> hier_;
  bool tauschen_ = true;
  std::vector<PostAnfrage> anfragen_;
  std::vector<std::array<uint8_t, 32>> abgelehnt_;
};

}  // namespace tafflyn
