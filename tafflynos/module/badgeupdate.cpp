// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Anmeldung und Ablauf nach jieli-ble-badge-research von Electronic Cats (MIT), siehe THIRD_PARTY.md
#include "badgeupdate.h"

#include <stdio.h>
#include <string.h>

// ---------------------------------------------------------------- Verschlüsselung der Anmeldung

static const uint8_t kKasten[256] = {
    0x01, 0x2d, 0xe2, 0x93, 0xbe, 0x45, 0x15, 0xae, 0x78, 0x03, 0x87, 0xa4, 0xb8, 0x38, 0xcf, 0x3f, 0x08, 0x67, 0x09, 0x94, 0xeb, 0x26, 0xa8, 0x6b, 0xbd, 0x18, 0x34, 0x1b, 0xbb, 0xbf, 0x72, 0xf7,
    0x40, 0x35, 0x48, 0x9c, 0x51, 0x2f, 0x3b, 0x55, 0xe3, 0xc0, 0x9f, 0xd8, 0xd3, 0xf3, 0x8d, 0xb1, 0xff, 0xa7, 0x3e, 0xdc, 0x86, 0x77, 0xd7, 0xa6, 0x11, 0xfb, 0xf4, 0xba, 0x92, 0x91, 0x64, 0x83,
    0xf1, 0x33, 0xef, 0xda, 0x2c, 0xb5, 0xb2, 0x2b, 0x88, 0xd1, 0x99, 0xcb, 0x8c, 0x84, 0x1d, 0x14, 0x81, 0x97, 0x71, 0xca, 0x5f, 0xa3, 0x8b, 0x57, 0x3c, 0x82, 0xc4, 0x52, 0x5c, 0x1c, 0xe8, 0xa0,
    0x04, 0xb4, 0x85, 0x4a, 0xf6, 0x13, 0x54, 0xb6, 0xdf, 0x0c, 0x1a, 0x8e, 0xde, 0xe0, 0x39, 0xfc, 0x20, 0x9b, 0x24, 0x4e, 0xa9, 0x98, 0x9e, 0xab, 0xf2, 0x60, 0xd0, 0x6c, 0xea, 0xfa, 0xc7, 0xd9,
    0x00, 0xd4, 0x1f, 0x6e, 0x43, 0xbc, 0xec, 0x53, 0x89, 0xfe, 0x7a, 0x5d, 0x49, 0xc9, 0x32, 0xc2, 0xf9, 0x9a, 0xf8, 0x6d, 0x16, 0xdb, 0x59, 0x96, 0x44, 0xe9, 0xcd, 0xe6, 0x46, 0x42, 0x8f, 0x0a,
    0xc1, 0xcc, 0xb9, 0x65, 0xb0, 0xd2, 0xc6, 0xac, 0x1e, 0x41, 0x62, 0x29, 0x2e, 0x0e, 0x74, 0x50, 0x02, 0x5a, 0xc3, 0x25, 0x7b, 0x8a, 0x2a, 0x5b, 0xf0, 0x06, 0x0d, 0x47, 0x6f, 0x70, 0x9d, 0x7e,
    0x10, 0xce, 0x12, 0x27, 0xd5, 0x4c, 0x4f, 0xd6, 0x79, 0x30, 0x68, 0x36, 0x75, 0x7d, 0xe4, 0xed, 0x80, 0x6a, 0x90, 0x37, 0xa2, 0x5e, 0x76, 0xaa, 0xc5, 0x7f, 0x3d, 0xaf, 0xa5, 0xe5, 0x19, 0x61,
    0xfd, 0x4d, 0x7c, 0xb7, 0x0b, 0xee, 0xad, 0x4b, 0x22, 0xf5, 0xe7, 0x73, 0x23, 0x21, 0xc8, 0x05, 0xe1, 0x66, 0xdd, 0xb3, 0x58, 0x69, 0x63, 0x56, 0x0f, 0xa1, 0x31, 0x95, 0x17, 0x07, 0x3a, 0x28};
static const uint8_t kTafel[256] = {
    0x64, 0xac, 0x28, 0x5a, 0xc9, 0xb3, 0x37, 0xc5, 0x0a, 0x10, 0xb7, 0xa3, 0xba, 0xb1, 0x97, 0x46, 0x3d, 0x05, 0xdc, 0x66, 0x6e, 0xf6, 0x9a, 0xf8, 0x0d, 0x58, 0x95, 0x67, 0xc6, 0xaa, 0xab, 0xec,
    0xa0, 0x68, 0x9b, 0x96, 0xd4, 0xeb, 0xbf, 0x43, 0x49, 0x36, 0xe9, 0x6a, 0x89, 0xd8, 0xc3, 0x8a, 0x94, 0x63, 0x99, 0xbc, 0x7b, 0xbe, 0xc1, 0x22, 0xbb, 0x5c, 0x71, 0xd5, 0x1f, 0x92, 0x57, 0x5d,
    0x8f, 0x44, 0x41, 0x1d, 0x51, 0xe6, 0x40, 0x17, 0xfb, 0xfd, 0x19, 0x32, 0x34, 0xb8, 0x61, 0x2a, 0xca, 0x23, 0x6f, 0xda, 0x39, 0xf7, 0xa2, 0x01, 0x7f, 0xd6, 0x31, 0xe7, 0xde, 0x80, 0x04, 0xdd,
    0x2c, 0x59, 0x82, 0xaf, 0xa8, 0xe0, 0x0f, 0xcd, 0xa1, 0x12, 0x3e, 0x30, 0xd1, 0x1c, 0xd0, 0x3a, 0x33, 0x72, 0x2e, 0x4f, 0x90, 0x02, 0x13, 0x06, 0x75, 0xce, 0x87, 0xc2, 0xef, 0xb2, 0xad, 0x7d,
    0x38, 0x15, 0xe1, 0x52, 0x9f, 0x7a, 0x6c, 0x2f, 0x27, 0xc4, 0xe2, 0x81, 0xa9, 0xcf, 0x8d, 0xc0, 0xd7, 0xdf, 0xff, 0x60, 0x76, 0x14, 0x8c, 0x5e, 0x55, 0x09, 0xe4, 0x08, 0xc7, 0x42, 0x20, 0xfc,
    0xd2, 0x50, 0x91, 0xd9, 0x4c, 0x62, 0x9e, 0xe8, 0xb9, 0xa6, 0xf9, 0x1a, 0x00, 0x21, 0x0b, 0xfa, 0x35, 0x9c, 0x4e, 0x4b, 0x69, 0x48, 0xcb, 0x0e, 0xc8, 0xa4, 0x5b, 0xea, 0x84, 0x07, 0xb4, 0x18,
    0xf4, 0xae, 0x6b, 0xdb, 0xa7, 0xcc, 0x3f, 0x8b, 0x4a, 0x0c, 0x3c, 0x25, 0xe5, 0x54, 0x4d, 0x45, 0x83, 0xed, 0x11, 0xf0, 0xb0, 0x53, 0x93, 0xf2, 0x74, 0x26, 0xb5, 0x9d, 0x6d, 0x7c, 0xf3, 0x2d,
    0xf1, 0x56, 0x24, 0x7e, 0x47, 0x1b, 0x86, 0xbd, 0x70, 0x8e, 0x1e, 0x3b, 0x73, 0x16, 0x03, 0xb6, 0xac, 0x28, 0x5a, 0xc9, 0xb3, 0x37, 0xc5, 0x0a, 0x10, 0xb7, 0xa3, 0xba, 0xb1, 0x97, 0x46, 0x88};
static const uint8_t kSchluessel[16] = {0x06, 0x77, 0x5f, 0x87, 0x91, 0x8d, 0xd4, 0x23, 0x00, 0x5d, 0xf1, 0xd8, 0xcf, 0x0c, 0x14, 0x2b};
static const uint8_t kMagie[6] = {0x11, 0x22, 0x33, 0x33, 0x22, 0x11};

static void plan(uint8_t o[272], const uint8_t k[16]) {
  uint8_t b[17];
  memcpy(o, k, 16), memcpy(b, k, 16);
  b[16] = 0;
  for (int i = 0; i < 16; i++) b[16] ^= k[i];
  for (int r = 0; r < 16; r++) {
    for (int i = 0; i < 17; i++) b[i] = uint8_t(b[i] << 3 | b[i] >> 5);
    for (int j = 0; j < 16; j++) o[16 + r * 16 + j] = uint8_t(kTafel[15 + r * 16 - j] + b[(r + 1 + j) % 17]);
  }
}
static bool aussen(int i) { return (i & 3) == 0 || (i & 3) == 3; }  // diese Stellen werden anders behandelt als die übrigen
static void misch(uint8_t d[16], const uint8_t* k, bool xorAussen) { for (int i = 0; i < 16; i++) d[i] = uint8_t(aussen(i) == xorAussen ? d[i] ^ k[i] : d[i] + k[i]); }
static void verruehre(uint8_t d[16]) {  // vier Stufen aus Paaren (2a + b, a + b), dazwischen umgeordnet
  static const uint8_t folge[16] = {8, 11, 12, 15, 2, 1, 6, 5, 10, 9, 14, 13, 0, 7, 4, 3};
  uint8_t t[16];
  for (int s = 0; s < 4; s++) {
    for (int i = 0; i < 16; i += 2) t[i] = uint8_t(2 * d[i] + d[i + 1]), t[i + 1] = uint8_t(d[i] + d[i + 1]);
    for (int i = 0; i < 16; i++) d[i] = t[s < 3 ? folge[i] : i];
  }
}
static void runden(uint8_t d[16], const uint8_t* schluessel, bool zweite) {
  uint8_t anfang[16], k[272], zurueck[256];
  plan(k, schluessel);
  for (int i = 0; i < 256; i++) zurueck[kKasten[i]] = uint8_t(i);
  memcpy(anfang, d, 16);
  for (int r = 0;; r++) {
    if (r > 0) verruehre(d);
    if (r == 2 && zweite) misch(d, anfang, true);
    misch(d, k + 32 * r, true);
    if (r == 8) return;
    for (int i = 0; i < 16; i++) d[i] = (aussen(i) ? kKasten : zurueck)[d[i]];
    misch(d, k + 32 * r + 16, false);
  }
}
void Badgeupdate::verschluesselt(uint8_t z[16], const uint8_t ein[16]) {
  // Zweiter Schlüssel: der erste, abwechselnd minus und xor mit festen Werten
  static const uint8_t w[16] = {0x17, 0xE5, 0x21, 0xC1, 0x4D, 0xA7, 0x6B, 0x83, 0xE9, 0x1B, 0xDF, 0x3F, 0xB3, 0x59, 0x95, 0x7D};
  uint8_t d[16], k[16];
  memcpy(d, ein, 16);
  runden(d, kSchluessel, false);
  for (int i = 0; i < 16; i++) d[i] = uint8_t(kMagie[i % 6] + (d[i] ^ ein[i]));
  for (int i = 0; i < 16; i++) k[i] = uint8_t((i & 1) == (i < 8 ? 0 : 1) ? kSchluessel[i] - w[i] : kSchluessel[i] ^ w[i]);
  runden(d, k, true);
  memcpy(z, d, 16);
}

// ---------------------------------------------------------------- Anmeldung

static const unsigned kFrist = 8000, kStille = 15000;
static const uint8_t kPasst[5] = {2, 'p', 'a', 's', 's'};

Badgeupdate::~Badgeupdate() { delete[] aus_; }

bool Badgeupdate::genau(uint8_t* z, unsigned n) {
  uint8_t t[256];
  const int k = d_.lies(t, sizeof t, kFrist);
  if (k <= 0) return weg(k), false;
  if (unsigned(k) != n) return fehler_ = "Das Badge hat unverständlich geantwortet.", false;
  memcpy(z, t, n);
  return true;
}
bool Badgeupdate::anmelden(const uint8_t zufall[16]) {
  uint8_t p[17], a[17];
  p[0] = 0, memcpy(p + 1, zufall, 16);
  if (!d_.sende(p, 17)) return weg(-1), false;
  if (!genau(a, 17)) return false;
  p[0] = 1, verschluesselt(p + 1, zufall);
  if (memcmp(a, p, 17)) return abgelehnt_ = true, fehler_ = "Das Badge spricht eine andere Sprache. Ist es wirklich ein BG02?", false;
  if (!d_.sende(kPasst, 5)) return weg(-1), false;
  if (!genau(a, 17)) return false;
  if (a[0]) return fehler_ = "Das Badge hat die Anmeldung abgebrochen.", false;
  verschluesselt(p + 1, a + 1);
  if (!d_.sende(p, 17)) return weg(-1), false;
  if (!genau(a, 5)) return false;
  return !memcmp(a, kPasst, 5) || (fehler_ = "Das Badge hat die Anmeldung abgelehnt.", false);
}

// ---------------------------------------------------------------- Rahmen: FE DC BA, Art, Befehl, Länge, Inhalt, EF

bool Badgeupdate::sende(uint8_t art, uint8_t was, const uint8_t* vorn, unsigned vn, const uint8_t* d, unsigned n) {
  const unsigned l = vn + n, ganz = l + 8;
  if (l > 0xFFFF) return false;
  if (ganz > platz_) {
    delete[] aus_;
    aus_ = new uint8_t[platz_ = ganz];
    if (!aus_) return platz_ = 0, false;
  }
  const uint8_t kopf[7] = {0xFE, 0xDC, 0xBA, art, was, uint8_t(l >> 8), uint8_t(l)};
  memcpy(aus_, kopf, 7), memcpy(aus_ + 7, vorn, vn);
  if (n) memcpy(aus_ + 7 + vn, d, n);
  aus_[ganz - 1] = 0xEF;
  return d_.sende(aus_, ganz);
}
int Badgeupdate::lies(Rahmen& r, unsigned ms) {
  const uint32_t ab = d_.ms();
  for (;;) {
    memmove(rest_, rest_ + weg_, da_ -= weg_), weg_ = 0;
    unsigned i = 0;
    while (i < da_ && !(rest_[i] == 0xFE && (i + 1 >= da_ || rest_[i + 1] == 0xDC) && (i + 2 >= da_ || rest_[i + 2] == 0xBA))) i++;
    if (i) { weg_ = i; continue; }
    if (da_ >= 7) {
      const unsigned n = rest_[5] << 8 | rest_[6];
      if (n + 8 > sizeof rest_) { weg_ = 1; continue; }     // so lang wird keine Frage, das war kein Anfang
      if (da_ >= n + 8) {
        if (rest_[n + 7] != 0xEF) { weg_ = 1; continue; }
        r.frage = rest_[3] & 0x80, r.was = rest_[4];
        const unsigned kopf = n < (r.frage ? 1u : 2u) ? n : r.frage ? 1 : 2;  // Antworten tragen vor der Nummer einen Status
        r.nr = kopf ? rest_[6 + kopf] : 0, r.d = rest_ + 7 + kopf, r.n = n - kopf;
        return weg_ = n + 8, 1;
      }
    }
    const uint32_t um = d_.ms() - ab;
    if (um >= ms) return 0;
    const int k = d_.lies(rest_ + da_, sizeof rest_ - da_, ms - um);
    if (k < 0) return -1;
    da_ += unsigned(k);
  }
}
int Badgeupdate::frage(uint8_t was, const uint8_t* d, unsigned n, Rahmen& r) {
  const uint8_t nr = nr_++;
  if (!sende(0xC0, was, &nr, 1, d, n)) return -1;
  for (const uint32_t ab = d_.ms(); d_.ms() - ab < kFrist;) {
    const int k = lies(r, kFrist - (d_.ms() - ab));
    if (k <= 0) return k;
    if (!r.frage && r.was == was && r.nr == nr) return 1;
  }
  return 0;
}

// ---------------------------------------------------------------- Ablauf

enum { Ziel = 0x03, Wechsel = 0x0B, Ort = 0xE1, Darf = 0xE2, Los = 0xE3, Stueck = 0xE5, Lage = 0xE6, Neustart = 0xE7, Groesse = 0xE8 };
static uint32_t vier(const uint8_t* d) { return uint32_t(d[0]) << 24 | d[1] << 16 | d[2] << 8 | d[3]; }

bool Badgeupdate::istLader() {
  static const uint8_t alles[5] = {0xFF, 0xFF, 0xFF, 0xFF, 0};
  Rahmen r;
  if (frage(Ziel, alles, 5, r) <= 0) return false;
  for (unsigned i = 0; i + 2 < r.n && r.d[i]; i += 1u + r.d[i]) if (r.d[i + 1] == 9) return r.d[i + 2] == 1;
  return false;
}
Badgeupdate::Ergebnis Badgeupdate::beginne(const uint8_t* datei, unsigned n) {
  Rahmen r;
  int k = frage(Ort, nullptr, 0, r);
  if (k <= 0) return weg(k);
  uint32_t ab = 0, l = 0;
  if (r.n >= 6) ab = vier(r.d), l = r.d[4] << 8 | r.d[5];
  if (l > n || ab > n - l) return nein("Diese Datei passt nicht zum Badge.");
  static const uint8_t null = 0;
  k = !ab && !l ? frage(Darf, &null, 1, r) : frage(Darf, datei + ab, l, r);
  if (k <= 0) return weg(k);
  switch (const int g = r.n ? r.d[0] : 255) {
    case 0: return bediene(datei, n);
    case 1: return nein("Der Akku des Badges ist zu leer. Häng es ans Ladekabel und versuch es noch einmal.");
    case 2: return nein("Diese Datei passt nicht zum Badge.");
    case 3: return nein("Diese Firmware ist schon auf dem Badge.");
    case 6: return nein("Auf dem Badge läuft schon ein Update. Schalte es aus und wieder ein.");
    case 7: return nein("Das Badge ist noch mit einem anderen Gerät verbunden, zum Beispiel mit dem Handy. Trenne es dort.");
    default: snprintf(text_, sizeof text_, "Das Badge nimmt gerade kein Update an (Grund %d).", g); return nein(text_);
  }
}
Badgeupdate::Ergebnis Badgeupdate::bediene(const uint8_t* datei, unsigned n) {
  const uint8_t nr = nr_++;
  if (!sende(0xC0, Los, &nr, 1, nullptr, 0)) return weg(-1);  // die Antwort kommt oft erst zwischen den Stücken
  for (unsigned weit = 0;;) {
    Rahmen r;
    const int k = lies(r, kStille);
    if (k < 0) return weg(k);
    if (!k) return lage();
    const uint8_t kopf[2] = {0, r.nr};
    if (r.frage && r.was == Stueck && r.n >= 6) {
      const uint32_t ab = vier(r.d), l = r.d[4] << 8 | r.d[5];
      if (!ab && !l) return sende(0, Stueck, kopf, 2, nullptr, 0) ? lage() : weg(-1);
      const uint32_t von = ab < n ? ab : n, bis = l < n - von ? von + l : n;
      if (!sende(0, Stueck, kopf, 2, datei + von, bis - von)) return weg(-1);
      if (bis > weit) weit = bis, d_.prozent(unsigned(100ull * bis / n));
    } else if (r.frage && r.was == Groesse) {
      if (!sende(0, Groesse, kopf, 2, nullptr, 0)) return weg(-1);
    } else if (!r.frage && r.was == Lage) {
      return urteil(r);
    }
  }
}
Badgeupdate::Ergebnis Badgeupdate::lage() {
  Rahmen r;
  const int k = frage(Lage, nullptr, 0, r);
  return k > 0 ? urteil(r) : weg(k);
}
Badgeupdate::Ergebnis Badgeupdate::urteil(const Rahmen& a) {
  const int was = a.n ? a.d[0] : 255;
  Rahmen r;
  static const uint8_t wechsel[2] = {0, 1};
  switch (was) {
    case 0: frage(Neustart, wechsel, 1, r); return Fertig;  // keine Antwort: startet schon neu
    // Der Lader trennt selbst. Trennten wir, startete er nicht richtig
    case 0x80: frage(Wechsel, wechsel, 2, r); d_.bisGetrennt(20000); return Lader;
    case 3: return nein("Diese Datei ist für einen anderen Chip gemacht.");
    case 4: case 5: case 6: return nein("Das Badge kann mit dieser Datei nichts anfangen.");
    case 7: return nein("Der Speicher des Badges ließ sich nicht beschreiben.");
    default: snprintf(text_, sizeof text_, "Das Update ist auf dem Badge fehlgeschlagen (Grund %d).", was); return nein(text_);
  }
}
