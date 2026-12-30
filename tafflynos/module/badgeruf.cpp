// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "badgeruf.h"

#include <stdio.h>
#include <string.h>

using namespace tafflyn::badge;
using Lauf = tafflyn::badge::Stand;

static const char kFunk[] = "Bluetooth startet auf der Basis nicht. Starte sie einmal neu.";
static const char kOhneFunk[] = "Diese Basis hat kein eigenes Bluetooth.";
static const char kAbgerissen[] = "Die Verbindung zum Badge ist abgerissen. Ist sein Bildschirm noch an?";
static const char kStumm[] = "Das Badge antwortet nicht. Tippe es an, damit sein Bildschirm angeht.";

// ---------------------------------------------------------------- Leitung zum Funk

void Badgeruf::empfangen(const uint8_t* d, unsigned n) {
  if (!n) return;
  Lage l;
  tafflyn::badge::Fund f;
  if (tafflyn::badge::lies(d, n, l)) {
    l_ = l, lageMs_ = u_.ms();
  } else if (tafflyn::badge::lies(d, n, f)) {
    unsigned i = 0;
    while (i < nf_ && memcmp(f_[i].adresse, f.adresse, 6)) ++i;
    if (i == kFunde) return;
    if (i == nf_) f_[nf_++].art = Art::Fremd;
    memcpy(f_[i].adresse, f.adresse, 6);
    f_[i].typ = f.typ, f_[i].rssi = f.rssi, f_[i].ms = u_.ms();
    if (f.art != Art::Fremd) f_[i].art = f.art;
  } else if (d[0] == uint8_t(tafflyn::badge::Art::Quittung)) {
    raus_.quittung(d, n, u_.ms());
  } else if (rein_.nimm(d, n)) {
    uint8_t q[4];
    u_.sende(q, unsigned(rein_.quittung(q)));
  }
}
void Badgeruf::wunschSenden() {
  uint8_t z[16];
  u_.sende(z, unsigned(baue(z, w_)));
  wunschMs_ = u_.ms();
}
void Badgeruf::wunsch(Was was, const Fund* f, Dienst d) {
  ++w_.lauf, w_.was = was, w_.dienst = d;
  if (f) memcpy(w_.adresse, f->adresse, 6), w_.typ = f->typ; else memset(w_.adresse, 0, 6);
  raus_.neu(w_.lauf), rein_.neu(w_.lauf), halb_ = 0;
  l_ = Lage();
  l_.lauf = uint8_t(w_.lauf - 1);
  lageMs_ = u_.ms();
  wunschSenden();
}
void Badgeruf::takt() {
  const uint32_t t = u_.ms();
  if (t - wunschMs_ >= 1000) wunschSenden();
  size_t l;
  while (const uint8_t* d = raus_.nochmal(t, l)) u_.sende(d, unsigned(l));
}
void Badgeruf::ruhe() {
  if (w_.was == Was::Aus) return;
  wunsch(Was::Aus, nullptr, Dienst::Update);
  u_.schlaf(20);
  wunschSenden();                                           // falls einer verloren geht. Sonst merkt sie es nach 10 s selbst
}

bool Badgeruf::sende(const uint8_t* d, unsigned n) {
  // Volle Bluetooth-Pakete: Ein Stück ist ein Vielfaches davon
  const unsigned je = l_.stueck * (kStueck / l_.stueck);
  for (unsigned i = 0; i < n;) {
    const uint32_t ab = u_.ms();
    while (!raus_.platz()) {
      if (!verbunden() || u_.ms() - ab > 10000 || u_.ms() - lageMs_ > 10000) return false;
      takt();
      u_.schlaf(2);
    }
    if (!verbunden()) return false;
    const unsigned k = n - i < je ? n - i : je;
    size_t l = 0;
    const uint8_t* p = raus_.lege(d + i, k, u_.ms(), l);
    u_.sende(p, unsigned(l));
    i += k;
  }
  takt();
  return true;
}
int Badgeruf::lies(uint8_t* z, unsigned max, unsigned ms) {
  for (const uint32_t ab = u_.ms();;) {
    size_t n;
    if (const uint8_t* d = rein_.vorn(n)) {
      const unsigned k = n - halb_ < max ? unsigned(n) - halb_ : max;
      memcpy(z, d + halb_, k);
      if ((halb_ += k) == n) {
        uint8_t q[4];
        halb_ = 0, rein_.weiter();
        u_.sende(q, unsigned(rein_.quittung(q)));
      }
      return int(k);
    }
    if (!verbunden() || u_.ms() - lageMs_ > 10000) return -1;
    if (u_.ms() - ab >= ms) return 0;
    takt();
    u_.schlaf(5);
  }
}
void Badgeruf::bisGetrennt(unsigned ms) {
  for (const uint32_t ab = u_.ms(); verbunden() && u_.ms() - ab < ms; u_.schlaf(50)) takt();
}

// ---------------------------------------------------------------- Suchen und Verbinden

const char* Badgeruf::suche(unsigned sekunden, const uint8_t* bis) {
  if (!u_.funkDa()) return kOhneFunk;
  nf_ = 0;
  wunsch(Was::Suchen, nullptr, Dienst::Update);
  uint32_t um = 0, sucht = 0;                               // Der Funkchip braucht beim ersten Mal selbst ein paar Sekunden
  for (const uint32_t ab = u_.ms(); um < sucht + sekunden * 1000 && um < 25000; u_.schlaf(50), um = u_.ms() - ab) {
    takt();
    if (l_.lauf != w_.lauf || l_.stand == Lauf::Aus) sucht = um;
    if (l_.lauf == w_.lauf && l_.stand == Lauf::Gescheitert) return ruhe(), kFunk;
    if (um > 6000 && l_.lauf != w_.lauf) return ruhe(), kFunk;
    unsigned i = 0;
    while (bis && i < nf_ && memcmp(f_[i].adresse, bis, 6)) ++i;
    if (bis && i < nf_) break;
  }
  // Das stärkste zuerst
  for (unsigned i = 1; i < nf_; ++i)
    for (unsigned k = i; k && f_[k].rssi > f_[k - 1].rssi; --k) { const Fund t = f_[k]; f_[k] = f_[k - 1], f_[k - 1] = t; }
  return "";
}
const char* Badgeruf::oeffne(const Fund& f, Dienst d) {
  if (!u_.funkDa()) return kOhneFunk;
  wunsch(Was::Verbinden, &f, d);
  for (const uint32_t ab = u_.ms(); u_.ms() - ab < 90000; u_.schlaf(20)) {
    takt();
    if (l_.lauf != w_.lauf) {
      if (u_.ms() - ab > 8000) return kFunk;
      continue;
    }
    if (l_.stand == Lauf::Verbunden) return "";
    if (l_.stand == Lauf::Getrennt) return kAbgerissen;
    if (l_.stand == Lauf::Gescheitert)
      switch (l_.grund) {
        case Grund::Funk: return kFunk;
        case Grund::FalscherDienst: return "Dieses Gerät ist kein passendes Badge.";
        case Grund::Kopplung: return "Das Badge lässt die Basis nicht heran. Schalte es aus und wieder ein.";
        default: return "Die Verbindung zum Badge kam nicht zustande. Tippe es an, damit sein Bildschirm angeht, und leg es näher an die Basis.";
      }
    if (u_.ms() - lageMs_ > 10000) return kFunk;
  }
  return "Die Verbindung zum Badge kam nicht zustande.";
}

// ---------------------------------------------------------------- Aufspielen

Badgeupdate::Ergebnis Badgeruf::durchgang(const Fund& f, const uint8_t* datei, unsigned n, bool zweiter, bool& da) {
  const char* t = oeffne(f, Dienst::Update);
  da = !*t;
  if (!da) return snprintf(text_, sizeof text_, "%s", t), l_.grund == Grund::FalscherDienst ? Badgeupdate::Abgelehnt : Badgeupdate::Gestoert;
  Badgeupdate b(*this);
  uint8_t z[16];
  u_.zufall(z, sizeof z);
  Badgeupdate::Ergebnis e = Badgeupdate::Gestoert;
  if (!b.anmelden(z)) {
    if (b.abgelehnt()) e = Badgeupdate::Abgelehnt;
  } else {
    const bool lader = b.istLader();
    if (zweiter && !lader) return snprintf(text_, sizeof text_, "Das Badge ist mit seiner alten Firmware neu gestartet. Versuch es noch einmal."), Badgeupdate::Abgelehnt;
    schritt_ = lader ? 2 : 1;
    e = lader ? b.beende(datei, n) : b.beginne(datei, n);
  }
  snprintf(text_, sizeof text_, "%s", b.fehler());
  return e;
}
const char* Badgeruf::spiele(const Fund& ziel, const uint8_t* datei, unsigned n) {
  const Fund erst = ziel;                                   // ziel liegt vielleicht in f_
  bool da;
  schritt_ = prozent_ = 0;
  Badgeupdate::Ergebnis e = durchgang(erst, datei, n, false, da);
  if (e == Badgeupdate::Fertig) return "";
  if (e == Badgeupdate::Abgelehnt || (schritt_ < 2 && e != Badgeupdate::Lader)) return text_;
  for (int mal = 0; mal < 4; ++mal) {                       // Der Lader meldet sich unter dieser oder der nächsten Adresse
    schritt_ = 2, prozent_ = 0;
    for (const uint32_t ab = u_.ms(); u_.ms() - ab < 4000; u_.schlaf(50)) takt();
    nf_ = 0;
    wunsch(Was::Suchen, &erst, Dienst::Update);
    const Fund* l = nullptr;
    for (const uint32_t ab = u_.ms(); !l && u_.ms() - ab < 40000; u_.schlaf(50)) {
      takt();
      for (unsigned i = 0; i < nf_ && !l; ++i) if (gemeint(f_[i].adresse, erst.adresse)) l = f_ + i;
      // Warten mehrere Badges auf ihren Rest, zuerst das richtige. Ein Lader unter anderer Adresse zählt erst nach einer Weile
      for (unsigned i = 0; i < nf_ && !l && u_.ms() - ab > 15000; ++i) if (f_[i].art == Art::Lader) l = f_ + i;
    }
    if (!l) { snprintf(text_, sizeof text_, "Ich finde das Badge nicht wieder."); continue; }
    const Fund lader = *l;
    e = durchgang(lader, datei, n, true, da);
    if (e == Badgeupdate::Fertig) return "";
    if (e == Badgeupdate::Abgelehnt) return text_;
  }
  const size_t k = strlen(text_);
  snprintf(text_ + k, sizeof text_ - k, " Es wartet jetzt auf den Rest der Firmware. Leg es dicht an die Basis, such es neu und spiel noch einmal auf.");
  return text_;
}

// ---------------------------------------------------------------- Unsere Firmware

const char* Badgeruf::verbinde(const Fund& f) { const Fund k = f; return oeffne(k, Dienst::Tafflyn); }

int Badgeruf::frage(const uint8_t* p, unsigned n, uint8_t* z, unsigned max, int male) {
  for (int mal = 0; mal < male; ++mal) {
    if (!sende(p, n)) return -1;
    for (const uint32_t ab = u_.ms(); u_.ms() - ab < 1500;) {
      const int k = lies(z, max, 1500 - (u_.ms() - ab));
      if (k < 0) return -1;
      if (k > 1 && z[0] == p[0]) return k;
    }
  }
  return 0;
}
const char* Badgeruf::stelle(uint32_t t, int viertel) {
  const uint8_t p[7] = {'u', 1, uint8_t(t), uint8_t(t >> 8), uint8_t(t >> 16), uint8_t(t >> 24), uint8_t(viertel + 128)};
  uint8_t a[kMeldung];
  const int k = frage(p, 7, a, sizeof a, 3);
  return k > 0 ? "" : k ? kAbgerissen : kStumm;
}
static void einstellungen(Badgeruf::Stand& s, const uint8_t* a, int k) {
  if (k != 10 || a[1] != 1) return;
  s.einstellbar = true;
  s.anzeige = a[2], s.hell = a[3], s.ton = a[4], s.akku = a[5], s.laedt = a[6];
  memcpy(s.fassung, a + 7, 3);
  for (int i = 0; i < 3; ++i) if (s.fassung[i] < '.' || s.fassung[i] > '9' || s.fassung[i] == '/') s.fassung[i] = '0';  // geht ins JSON
  s.fassung[3] = 0;
}
const char* Badgeruf::lies(Stand& s) {
  static const uint8_t e[2] = {'e', 1}, wie[2] = {'s', 1};
  uint8_t a[kMeldung];
  memset(&s, 0, sizeof s);
  int k = frage(e, 2, a, sizeof a, 2);
  if (k < 0) return kAbgerissen;
  einstellungen(s, a, k);
  if (s.einstellbar && strcmp(s.fassung, "4.3") >= 0) {
    static const uint8_t neu[2] = {'e', 2};
    if ((k = frage(neu, 2, a, sizeof a, 2)) < 0) return kAbgerissen;
    if (k == 7 && a[1] == 2) s.fein = true, s.anzeige = a[2], s.hell = a[3], s.ton = a[4], s.dimm = a[5], s.bt = a[6];
  }
  if (!s.einstellbar || strcmp(s.fassung, "2.6") < 0) return "";
  k = frage(wie, 2, a, sizeof a, 2);
  if (k <= 0) return k ? kAbgerissen : kStumm;
  if (k < 38 || a[1] != 1 || k - 2 > int(kStandMax) || ((a[2] & 1) && k != 38 + a[37])) return "Das Badge hat unverständlich geantwortet.";
  s.lesbar = true;
  memcpy(s.s, a + 2, s.sn = unsigned(k) - 2);
  return "";
}
const char* Badgeruf::stelleEin(const Stand& s) {
  const uint8_t p[7] = {'e', uint8_t(s.fein ? 2 : 1), s.anzeige, s.hell, s.ton, s.dimm, s.bt};
  uint8_t a[kMeldung];
  const int k = frage(p, s.fein ? 7 : 5, a, sizeof a, 2);
  return k > 0 ? "" : k ? kAbgerissen : kStumm;
}
// Bleibt eine Antwort aus, ist das kein Fehler für den Menschen: Beim nächsten Mal kommt alles noch einmal. Nur ein Abriss zählt
const char* Badgeruf::erzaehle(const Infos& i, const Stand& s) {
  uint8_t p[16 + sizeof(Gast::name) + kBild], a[kMeldung];
  if (!s.einstellbar || strcmp(s.fassung, "4.0") < 0) return "";
  if (i.himmelDa) {
    p[0] = 'h', p[1] = 1, p[2] = 255;                       // 255: Den Schalter „Hintergrund“ lässt die Basis in Ruhe
    memcpy(p + 3, i.himmel, kHimmel);
    if (frage(p, 3 + kHimmel, a, sizeof a, 2) < 0) return kAbgerissen;
  }
  if (strcmp(s.fassung, "4.5") < 0) return "";              // davor löschte „m“ die Tafflyns aus der App
  // Bis zum nächsten Nachsehen und etwas darüber zeigt das Badge, dass eine Basis da ist
  size_t n = strnlen(i.name, sizeof i.name - 1);
  p[0] = 'b', p[1] = 1, p[2] = i.art, p[3] = uint8_t((s.laedt ? kSchauKabel : kSchauAllein) / 60 + 3), p[4] = uint8_t(n);
  memcpy(p + 5, i.name, n);
  if (frage(p, unsigned(5 + n), a, sizeof a, 2) < 0) return kAbgerissen;
  // m, Fassung 2 (ersetzt nur die der Basis), Platz, wie viele, Basis, schläft, sechs Bedürfnisse und Gesundheit (255 = unbekannt), Minuten her, Name, Aussehen
  const unsigned alle = i.gaeste < kGaeste ? i.gaeste : kGaeste;
  for (unsigned k = 0; k < (alle ? alle : 1); ++k) {
    p[0] = 'm', p[1] = 2, p[2] = uint8_t(k), p[3] = uint8_t(alle);
    unsigned l = 4;
    if (alle) {
      const Gast& g = i.gast[k];
      const char* name = *g.name ? g.name : "Tafflyn";
      n = strnlen(name, sizeof g.name - 1);
      const unsigned bild = g.n < kBild ? g.n : kBild;
      p[4] = 1, p[5] = g.schlaeft, memset(p + 6, 255, 7), p[13] = p[14] = 0, p[15] = uint8_t(n);
      memcpy(p + 16, name, n), memcpy(p + 16 + n, g.bild, bild);
      l = unsigned(16 + n + bild);
    }
    if (frage(p, l, a, sizeof a, 2) < 0) return kAbgerissen;
  }
  return "";
}
const char* Badgeruf::tu(uint8_t art, uint8_t wert, bool* ging) {
  if (!auftrag_) u_.zufall(&auftrag_, 1);                   // sonst hielte das Badge nach unserem Neustart den ersten für den letzten
  if (!++auftrag_) ++auftrag_;
  const uint8_t p[5] = {'p', 1, auftrag_, art, wert};
  uint8_t a[kMeldung];
  const int k = frage(p, 5, a, sizeof a, 3);
  if (k <= 0) return k ? kAbgerissen : kStumm;
  *ging = k == 4 && a[2] == auftrag_ && a[3];
  return "";
}
const char* Badgeruf::strom(bool neustart, bool* ging) {
  const uint8_t p[2] = {'a', uint8_t(neustart ? 2 : 1)};
  uint8_t a[kMeldung];
  const int k = frage(p, 2, a, sizeof a, 2);
  if (k <= 0) return k ? kAbgerissen : kStumm;
  *ging = a[1] == p[1];                                     // 0 = am Ladekabel bleibt es nicht aus
  return "";
}
