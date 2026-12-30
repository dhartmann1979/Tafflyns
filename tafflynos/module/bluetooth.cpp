// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "bluetooth.h"

#include <stdio.h>
#include <string.h>

namespace {
constexpr uint16_t kAtt = 4, kSignal = 5, kSmp = 6;
constexpr uint8_t kNichtGefunden = 0x0A;
uint16_t wort(const uint8_t* p) { return uint16_t(p[0] | p[1] << 8); }
void setze(uint8_t* p, unsigned w) { p[0] = uint8_t(w), p[1] = uint8_t(w >> 8); }
void dreh(uint8_t* z, const uint8_t* p) { for (int i = 0; i < 6; ++i) z[i] = p[5 - i]; }

// Zweite Hälfte der Versionsantwort, wie im Linux-Treiber btbcm.c. Nur Chips, die auf unseren Rechnern sitzen
const struct { uint16_t nr; const char* name; } kChips[] = {
  {0x2209, "BCM43430A1"}, {0x410c, "BCM43430B0"}, {0x6119, "BCM4345C0"}, {0x6606, "BCM4345C5"}, {0x2122, "BCM4343A0"}, {0x2310, "BCM4343A2"},
};
}  // namespace

// ---------------------------------------------------------------- Leitung und Befehle

void Bluetooth::takt() {
  for (;;) {
    const unsigned k = u_.lies(ein_ + nEin_, unsigned(sizeof ein_) - nEin_);
    if (k) nEin_ += k, gehoert_ += k, einMs_ = u_.ms();
    else if (nEin_ && u_.ms() - einMs_ > 300) nEin_ = 0;    // halbes Paket: Bytes verloren, neu ansetzen
    unsigned i = 0;
    while (i < nEin_) {
      const uint8_t* p = ein_ + i;
      const unsigned da = nEin_ - i;
      if (p[0] != 4 && p[0] != 2) { ++i; continue; }
      const unsigned kopf = p[0] == 4 ? 3 : 5;
      if (da < kopf) break;
      const unsigned n = p[0] == 4 ? p[2] : wort(p + 3);
      if (kopf + n > sizeof ein_) { ++i; continue; }
      if (da < kopf + n) break;
      if (p[0] == 4) ereignis(p + 1, n + 2); else daten(p + 1, n + 4);
      i += kopf + n;
    }
    memmove(ein_, ein_ + i, nEin_ -= i);
    if (!k) break;
  }
  if (neueWerteDa_ && !op_ && !werteOffen_ && verbunden()) {
    uint8_t p[14] = {};
    setze(p, griff_), memcpy(p + 2, neueWerte_, 8);
    neueWerteDa_ = false;
    werteOffen_ = sendeBefehl(0x2013, p, sizeof p);
  }
}
bool Bluetooth::sendeBefehl(uint16_t op, const uint8_t* p, unsigned n) {
  uint8_t z[4 + 255];
  if (n > 255) return false;
  z[0] = 1, setze(z + 1, op), z[3] = uint8_t(n);
  if (n) memcpy(z + 4, p, n);
  return u_.schreibe(z, 4 + n);
}
int Bluetooth::befehl(uint16_t op, const uint8_t* p, unsigned n, unsigned ms) {
  // Der Chip nimmt nur einen Befehl auf einmal. Den für die neuen Werte schickt takt(), ohne zu warten
  for (const uint32_t ab = u_.ms(); werteOffen_ && u_.ms() - ab < 1000; u_.schlaf(1)) takt();
  werteOffen_ = false;
  op_ = letzter_ = op, status_ = letzterStatus_ = -1, nAntwort_ = 0;
  if (!sendeBefehl(op, p, n)) return op_ = 0, -1;
  // Hält eine andere Aufgabe alles auf, ist die Zeit um, ohne dass wir nachgesehen haben. Darum zählen auch die Blicke
  const uint32_t ab = u_.ms();
  for (unsigned blicke = 0; takt(), status_ < 0 && (blicke < 20 || u_.ms() - ab < ms); ++blicke) {
    if (nebenbei) nebenbei();
    u_.schlaf(1);
  }
  op_ = 0;
  return letzterStatus_ = status_;
}

// Der Chip quittiert zuerst und startet dann neu. Was ihn dabei erreicht, verschluckt er halb und bleibt danach stumm.
// Linux wartet darum 100 ms
bool Bluetooth::zuruecksetzen() {
  for (int mal = 0; mal < 2; ++mal) {
    const bool gut = !befehl(0x0C03, nullptr, 0, 1500);
    u_.schlaf(150);
    if (gut) return true;
  }
  return false;
}
bool Bluetooth::start() {
  if (laeuft_) return true;
  // Art 3 kommt ohne Zurücksetzen und ohne Nachtrag aus und bleibt bei 115200 Baud
  const unsigned zuletzt = art_;
  for (int mal = 0; mal < (u_.tempo() ? 4 : 1); ++mal) {    // kein Tempo: keine serielle Leitung, dort gibt es nichts zu wechseln
    art_ = (zuletzt + unsigned(mal)) & 3;
    if (versuche(art_ == 3)) {
      if (u_.befund) u_.befund("");
      return laeuft_ = true;
    }
    char t[48];
    if (letzterStatus_ < 0) snprintf(t, sizeof t, "%d%c: %04X stumm, %u Byte", mal + 1, 'a' + int(art_), letzter_, gehoert_);
    else snprintf(t, sizeof t, "%d%c: %04X Fehler %02X, %u Byte", mal + 1, 'a' + int(art_), letzter_, unsigned(letzterStatus_), gehoert_);
    if (u_.befund) u_.befund(t);
    aus();
  }
  art_ = zuletzt;
  return false;
}
bool Bluetooth::versuche(bool nackt) {
  nEin_ = gehoert_ = 0, sucht_ = zusatz_ = false, chip_[0] = 0, letzter_ = 0, letzterStatus_ = -1;
  getrennt();
  if (!u_.strom(true, art_)) return false;
  if ((!nackt && !zuruecksetzen()) || befehl(0x1001) < 0) return false;
  if (!status_ && nAntwort_ >= 8 && (wort(antwort_ + 4) == 0x000F || wort(antwort_ + 4) == 0x0131))  // Broadcom, Cypress
    for (const auto& c : kChips) if (c.nr == wort(antwort_ + 6)) strcpy(chip_, c.name);
  if (*chip_ && !nackt && !ladeZusatz()) return false;
  if (const unsigned baud = *chip_ && !nackt ? u_.tempo() : 0) {
    const uint8_t p[6] = {0, 0, uint8_t(baud), uint8_t(baud >> 8), uint8_t(baud >> 16), uint8_t(baud >> 24)};
    if (!befehl(0xFC18, p, 6)) {
      u_.stelleTempo(baud);
      u_.schlaf(20);
      if (befehl(0x1001) && befehl(0x1001)) return false;
    }
  }
  static const uint8_t maske[8] = {0xFF, 0xFF, 0xFB, 0xFF, 0x07, 0xF8, 0xBF, 0x3D}, leMaske[8] = {0x07}, leAn[2] = {1, 0};
  if (befehl(0x0C01, maske, 8) || befehl(0x2001, leMaske, 8)) return false;
  befehl(0x0C6D, leAn, 2);                                  // reine LE-Chips kennen das nicht
  if (befehl(0x2002) || nAntwort_ < 3) return false;
  aclLaenge_ = wort(antwort_), aclZahl_ = antwort_[2];
  if (!aclLaenge_ || !aclZahl_) {                           // LE und Klassisch teilen sich die Puffer
    if (befehl(0x1005) || nAntwort_ < 5) return false;
    aclLaenge_ = wort(antwort_), aclZahl_ = wort(antwort_ + 3);
  }
  if (aclLaenge_ < 27 || !aclZahl_) return false;
  const uint8_t lang[4] = {251, 0, 0x48, 0x08};             // ab Bluetooth 4.2, sonst eben kurze Pakete
  befehl(0x2024, lang, 4);
  u_.zufall(eigene_, 6);
  eigene_[5] |= 0xC0;                                       // feste Zufallsadresse
  if (befehl(0x2005, eigene_, 6)) return false;
  return true;
}
bool Bluetooth::ladeZusatz() {
  const uint8_t* d = nullptr;
  const unsigned n = u_.zusatz(chip_, d);
  if (!n) return true;                                      // ohne geht es vielleicht auch
  if (befehl(0xFC2E)) return false;
  u_.schlaf(50);
  for (unsigned i = 0; i < n;) {
    if (n - i < 3 || n - i < 3u + d[i + 2]) return false;
    if (befehl(wort(d + i), d + i + 3, d[i + 2])) return false;
    i += 3u + d[i + 2];
  }
  u_.schlaf(250);                                           // startet neu, wieder mit 115200 Baud
  nEin_ = 0;
  while (u_.lies(ein_, sizeof ein_)) {}
  zusatz_ = true;
  return zuruecksetzen();
}
void Bluetooth::aus() {
  if (verbunden()) trenne();
  getrennt();
  laeuft_ = sucht_ = false;
  u_.strom(false, art_);
}

void Bluetooth::ereignis(const uint8_t* p, unsigned n) {
  const uint8_t* d = p + 2;
  n -= 2;
  switch (p[0]) {
    case 0x05: if (n >= 3 && !d[0] && wort(d + 1) == griff_) trennGrund_ = d[3 < n ? 3 : 0], getrennt(); break;
    case 0x08: if (n >= 4 && wort(d + 1) == griff_) sicher_ = d[0] ? d[0] : d[3] ? 0 : 0xFF; break;
    case 0x0E:
      if (n < 4 || !op_ || wort(d + 1) != op_) break;
      nAntwort_ = n - 4 < sizeof antwort_ ? n - 4 : unsigned(sizeof antwort_);
      memcpy(antwort_, d + 4, nAntwort_);
      status_ = d[3];
      break;
    case 0x0F:
      if (n < 4) break;
      if (wort(d + 2) == 0x2013) werteOffen_ = false;
      if (op_ && wort(d + 2) == op_) status_ = d[0];
      break;
    case 0x13:
      for (unsigned i = 0; i < d[0] && n >= 1 + 4 * (i + 1); ++i) {
        const unsigned k = wort(d + 3 + 4 * i);
        if (wort(d + 1 + 4 * i) == griff_) unterwegs_ -= k < unterwegs_ ? k : unterwegs_;
      }
      break;
    case 0x3E: if (n) le(d, n); break;
    default: break;
  }
}
void Bluetooth::le(const uint8_t* p, unsigned n) {
  if (p[0] == 1 && n >= 19) {
    if (!p[1]) griff_ = wort(p + 2) & 0xFFF, unterwegs_ = l2n_ = 0;
    verbindet_ = p[1];
  }
  if (p[0] != 2 || n < 2) return;
  unsigned i = 2;
  for (unsigned k = p[1]; k-- && i + 9 <= n;) {
    const unsigned l = p[i + 8];
    if (i + 10 + l > n) return;
    uint8_t a[6];
    dreh(a, p + i + 2);
    ohr_.fund(a, p[i + 1] & 1, int8_t(p[i + 9 + l]), p + i + 9, l);
    i += 10 + l;
  }
}
bool Bluetooth::suche(bool an) {
  if (an == sucht_) return true;
  if (an) {
    const uint8_t p[7] = {1, 160, 0, 80, 0, 1, 0};          // nachfragend, 50 von 100 ms: Das WLAN hat dieselbe Antenne
    if (befehl(0x200B, p, 7)) return false;
  }
  const uint8_t e[2] = {an, 0};
  if (befehl(0x200C, e, 2)) return false;
  return sucht_ = an, true;
}

// ---------------------------------------------------------------- Verbindung

bool Bluetooth::warte(uint32_t ab, unsigned ms) {
  takt();
  if (u_.ms() - ab >= ms || (weiter && !weiter())) return false;
  u_.schlaf(2);
  return true;
}
bool Bluetooth::verbinde(const uint8_t adresse[6], uint8_t typ, unsigned ms) {
  suche(false);
  // Durchgehend horchen und 30 bis 50 ms Abstand, wie Handys und Linux beim Verbinden. Schneller wünscht es sich das Badge danach selbst
  uint8_t p[25] = {96, 0, 96, 0, 0, uint8_t(typ & 1), 0, 0, 0, 0, 0, 0, 1, 24, 0, 40, 0, 0, 0, 0xF4, 1, 0, 0, 0, 0};
  dreh(fremde_, adresse), fremdTyp_ = typ & 1;
  memcpy(p + 6, fremde_, 6);
  verbindet_ = -1, mtu_ = 23, willKoppeln_ = neueWerteDa_ = false, nSmp_ = nAtt_ = 0, trennGrund_ = 0, *fehler_ = 0;
  if (befehl(0x200D, p, sizeof p)) return snprintf(fehler_, sizeof fehler_, "200D %02X", unsigned(letzterStatus_) & 255), false;
  for (const uint32_t ab = u_.ms(); verbindet_ < 0;) {
    if (warte(ab, ms)) continue;
    snprintf(fehler_, sizeof fehler_, "kein Kontakt in %u s", unsigned(u_.ms() - ab) / 1000);
    befehl(0x200E);                                         // der Ausgang kommt trotzdem noch, vielleicht sogar ein guter
    for (const uint32_t um = u_.ms(); verbindet_ < 0 && u_.ms() - um < 1000; u_.schlaf(2)) takt();
    if (verbunden()) trenne();
    return false;
  }
  if (verbindet_) snprintf(fehler_, sizeof fehler_, "Kontakt %02X", unsigned(verbindet_) & 255);
  return !verbindet_ && verbunden();
}
void Bluetooth::langePakete() {
  uint8_t lang[6];
  setze(lang, griff_), setze(lang + 2, 251), setze(lang + 4, 2120);
  if (verbunden()) befehl(0x2022, lang, 6);
}
void Bluetooth::trenne() {
  for (int mal = 0; mal < 3 && verbunden(); ++mal) {
    uint8_t p[3];
    setze(p, griff_), p[2] = 0x13;
    befehl(0x0406, p, 3);
    for (const uint32_t ab = u_.ms(); verbunden() && u_.ms() - ab < 1000; u_.schlaf(2)) takt();
  }
  getrennt();
}

void Bluetooth::daten(const uint8_t* p, unsigned n) {
  const unsigned kopf = wort(p);
  if ((kopf & 0xFFF) != griff_) return;
  p += 4, n -= 4;
  if ((kopf >> 12 & 3) != 1) l2n_ = 0; else if (!l2n_) return;
  if (l2n_ + n > sizeof l2_) { l2n_ = 0; return; }
  memcpy(l2_ + l2n_, p, n), l2n_ += n;
  if (l2n_ < 4 || l2n_ < 4u + wort(l2_)) return;
  const unsigned l = wort(l2_);
  l2n_ = 0;
  l2cap(wort(l2_ + 2), l2_ + 4, l);
}
bool Bluetooth::sendeL2cap(uint16_t kanal, const uint8_t* p, unsigned n) {
  uint8_t z[5 + 4 + kMtu];
  if (!verbunden() || n > kMtu) return false;
  uint8_t g[4 + kMtu];
  setze(g, n), setze(g + 2, kanal), memcpy(g + 4, p, n);
  n += 4;
  if (unterwegs_ + (n + aclLaenge_ - 1) / aclLaenge_ > aclZahl_ && unterwegs_) return false;
  for (unsigned i = 0; i < n;) {
    const unsigned k = n - i < aclLaenge_ ? n - i : aclLaenge_;
    // Passt es nie ganz in den Chip, zwischendurch auf Platz warten
    for (const uint32_t ab = u_.ms(); unterwegs_ >= aclZahl_; u_.schlaf(1)) {
      takt();
      if (!verbunden() || u_.ms() - ab > 3000) return false;
    }
    z[0] = 2, setze(z + 1, unsigned(griff_) | (i ? 0x1000 : 0)), setze(z + 3, k), memcpy(z + 5, g + i, k);
    if (!u_.schreibe(z, 5 + k)) return false;
    ++unterwegs_, i += k;
  }
  return true;
}
bool Bluetooth::sicherL2cap(uint16_t kanal, const uint8_t* p, unsigned n) {
  for (const uint32_t ab = u_.ms(); !sendeL2cap(kanal, p, n);) if (!verbunden() || !warte(ab, 5000)) return false;
  return true;
}
void Bluetooth::l2cap(uint16_t kanal, const uint8_t* p, unsigned n) {
  if (!n) return;
  if (kanal == kSignal && n >= 4) {
    if (p[0] == 0x12 && n >= 12) {                          // Das Badge möchte andere Abstände
      const uint8_t a[6] = {0x13, p[1], 2, 0, 0, 0};
      memcpy(neueWerte_, p + 4, 8), neueWerteDa_ = sendeL2cap(kSignal, a, 6);
    } else if (p[0] != 1 && !(p[0] & 1)) {
      const uint8_t a[6] = {1, p[1], 2, 0, 0, 0};
      sendeL2cap(kSignal, a, 6);
    }
  }
  if (kanal == kSmp && n <= sizeof smp_) {
    if (p[0] == 0x0B) willKoppeln_ = true; else memcpy(smp_, p, nSmp_ = n);
  }
  if (kanal != kAtt || n > kMtu) return;
  if (p[0] == 0x1B || p[0] == 0x1D) {
    if (n > 3) ohr_.meldung(wort(p + 1), p + 3, n - 3);
    const uint8_t ja = 0x1E;
    if (p[0] == 0x1D) sendeL2cap(kAtt, &ja, 1);
  } else if (p[0] == 2) {
    const uint8_t a[3] = {3, uint8_t(kMtu), 0};
    sendeL2cap(kAtt, a, 3);
    if (n >= 3) { const unsigned m = wort(p + 1); if (m > mtu_) mtu_ = m < kMtu ? m : kMtu; }
  } else if ((p[0] & 1) == 0 && !(p[0] & 0x40)) {            // Es fragt uns: Wir haben nichts anzubieten
    const uint8_t a[5] = {1, p[0], n > 2 ? p[1] : uint8_t(0), n > 2 ? p[2] : uint8_t(0), kNichtGefunden};
    sendeL2cap(kAtt, a, 5);
  } else if (attFrage_ && (p[0] != 1 || (n >= 5 && p[1] == attFrage_))) {
    memcpy(att_, p, nAtt_ = n);
  }
}

// ---------------------------------------------------------------- GATT

int Bluetooth::frage(const uint8_t* p, unsigned n, uint8_t erwartet) {
  nAtt_ = 0, attFrage_ = p[0];
  int r = kStumm;
  if (sicherL2cap(kAtt, p, n))
    for (const uint32_t ab = u_.ms(); verbunden() && !nAtt_ && warte(ab, 15000);)
      if (willKoppeln_) koppeln();                          // Bittet es erst jetzt darum, antwortet es vielleicht vorher nicht
  if (nAtt_ && att_[0] == erwartet) r = 0;
  if (nAtt_ >= 5 && att_[0] == 1) r = att_[4] ? att_[4] : 0xFF;
  if (r && r != kNichtGefunden) {
    const int k = r == kStumm ? snprintf(fehler_, sizeof fehler_, "Frage %02X stumm", p[0]) : snprintf(fehler_, sizeof fehler_, "Frage %02X Fehler %02X", p[0], unsigned(r));
    if (!verbunden()) snprintf(fehler_ + k, sizeof fehler_ - unsigned(k), ", getrennt %02X", trennGrund_);
  }
  attFrage_ = 0;
  return r;
}
int Bluetooth::mtuAushandeln() {
  const uint8_t p[3] = {2, uint8_t(kMtu), 0};
  const int r = frage(p, 3, 3);
  if (!r && nAtt_ >= 3) { const unsigned m = wort(att_ + 1); mtu_ = m < 23 ? 23 : m < kMtu ? m : kMtu; }
  return r;
}
// Wie Handys und Linux alle Dienste durchgehen. Gezielt danach fragen (06) können kleine Geräte nicht immer
int Bluetooth::dienst(uint16_t uuid, uint16_t& ab, uint16_t& bis) {
  for (uint16_t von = 1;;) {
    uint8_t p[7] = {0x10, 0, 0, 0xFF, 0xFF, 0x00, 0x28};
    setze(p + 1, von);
    ab = bis = 0;
    if (const int r = frage(p, 7, 0x11)) {
      if (r == kNichtGefunden) return 0;
      if (r == kStumm) return r;
      break;
    }
    const unsigned je = nAtt_ > 1 ? att_[1] : 0;
    if (je < 6 || nAtt_ < 2 + je) break;
    uint16_t letzter = 0;
    for (unsigned i = 2; i + je <= nAtt_; i += je) {
      letzter = wort(att_ + i + 2);
      if (je == 6 && wort(att_ + i + 4) == uuid) return ab = wort(att_ + i), bis = letzter, 0;
    }
    if (letzter < von || letzter == 0xFFFF) return 0;
    von = uint16_t(letzter + 1);
  }
  uint8_t p[9] = {6, 1, 0, 0xFF, 0xFF, 0x00, 0x28};
  setze(p + 7, uuid);
  ab = bis = 0;
  const int r = frage(p, 9, 7);
  if (r) return r == kNichtGefunden ? 0 : r;
  if (nAtt_ >= 5) ab = wort(att_ + 1), bis = wort(att_ + 3);
  return 0;
}
int Bluetooth::merkmale(uint16_t ab, uint16_t bis, Merkmal* z, unsigned max, unsigned& n) {
  for (n = 0; ab <= bis;) {
    uint8_t p[7] = {8, 0, 0, 0, 0, 0x03, 0x28};
    setze(p + 1, ab), setze(p + 3, bis);
    if (const int r = frage(p, 7, 9)) return r == kNichtGefunden ? 0 : r;
    const unsigned je = nAtt_ > 1 ? att_[1] : 0;
    if (je < 7 || nAtt_ < 2 + je) return 0;
    uint16_t letzter = 0;
    for (unsigned i = 2; i + je <= nAtt_; i += je) {
      letzter = wort(att_ + i);
      if (je == 7 && n < max) z[n++] = {wort(att_ + i + 3), wort(att_ + i + 5)};
    }
    if (letzter < ab || letzter == 0xFFFF) return 0;
    ab = uint16_t(letzter + 1);
  }
  return 0;
}
int Bluetooth::beschreibung(uint16_t ab, uint16_t bis, uint16_t uuid, uint16_t& griff) {
  for (griff = 0; ab && ab <= bis;) {
    uint8_t p[5] = {4};
    setze(p + 1, ab), setze(p + 3, bis);
    if (const int r = frage(p, 5, 5)) return r == kNichtGefunden ? 0 : r;
    const unsigned je = nAtt_ > 1 && att_[1] == 1 ? 4 : 18;
    if (nAtt_ < 2 + je) return 0;
    uint16_t letzter = 0;
    for (unsigned i = 2; i + je <= nAtt_; i += je) {
      letzter = wort(att_ + i);
      if (je == 4 && wort(att_ + i + 2) == uuid) return griff = letzter, 0;
    }
    if (letzter < ab || letzter == 0xFFFF) return 0;
    ab = uint16_t(letzter + 1);
  }
  return 0;
}
int Bluetooth::schreibe(uint16_t griff, const uint8_t* d, unsigned n) {
  uint8_t p[3 + 32] = {0x12};
  if (n > 32 || n + 3 > mtu_) return kStumm;
  setze(p + 1, griff), memcpy(p + 3, d, n);
  return frage(p, 3 + n, 0x13);
}
bool Bluetooth::wirf(uint16_t griff, const uint8_t* d, unsigned n) {
  uint8_t p[kMtu] = {0x52};
  if (n + 3 > mtu_) return false;
  setze(p + 1, griff), memcpy(p + 3, d, n);
  return sendeL2cap(kAtt, p, 3 + n);
}

// ---------------------------------------------------------------- Koppeln ohne Zahl. Der Chip rechnet AES, darum hier keine Kryptografie

bool Bluetooth::aes(uint8_t z[16], const uint8_t k[16], const uint8_t d[16]) {
  uint8_t p[32];
  memcpy(p, k, 16), memcpy(p + 16, d, 16);
  if (befehl(0x2017, p, 32) || nAntwort_ < 16) return false;
  return memcpy(z, antwort_, 16), true;
}
bool Bluetooth::c1(uint8_t z[16], const uint8_t r[16], const uint8_t preq[7], const uint8_t pres[7], uint8_t iat, uint8_t rat, const uint8_t ia[6], const uint8_t ra[6]) {
  const uint8_t k[16] = {};
  uint8_t p1[16], p2[16] = {};
  p1[0] = iat, p1[1] = rat, memcpy(p1 + 2, preq, 7), memcpy(p1 + 9, pres, 7);
  memcpy(p2, ra, 6), memcpy(p2 + 6, ia, 6);
  for (int i = 0; i < 16; ++i) p1[i] ^= r[i];
  if (!aes(z, k, p1)) return false;
  for (int i = 0; i < 16; ++i) p2[i] ^= z[i];
  return aes(z, k, p2);
}
bool Bluetooth::s1(uint8_t z[16], const uint8_t srand[16], const uint8_t mrand[16]) {
  const uint8_t k[16] = {};
  uint8_t r[16];
  memcpy(r, mrand, 8), memcpy(r + 8, srand, 8);
  return aes(z, k, r);
}
bool Bluetooth::smp(uint8_t art, unsigned ms) {
  for (const uint32_t ab = u_.ms(); verbunden() && !nSmp_ && warte(ab, ms);) {}
  const bool gut = nSmp_ && smp_[0] == art;
  nSmp_ = 0;
  return gut;
}
bool Bluetooth::koppeln() {
  static const uint8_t preq[7] = {1, 3, 0, 0, 16, 0, 0};    // keine Tasten, nichts merken
  uint8_t pres[7], mrand[16], srand[16], ihrs[16], z[17], c[16];
  willKoppeln_ = false, nSmp_ = 0, sicher_ = -1;
  snprintf(fehler_, sizeof fehler_, "Koppeln");
  if (!sicherL2cap(kSmp, preq, 7) || !smp(2, 10000)) return false;
  memcpy(pres, smp_, 7);
  if (pres[4] < 16) return false;
  u_.zufall(mrand, 16);
  if (!c1(c, mrand, preq, pres, 1, fremdTyp_, eigene_, fremde_)) return false;
  z[0] = 3, memcpy(z + 1, c, 16);
  if (!sicherL2cap(kSmp, z, 17) || !smp(3, 10000)) return false;
  memcpy(ihrs, smp_ + 1, 16);
  z[0] = 4, memcpy(z + 1, mrand, 16);
  if (!sicherL2cap(kSmp, z, 17) || !smp(4, 10000)) return false;
  memcpy(srand, smp_ + 1, 16);
  if (!c1(c, srand, preq, pres, 1, fremdTyp_, eigene_, fremde_) || memcmp(c, ihrs, 16)) {
    const uint8_t nein[2] = {5, 4};
    return sicherL2cap(kSmp, nein, 2), false;
  }
  uint8_t p[28] = {};
  setze(p, griff_);
  if (!s1(p + 12, srand, mrand) || befehl(0x2019, p, 28)) return false;
  for (const uint32_t ab = u_.ms(); verbunden() && sicher_ < 0 && warte(ab, 10000);) {}
  return !sicher_;
}
