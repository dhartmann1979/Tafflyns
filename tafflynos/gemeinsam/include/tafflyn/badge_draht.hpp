// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Zwischen Gespräch (pi/module/badgeruf.cpp) und Funk zum runden Badge (docs/67-tafflyns-badge.md): in TafflynOS module/badgefunk.cpp, in
// TafflynOS Mini firmware/funkbruecke/main/badge.cpp, bis 0.5.63 über die Funkbrücke. Der Funk reicht nur Bytes durch. Ohne Standardbibliothek und ohne Systemaufrufe, darum am PC prüfbar.
//
//   Wunsch (Basis -> Brücke, jede Sekunde): was die Brücke tun soll. Bleibt er aus, schaltet sie Bluetooth wieder ab
//   Lage (Brücke -> Basis, jede Sekunde und bei jeder Änderung), Fund (Brücke -> Basis, ein Badge in der Nähe)
//   Stueck und Quittung in beide Richtungen: UDP verliert und vertauscht, das Badge braucht jedes Byte der Reihe nach
#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace tafflyn::badge {

enum class Art : uint8_t { Wunsch = 1, Lage, Fund, Stueck, Quittung };
enum class Was : uint8_t { Aus, Suchen, Verbinden };
enum class Dienst : uint8_t { Update, Tafflyn };                 // ae00 (Hersteller), aa00 (unsere Firmware)
enum class Stand : uint8_t { Aus, Sucht, Verbindet, Verbunden, Getrennt, Gescheitert };
enum class Grund : uint8_t { Keiner, Funk, KeineVerbindung, FalscherDienst, Kopplung };  // Funk: Bluetooth der Brücke startet nicht
enum class Badge : uint8_t { Fremd, Original, Tafflyn, Lader };

constexpr size_t kStueck = 1000;                                 // Nutzlast eines Stücks von der Basis
constexpr size_t kMeldung = 244;                                 // und vom Badge
constexpr unsigned kFenster = 8;
constexpr uint32_t kNochmalMs = 400;

struct Wunsch {
  uint8_t lauf = 0;                                              // mit jedem neuen Wunsch eins weiter. Stücke tragen ihn auch, so kommt nichts von vorher durcheinander
  Was was = Was::Aus;
  uint8_t adresse[6] = {}, typ = 0;                              // wie man sie liest, AA zuerst. Beim Suchen: meldet auch diese und die nächste, wer immer es ist
  Dienst dienst = Dienst::Update;
};
struct Lage { uint8_t lauf = 0; Stand stand = Stand::Aus; Grund grund = Grund::Keiner; uint8_t stueck = 20; };  // stueck: so viel passt in ein Bluetooth-Paket
struct Fund { uint8_t adresse[6] = {}, typ = 0; int8_t rssi = 0; Badge art = Badge::Fremd; };

inline size_t baue(uint8_t* z, const Wunsch& w) {
  z[0] = uint8_t(Art::Wunsch), z[1] = w.lauf, z[2] = uint8_t(w.was), z[9] = w.typ, z[10] = uint8_t(w.dienst);
  memcpy(z + 3, w.adresse, 6);
  return 11;
}
inline bool lies(const uint8_t* p, size_t n, Wunsch& w) {
  if (n != 11 || p[0] != uint8_t(Art::Wunsch) || p[2] > 2 || p[10] > 1) return false;
  w.lauf = p[1], w.was = Was(p[2]), w.typ = p[9], w.dienst = Dienst(p[10]);
  memcpy(w.adresse, p + 3, 6);
  return true;
}
inline size_t baue(uint8_t* z, const Lage& l) {
  z[0] = uint8_t(Art::Lage), z[1] = l.lauf, z[2] = uint8_t(l.stand), z[3] = uint8_t(l.grund), z[4] = l.stueck;
  return 5;
}
inline bool lies(const uint8_t* p, size_t n, Lage& l) {
  if (n != 5 || p[0] != uint8_t(Art::Lage) || p[2] > 5) return false;
  l.lauf = p[1], l.stand = Stand(p[2]), l.grund = Grund(p[3]), l.stueck = p[4] < 20 ? 20 : p[4];
  return true;
}
inline size_t baue(uint8_t* z, const Fund& f) {
  z[0] = uint8_t(Art::Fund), z[7] = f.typ, z[8] = uint8_t(f.rssi), z[9] = uint8_t(f.art);
  memcpy(z + 1, f.adresse, 6);
  return 10;
}
inline bool lies(const uint8_t* p, size_t n, Fund& f) {
  if (n != 10 || p[0] != uint8_t(Art::Fund) || p[9] > 3) return false;
  memcpy(f.adresse, p + 1, 6);
  f.typ = p[7], f.rssi = int8_t(p[8]), f.art = Badge(p[9]);
  return true;
}

// Der Lader meldet sich meist unter der nächsten Adresse
inline bool gemeint(const uint8_t a[6], const uint8_t adresse[6]) {
  return !memcmp(a, adresse, 5) && (a[5] == adresse[5] || a[5] == uint8_t(adresse[5] + 1));
}

// Unsere Firmware heißt „Tafflyn-3FC6“, hinten die letzten zwei Bytes ihrer Bluetooth-Adresse. Bis 4.1 nur „Tafflyn“, bis 29.12.2026
// „EC-BADGE“. In der Ankündigung selbst steht weiter „Tafflyn“, der ganze Name in der Antwort auf die Suche
inline bool unserName(const uint8_t* t, size_t l) {
  if (l == 8 && !memcmp(t, "EC-BADGE", 8)) return true;
  if ((l != 7 && l != 12) || memcmp(t, "Tafflyn-", l < 8 ? l : 8)) return false;
  for (size_t i = 8; i < l; ++i) if (!((t[i] >= '0' && t[i] <= '9') || (t[i] >= 'A' && t[i] <= 'F'))) return false;
  return true;
}
// Was für ein Badge ruft da? d: Felder einer Bluetooth-Ankündigung.
// Der Lader trägt „JLOTA“ rückwärts in den Herstellerdaten
inline Badge erkenne(const uint8_t* d, size_t n) {
  Badge b = Badge::Fremd;
  for (size_t i = 0; i + 1 < n && d[i] && i + 1 + d[i] <= n; i += 1 + d[i]) {
    const uint8_t typ = d[i + 1];
    const uint8_t* t = d + i + 2;
    size_t l = d[i] - 1u;
    if (typ == 0xFF) for (size_t k = 0; k + 5 <= l; ++k) if (!memcmp(t + k, "ATOLJ", 5)) return Badge::Lader;
    if (typ != 8 && typ != 9) continue;
    while (l && !t[l - 1]) --l;
    if (unserName(t, l)) b = Badge::Tafflyn;
    else if ((l >= 4 && !memcmp(t, "BG02", 4)) || (l >= 5 && !memcmp(t, "LJ733", 5))) b = Badge::Original;
  }
  return b;
}

// ---------------------------------------------------------------- Stücke: Fenster, Quittung über alles bis dahin, sonst von vorn

constexpr size_t kStueckKopf = 4;                                // Art, Lauf, Nummer (u16)

// Absender. MAX: größte Nutzlast
template <size_t MAX> class Sender {
 public:
  void neu(uint8_t lauf) { lauf_ = lauf, erst_ = naechste_ = 0, wieder_ = false; }
  bool platz() const { return uint16_t(naechste_ - erst_) < kFenster; }
  bool leer() const { return naechste_ == erst_; }
  // Legt ein Stück ab und liefert das Paket zum Senden
  const uint8_t* lege(const uint8_t* d, size_t n, uint32_t ms, size_t& l) {
    if (!platz() || !n || n > MAX) return nullptr;
    Platz& p = p_[naechste_ % kFenster];
    p.d[0] = uint8_t(Art::Stueck), p.d[1] = lauf_, p.d[2] = uint8_t(naechste_), p.d[3] = uint8_t(naechste_ >> 8);
    memcpy(p.d + kStueckKopf, d, n);
    if (leer()) ms_ = ms;
    p.n = l = kStueckKopf + n;
    ++naechste_;
    return p.d;
  }
  // true: kam an einer Stelle an, an der noch etwas aussteht
  bool quittung(const uint8_t* p, size_t n, uint32_t ms) {
    if (n != 4 || p[0] != uint8_t(Art::Quittung) || p[1] != lauf_) return false;
    const uint16_t bis = uint16_t(p[2] | p[3] << 8);
    if (uint16_t(bis - erst_) > uint16_t(naechste_ - erst_) || bis == erst_) return false;
    erst_ = bis, ms_ = ms, wieder_ = false;
    return true;
  }
  // Immer wieder rufen, bis nichts mehr kommt: was nach Ablauf der Zeit noch einmal hinaus muss
  const uint8_t* nochmal(uint32_t ms, size_t& l) {
    if (leer()) return nullptr;
    if (!wieder_) {
      if (ms - ms_ < kNochmalMs) return nullptr;
      wieder_ = true, stelle_ = erst_;
    }
    if (stelle_ == naechste_) return wieder_ = false, ms_ = ms, nullptr;
    const Platz& p = p_[stelle_++ % kFenster];
    return l = p.n, p.d;
  }

 private:
  struct Platz { size_t n; uint8_t d[kStueckKopf + MAX]; } p_[kFenster];
  uint8_t lauf_ = 0;
  uint16_t erst_ = 0, naechste_ = 0, stelle_ = 0;
  uint32_t ms_ = 0;
  bool wieder_ = false;
};

// Empfänger: hebt auf, bis abgeholt ist. Erst das quittiert, so läuft er nie über
template <size_t MAX> class Empfaenger {
 public:
  void neu(uint8_t lauf) { lauf_ = lauf, erst_ = 0; for (auto& p : p_) p.n = 0; }
  // true: war schon abgeholt. Dann gleich noch einmal quittung() senden, die letzte ging verloren
  bool nimm(const uint8_t* p, size_t n) {
    if (n <= kStueckKopf || n > kStueckKopf + MAX || p[0] != uint8_t(Art::Stueck) || p[1] != lauf_) return false;
    const uint16_t nr = uint16_t(p[2] | p[3] << 8);
    if (uint16_t(nr - erst_) >= kFenster) return uint16_t(erst_ - nr) <= kFenster;
    Platz& z = p_[nr % kFenster];
    if (!z.n) memcpy(z.d, p + kStueckKopf, n - kStueckKopf), z.n = n - kStueckKopf;
    return false;
  }
  const uint8_t* vorn(size_t& n) const { const Platz& p = p_[erst_ % kFenster]; return p.n ? n = p.n, p.d : nullptr; }
  void weiter() { p_[erst_++ % kFenster].n = 0; }                 // abgeholt
  size_t quittung(uint8_t z[4]) const {
    z[0] = uint8_t(Art::Quittung), z[1] = lauf_, z[2] = uint8_t(erst_), z[3] = uint8_t(erst_ >> 8);
    return 4;
  }

 private:
  struct Platz { size_t n = 0; uint8_t d[MAX]; } p_[kFenster];
  uint8_t lauf_ = 0;
  uint16_t erst_ = 0;
};

}  // namespace tafflyn::badge
