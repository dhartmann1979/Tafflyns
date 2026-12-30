// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "tafflyn/matrixfunk.hpp"

#include <string.h>

#include "tafflyn/crypto.hpp"

namespace tafflyn {

namespace {
constexpr size_t kTtl = 4;
constexpr uint32_t kNochmal = 1000, kSelten = 10000;  // nach zehn vergeblichen Versuchen
constexpr size_t kFw = 16;

uint16_t u16(const uint8_t* p) { return static_cast<uint16_t>(p[0] | p[1] << 8); }
uint32_t u32(const uint8_t* p) { return u16(p) | static_cast<uint32_t>(u16(p + 2)) << 16; }
void w16(uint8_t* p, uint32_t v) { p[0] = static_cast<uint8_t>(v), p[1] = static_cast<uint8_t>(v >> 8); }
void w32(uint8_t* p, uint32_t v) { w16(p, v), w16(p + 2, v >> 16); }

size_t fertig(uint8_t* d, uint8_t art, uint32_t von, uint32_t an, uint16_t nr, size_t laenge, const Gruppenschluessel& g) {
  memset(d, 0, kPaketKopf);
  d[0] = 'A', d[1] = 'L', d[2] = 1, d[3] = art;
  w16(d + 6, kMatrixNetzId), w32(d + 8, von), w16(d + 12, nr), d[15] = 1, w32(d + 20, an);
  d[24] = static_cast<uint8_t>(laenge);
  g.siegel(d, kPaketKopf + laenge, d + kPaketKopf + laenge);
  return kPaketKopf + laenge + kPaketMac;
}
bool meins(const uint8_t* d, size_t n, uint8_t art) { return n >= kPaketKopf + kPaketMac && d[3] == art && u16(d + 6) == kMatrixNetzId; }
}  // namespace

void UhrEinstellung::packe(uint8_t* p) const {
  p[0] = hell, p[1] = von, p[2] = bis, p[3] = zeigt;
  p[4] = static_cast<uint8_t>((nachtAus ? 1 : 0) | (gedreht ? 2 : 0) | (ernst ? 4 : 0));
}
bool UhrEinstellung::lies(const uint8_t* p) {
  UhrEinstellung x;
  x.hell = p[0], x.von = p[1], x.bis = p[2], x.zeigt = p[3], x.nachtAus = p[4] & 1, x.gedreht = p[4] & 2, x.ernst = p[4] & 4;
  if (!x.gueltig()) return false;
  *this = x;
  return true;
}

void UhrMehr::packe(uint8_t* p) const {
  for (int i = 0; i < 3; ++i) p[i] = static_cast<uint8_t>(wechsel >> 8 * i), p[3 + i] = static_cast<uint8_t>(spass >> 8 * i);
  p[6] = static_cast<uint8_t>(oft | wetter << 2 | (wetterUhr ? 16 : 0) | (stunde ? 32 : 0) | (morgen ? 64 : 0));
  p[7] = static_cast<uint8_t>(zeit | sekunden << 2 | tempo << 4 | warnung << 6);
  p[8] = static_cast<uint8_t>(laeufe | warnAlle << 3 | laufschrift << 5), p[9] = static_cast<uint8_t>(nachtHell | anderes << 4 | (warnNachts ? 64 : 0));
}
bool UhrMehr::lies(const uint8_t* p) {
  UhrMehr x;
  x.wechsel = u32(p) & kAlle, x.spass = u32(p + 2) >> 8;
  x.oft = p[6] & 3, x.wetter = p[6] >> 2 & 3, x.wetterUhr = p[6] & 16, x.stunde = p[6] & 32, x.morgen = p[6] & 64;
  x.zeit = p[7] & 3, x.sekunden = p[7] >> 2 & 3, x.tempo = p[7] >> 4 & 3, x.warnung = p[7] >> 6;
  x.laeufe = p[8] & 7, x.warnAlle = p[8] >> 3 & 3, x.laufschrift = p[8] >> 5 & 3, x.nachtHell = p[9] & 15, x.anderes = p[9] >> 4 & 3, x.warnNachts = p[9] & 64;
  if (!x.gueltig()) return false;
  *this = x;
  return true;
}

void Gruppenschluessel::setze(const char* passwort) {
  memcpy(s_, "DIY-ALF/", 8);
  const size_t n = strnlen(passwort, sizeof s_ - 8);
  memcpy(s_ + 8, passwort, n);
  n_ = 8 + n;
  uint32_t h = 2166136261u;                 // fnv1a
  for (size_t i = 0; i < n_; ++i) h = (h ^ s_[i]) * 16777619u;
  netz_ = static_cast<uint16_t>(h);
}
void Gruppenschluessel::siegel(const uint8_t* d, size_t n, uint8_t mac[kPaketMac]) const {
  static const uint8_t null = 0;            // ttl ändert sich unterwegs und zählt als 0
  uint8_t voll[32];
  HmacSha256 h(s_, n_);
  h.update(d, kTtl);
  h.update(&null, 1);
  h.update(d + kTtl + 1, n - kTtl - 1);
  h.final(voll);
  memcpy(mac, voll, kPaketMac);
}
bool Gruppenschluessel::echt(const uint8_t* d, size_t n) const {
  if (n < kPaketKopf + kPaketMac || n > 250 || d[0] != 'A' || d[1] != 'L' || d[2] != 1 || kPaketKopf + d[24] + kPaketMac != n) return false;
  uint8_t mac[kPaketMac];
  siegel(d, n - kPaketMac, mac);
  return gleichKonstant(mac, d + n - kPaketMac, kPaketMac);
}

// ---------------------------------------------------------------- Pakete. Neue Felder nur hinten anhängen

size_t baue(uint8_t* ziel, const UhrStand& s, uint16_t nr, const Gruppenschluessel& g) {
  uint8_t* p = ziel + kPaketKopf;
  const size_t f = strnlen(s.fw, kFw - 1);
  w32(p, s.basis), w32(p + 4, s.frage), s.e.packe(p + 8);
  p[13] = static_cast<uint8_t>(f);
  memcpy(p + 14, s.fw, f);
  w16(p + 14 + f, s.frei), w32(p + 16 + f, s.laufzeit);
  if (s.e.neu) s.e.mehr.packe(p + 20 + f);
  return fertig(ziel, kMatrixStand, s.uhr, s.basis, nr, 20 + f + (s.e.neu ? UhrMehr::kBytes : 0), g);
}
size_t baue(uint8_t* ziel, const UhrSetze& s, uint16_t nr, const Gruppenschluessel& g) {
  uint8_t* p = ziel + kPaketKopf;
  w32(p, s.frage), s.e.packe(p + 4);
  p[9] = s.blinken;
  p[10] = s.zeig;
  if (s.e.neu) s.e.mehr.packe(p + 11);
  return fertig(ziel, kMatrixSetze, s.basis, s.uhr, nr, s.e.neu ? 11 + UhrMehr::kBytes : 11, g);
}
bool lies(const uint8_t* d, size_t n, const Gruppenschluessel& g, UhrStand& s) {
  if (!meins(d, n, kMatrixStand) || !g.echt(d, n)) return false;
  const uint8_t* p = d + kPaketKopf;
  const size_t l = d[24];
  UhrStand x;
  x.uhr = u32(d + 8);
  if (!x.uhr || l < 14 || p[13] >= kFw || 14u + p[13] > l || !x.e.lies(p + 8)) return false;
  x.basis = u32(p), x.frage = u32(p + 4);
  for (size_t i = 0; i < p[13]; ++i) x.fw[i] = p[14 + i] >= 0x20 && p[14 + i] < 0x7F ? static_cast<char>(p[14 + i]) : '?';
  if (l >= 20u + p[13]) x.frei = u16(p + 14 + p[13]), x.laufzeit = u32(p + 16 + p[13]);
  if (l >= 20u + p[13] + UhrMehr::kBytes) x.e.neu = x.e.mehr.lies(p + 20 + p[13]);
  s = x;
  return true;
}
bool lies(const uint8_t* d, size_t n, const Gruppenschluessel& g, UhrSetze& s) {
  if (!meins(d, n, kMatrixSetze) || !g.echt(d, n) || d[24] < 10) return false;
  const uint8_t* p = d + kPaketKopf;
  UhrSetze x;
  if (!x.e.lies(p + 4)) return false;
  x.basis = u32(d + 8), x.uhr = u32(d + 20), x.frage = u32(p), x.blinken = p[9] & 1;
  if (d[24] >= 11) x.zeig = p[10];
  if (d[24] >= 11 + UhrMehr::kBytes) x.e.neu = x.e.mehr.lies(p + 11);
  s = x;
  return true;
}

// ---------------------------------------------------------------- Warnungen

void UhrWarnung::setze(const char* t) {
  if (!strncmp(t, "Amtliche ", 9)) t += 9;
  size_t n = strnlen(t, kText + 1);
  if (n > kText) {
    n = kText;
    while (n && t[n] != ' ') --n;
    if (!n) for (n = kText; n && (t[n] & 0xC0) == 0x80;) --n;
  }
  memcpy(text, t, n);
  text[n] = 0;
}
bool UhrWarnung::operator==(const UhrWarnung& a) const { return stufe == a.stufe && ab == a.ab && bis == a.bis && !strcmp(text, a.text); }

size_t baue(uint8_t* ziel, const UhrWarnungen& w, uint16_t nr, const Gruppenschluessel& g) {
  uint8_t* p = ziel + kPaketKopf;
  const size_t n = w.n < UhrWarnungen::kMax ? w.n : UhrWarnungen::kMax, platz = kMatrixTeilPaket - kPaketKopf - kPaketMac - 5;
  w32(p, w.stand), p[4] = static_cast<uint8_t>(n);
  p += 5;
  for (size_t i = 0; i < n; ++i) {
    const UhrWarnung& x = w.w[i];
    size_t l = strnlen(x.text, UhrWarnung::kText);
    if (const size_t darf = platz / n - 10; l > darf) for (l = darf; l && x.text[l] != ' ';) --l;
    p[0] = x.stufe, w32(p + 1, x.ab), w32(p + 5, x.bis), p[9] = static_cast<uint8_t>(l);
    memcpy(p + 10, x.text, l);
    p += 10 + l;
  }
  return fertig(ziel, kMatrixWarnung, w.basis, 0, nr, static_cast<size_t>(p - ziel) - kPaketKopf, g);
}
bool lies(const uint8_t* d, size_t n, const Gruppenschluessel& g, UhrWarnungen& w) {
  if (!meins(d, n, kMatrixWarnung) || !g.echt(d, n) || d[24] < 5) return false;
  const uint8_t *p = d + kPaketKopf, *ende = p + d[24];
  UhrWarnungen x;
  x.basis = u32(d + 8), x.stand = u32(p), x.n = p[4];
  if (x.n > UhrWarnungen::kMax) return false;
  p += 5;
  for (size_t i = 0; i < x.n; ++i) {
    if (ende - p < 10 || p[9] > UhrWarnung::kText || ende - p < 10 + p[9]) return false;
    x.w[i].stufe = p[0], x.w[i].ab = u32(p + 1), x.w[i].bis = u32(p + 5);
    memcpy(x.w[i].text, p + 10, p[9]);
    x.w[i].text[p[9]] = 0;
    p += 10 + p[9];
  }
  w = x;
  return true;
}
void MatrixUhren::warnungen(const UhrWarnung* w, size_t n, uint32_t jetzt) {
  if (!jetzt) return;
  if (n > UhrWarnungen::kMax) n = UhrWarnungen::kMax;
  bool gleich = warn_.stand && n == warn_.n;
  for (size_t i = 0; gleich && i < n; ++i) gleich = w[i] == warn_.w[i];
  if (!gleich) { for (size_t i = 0; i < n; ++i) warn_.w[i] = w[i]; warn_.n = n, warnNeu_ = true; }
  warn_.stand = jetzt, warnFrisch_ = true;
}

size_t baue(uint8_t* ziel, const UhrAngebot& a, uint16_t nr, const Gruppenschluessel& g) {
  uint8_t* p = ziel + kPaketKopf;
  w32(p, a.version), w32(p + 4, a.bytes);
  return fertig(ziel, kMatrixAngebot, a.basis, a.uhr, nr, 8, g);
}
size_t baue(uint8_t* ziel, const UhrHole& h, uint16_t nr, const Gruppenschluessel& g) {
  uint8_t* p = ziel + kPaketKopf;
  w32(p, h.version), w16(p + 4, h.block), p[6] = h.fehlt;
  return fertig(ziel, kMatrixHole, h.uhr, h.basis, nr, 7, g);
}
size_t baue(uint8_t* ziel, const UhrTeil& t, uint16_t nr, const Gruppenschluessel& g) {
  uint8_t* p = ziel + kPaketKopf;
  w32(p, t.version), w16(p + 4, t.nr);
  if (p + 6 != t.daten) memcpy(p + 6, t.daten, t.n);
  return fertig(ziel, kMatrixTeil, t.basis, t.uhr, nr, 6 + t.n, g);
}
bool lies(const uint8_t* d, size_t n, const Gruppenschluessel& g, UhrAngebot& a) {
  if (!meins(d, n, kMatrixAngebot) || !g.echt(d, n) || d[24] < 8) return false;
  const uint8_t* p = d + kPaketKopf;
  a.basis = u32(d + 8), a.uhr = u32(d + 20), a.version = u32(p), a.bytes = u32(p + 4);
  return true;
}
bool lies(const uint8_t* d, size_t n, const Gruppenschluessel& g, UhrHole& h) {
  if (!meins(d, n, kMatrixHole) || !g.echt(d, n) || d[24] < 7) return false;
  const uint8_t* p = d + kPaketKopf;
  h.uhr = u32(d + 8), h.basis = u32(d + 20), h.version = u32(p), h.block = u16(p + 4), h.fehlt = p[6];
  return true;
}
bool lies(const uint8_t* d, size_t n, const Gruppenschluessel& g, UhrTeil& t) {
  if (!meins(d, n, kMatrixTeil) || !g.echt(d, n) || d[24] < 7) return false;
  const uint8_t* p = d + kPaketKopf;
  t.basis = u32(d + 8), t.uhr = u32(d + 20), t.version = u32(p), t.nr = u16(p + 4), t.daten = p + 6, t.n = d[24] - 6u;
  return true;
}

// ---------------------------------------------------------------- Firmware

uint32_t uhrVersion(const char* t) {
  uint32_t v = 0;
  for (int i = 0; i < 3; ++i) {
    uint32_t z = 0, n = 0;
    for (; *t >= '0' && *t <= '9' && n < 3; ++t, ++n) z = z * 10 + static_cast<uint32_t>(*t - '0');
    if (!n || z > 255 || (i < 2 && *t++ != '.')) return 0;
    v = v << 8 | z;
  }
  return *t ? 0 : v;
}

bool UhrBildKopf::lies(const uint8_t* d) {
  if (memcmp(d, "TFMU", 4) || u16(d + 4) != 1 || u16(d + 6) != kBytes || memcmp(d + 48, "esp8266\0\0\0\0\0\0\0\0", 16)) return false;
  const uint32_t v = u32(d + 8), g = u32(d + 12);
  if (!v || v >> 24 || g < 4096 || g > kHoechstens || g % 4) return false;
  version = v, groesse = g;
  memcpy(sha, d + 16, 32);
  return true;
}

void UhrLader::angebot(const UhrAngebot& a, uint32_t ms) {
  if (!flash_ || a.uhr != uhr_ || lage_ != Lage::Ruhe || a.version <= version_) return;
  if (a.bytes <= UhrBildKopf::kBytes || a.bytes > UhrBildKopf::kHoechstens + UhrBildKopf::kBytes) return;
  if (schlecht_ == a.version && ms - schlechtMs_ < kSperre) return;
  if (a.version != neu_ || a.bytes != bytes_) ab_ = 0, neu_ = a.version, bytes_ = a.bytes;
  basis_ = a.basis, lage_ = Lage::Laedt, gehoert_ = ms;
  naechster(ms);
}

void UhrLader::naechster(uint32_t ms) {
  const size_t teile = (blockBytes() + kUhrTeil - 1) / kUhrTeil;
  fehlt_ = static_cast<uint8_t>((1u << teile) - 1);
  versuch_ = 0, kam_ = false, gefragt_ = ms - 5000;            // sofort fragen
}

void UhrLader::verwirf(uint32_t ms) {
  schlecht_ = neu_, schlechtMs_ = ms;
  lage_ = Lage::Ruhe, ab_ = neu_ = bytes_ = 0;
}

bool UhrLader::fertigerBlock() {
  const size_t n = blockBytes();
  if (ab_) return flash_->schreibe(ab_ - UhrBildKopf::kBytes, block_, n);
  UhrBildKopf k;
  if (!k.lies(block_) || k.version != neu_ || k.groesse + UhrBildKopf::kBytes != bytes_ || !flash_->echt(block_)) return false;
  memcpy(soll_, k.sha, 32);
  return flash_->schreibe(0, block_ + UhrBildKopf::kBytes, n - UhrBildKopf::kBytes);
}

void UhrLader::teil(const UhrTeil& t, uint32_t ms) {
  if (lage_ != Lage::Laedt || t.uhr != uhr_ || t.basis != basis_ || t.version != neu_ || t.nr / kUhrTeile != ab_ / kUhrBlock) return;
  const size_t i = t.nr % kUhrTeile, stelle = i * kUhrTeil;
  if (!(fehlt_ >> i & 1) || t.n != (blockBytes() - stelle < kUhrTeil ? blockBytes() - stelle : kUhrTeil)) return;
  memcpy(block_ + stelle, t.daten, t.n);
  fehlt_ &= static_cast<uint8_t>(~(1u << i));
  gehoert_ = gefragt_ = ms, versuch_ = 0, kam_ = true;        // solange etwas kommt, fragt sie nicht dazwischen
  if (fehlt_) return;
  if (!fertigerBlock()) return verwirf(ms);
  ab_ += blockBytes();
  if (ab_ < bytes_) return naechster(ms);
  lage_ = Lage::Prueft, ab_ = 0, sha_ = Sha256();  // zurücklesen: Es zählt, was wirklich im Flash steht
}

size_t UhrLader::tick(uint8_t* ziel, const Gruppenschluessel& g, uint32_t ms) {
  if (lage_ == Lage::Prueft) {
    const uint32_t alles = bytes_ - UhrBildKopf::kBytes;
    const size_t n = alles - ab_ < kUhrBlock ? alles - ab_ : kUhrBlock;
    if (!flash_->lies(ab_, block_, n)) { verwirf(ms); return 0; }
    sha_.update(block_, n);
    ab_ += static_cast<uint32_t>(n);
    if (ab_ < alles) return 0;
    uint8_t ist[32];
    sha_.final(ist);
    const bool gut = gleichKonstant(ist, soll_, 32);
    verwirf(ms);                                 // auch wenn der Neustart ausbleibt, nicht gleich noch einmal
    if (gut) flash_->uebernimm(alles);
    return 0;
  }
  if (lage_ != Lage::Laedt) return 0;
  if (ms - gehoert_ >= kStill) { lage_ = Lage::Ruhe; return 0; }
  // Die Teile kommen dicht hintereinander. Ist danach kurz Ruhe, ging der Rest verloren
  const uint32_t warten = kam_ ? 70 : versuch_ < 2 ? 150 : versuch_ < 6 ? 300 : 500;
  if (ms - gefragt_ < warten) return 0;
  gefragt_ = ms, kam_ = false;
  if (versuch_ < 255) ++versuch_;
  UhrHole h;
  h.uhr = uhr_, h.basis = basis_, h.version = neu_, h.block = static_cast<uint16_t>(ab_ / kUhrBlock), h.fehlt = fehlt_;
  return baue(ziel, h, ++nr_, g);
}

// ---------------------------------------------------------------- Basis

MatrixUhren::Uhr* MatrixUhren::such(uint32_t id) {
  for (size_t i = 0; i < n_; ++i) if (u_[i].id == id) return &u_[i];
  return nullptr;
}

bool MatrixUhren::paket(const uint8_t* d, size_t n, uint32_t ms) {
  if (n < kPaketKopf + kPaketMac || u16(d + 6) != kMatrixNetzId) return false;
  if (d[3] == kMatrixHole) {
    UhrHole h;
    Uhr* u;
    if (!ich_ || !lies(d, n, schluessel, h) || h.basis != ich_ || !(u = such(h.uhr)) || h.version != neue()) return true;
    const uint32_t stelle = h.block * static_cast<uint32_t>(kUhrBlock);
    if (stelle >= bytes_) return true;
    if (prozent(*u, ms) != static_cast<int>(stelle * 100ull / bytes_)) ++fassung_;
    // Fragt sie nach, gehen gerade Pakete verloren: Die nächsten Blöcke gehen gleich zweimal hinaus
    if (u->holtMs && u->block == h.block) u->mies = u->mies < 8 ? u->mies + 2 : 8;
    else if (u->mies) --u->mies;
    u->doppelt = u->mies ? h.fehlt : 0;
    u->block = h.block, u->fehlt = h.fehlt, u->stelle = stelle, u->holtMs = ms ? ms : 1;
    return true;
  }
  UhrStand s;
  if (!ich_ || !lies(d, n, schluessel, s)) return true;
  Uhr* u = such(s.uhr);
  if (s.basis != ich_) {                    // sie folgt jetzt einer anderen Basis
    if (u) entferne(s.uhr);
    return true;
  }
  bool anders = false, merken = false;
  if (!u) {
    if (n_ == kMax) {                       // voll: Platz macht nur eine, die nicht mehr da ist
      size_t i = 0;
      while (i < n_ && u_[i].da(ms)) ++i;
      if (i == n_) return true;
      entferne(u_[i].id);
    }
    u = &u_[n_++];
    *u = Uhr();
    u->id = s.uhr;
    u->soll = s.e;
    anders = merken = true;
  }
  anders |= !u->da(ms);
  if (uhrVersion(s.fw) < neue() && prozent(*u, ms) < 0) u->bietet = 1;
  if (u->gesendet && s.frage != u->frage) u->blinken = false, u->zeig = 0;  // angekommen
  u->gehoert = true, u->ms = ms, u->frage = s.frage, u->frei = s.frei, u->laufzeit = s.laufzeit;
  if (strcmp(u->fw, s.fw)) memcpy(u->fw, s.fw, sizeof u->fw), anders = merken = true;
  if (!(u->ist == s.e) || u->ist.neu != s.e.neu) u->ist = s.e, anders = merken = true;
  if (!u->offen) u->soll = s.e;             // an der Uhr selbst geändert
  else if (u->soll == s.e) u->offen = false, anders = merken = true;
  if (!u->offen && !u->blinken && !u->zeig) u->versuche = 0, u->gesendet = 0;
  if (anders) ++fassung_;
  sichern_ |= merken;
  return true;
}

size_t MatrixUhren::tick(uint32_t ms, uint8_t* ziel) {
  for (size_t i = 0; i < n_; ++i) {
    Uhr& u = u_[i];
    // Sonst gälte eine ausgesteckte Uhr nach 49 Tagen kurz wieder als da: Die Millisekunden laufen über
    if (constexpr int32_t kLange = 20 * 86400000; u.gehoert && static_cast<int32_t>(ms - u.ms) > kLange) u.ms = ms - kLange;
    if (u.holtMs && prozent(u, ms) < 0) u.holtMs = 0, u.fehlt = u.doppelt = 0, ++fassung_;
    if (u.bietet) {
      u.bietet = 0;
      if (veraltet(u)) {
        UhrAngebot a;
        a.basis = ich_, a.uhr = u.id, a.version = neu_, a.bytes = bytes_;
        return baue(ziel, a, ++nr_, schluessel);
      }
    }
    if (!(u.offen || u.blinken || u.zeig) || !u.da(ms)) continue;
    if (u.gesendet && ms - u.gesendet < (u.versuche < 10 ? kNochmal : kSelten)) continue;
    if (u.versuche >= 10) u.blinken = false, u.zeig = 0;  // wer jetzt noch blinkt, sucht keiner mehr
    if (!u.offen && !u.blinken && !u.zeig) continue;
    u.gesendet = ms ? ms : 1, ++u.versuche;
    UhrSetze s;
    s.basis = ich_, s.uhr = u.id, s.frage = u.frage, s.e = u.soll, s.blinken = u.blinken, s.zeig = u.zeig;
    return baue(ziel, s, ++nr_, schluessel);
  }
  if (warnFrisch_ && ich_ && (warnNeu_ || ms - warnMs_ >= kWarnAlle)) {
    bool eine = false;
    for (size_t i = 0; i < n_; ++i) eine |= u_[i].ist.neu && u_[i].da(ms);
    if (!eine) return 0;
    warnNeu_ = warnFrisch_ = false, warnMs_ = ms, warn_.basis = ich_;
    return baue(ziel, warn_, ++nr_, schluessel);
  }
  return 0;
}

void MatrixUhren::firmware(uint32_t version, uint32_t bytes) {
  if (version == neu_ && bytes == bytes_) return;
  neu_ = version, bytes_ = bytes;
  for (size_t i = 0; i < n_; ++i) u_[i].holtMs = 0, u_[i].fehlt = u_[i].doppelt = 0, u_[i].bietet = 0;
  ++fassung_;
}
int MatrixUhren::prozent(const Uhr& u, uint32_t ms) const {
  return u.holtMs && bytes_ && ms - u.holtMs < 20000 ? static_cast<int>(u.stelle * 100ull / bytes_) : -1;
}
bool MatrixUhren::holt(uint32_t ms) const {
  for (size_t i = 0; i < n_; ++i) if (prozent(u_[i], ms) >= 0) return true;
  return false;
}
size_t MatrixUhren::teil(uint8_t* ziel, Lies lies, void* wer, uint32_t ms) {
  for (size_t i = 0; i < n_; ++i) {
    Uhr& u = u_[i];
    if (!u.fehlt || prozent(u, ms) < 0) continue;
    size_t t = 0;
    while (!(u.fehlt >> t & 1)) ++t;
    const uint32_t stelle = u.stelle + static_cast<uint32_t>(t * kUhrTeil);
    if (stelle >= bytes_) { u.fehlt = u.doppelt = 0; continue; }
    UhrTeil p;
    uint8_t* d = ziel + kPaketKopf + 6;
    p.n = bytes_ - stelle < kUhrTeil ? bytes_ - stelle : kUhrTeil;
    if (!lies(wer, stelle, d, p.n)) continue;
    u.fehlt &= static_cast<uint8_t>(~(1u << t));
    if (!u.fehlt) u.fehlt = u.doppelt, u.doppelt = 0;
    p.basis = ich_, p.uhr = u.id, p.version = neu_, p.nr = static_cast<uint16_t>(u.block * kUhrTeile + t), p.daten = d;
    return baue(ziel, p, ++nr_, schluessel);
  }
  return 0;
}

bool MatrixUhren::setze(uint32_t id, const UhrEinstellung& e) {
  Uhr* u = such(id);
  if (!u || !e.gueltig()) return false;
  if (u->soll == e && u->soll.neu == e.neu) return true;
  u->soll = e, u->offen = !(u->ist == e), u->versuche = 0, u->gesendet = 0;
  ++fassung_, sichern_ = true;
  return true;
}
bool MatrixUhren::finde(uint32_t id, uint32_t ms) {
  Uhr* u = such(id);
  if (!u || !u->da(ms)) return false;
  u->blinken = true, u->versuche = 0, u->gesendet = 0;
  return true;
}
bool MatrixUhren::zeige(uint32_t id, uint8_t was, uint32_t ms) {
  Uhr* u = such(id);
  if (!u || !was || !u->da(ms) || !u->ist.neu) return false;
  u->zeig = was, u->versuche = 0, u->gesendet = 0;
  return true;
}
bool MatrixUhren::entferne(uint32_t id) {
  Uhr* u = such(id);
  if (!u) return false;
  for (Uhr* e = u_ + --n_; u != e; ++u) *u = u[1];
  ++fassung_, sichern_ = true;
  return true;
}

size_t MatrixUhren::packe(uint8_t* ziel) const {
  uint8_t* p = ziel;
  for (size_t i = 0; i < n_; ++i) {
    const Uhr& u = u_[i];
    w32(p, u.id), memcpy(p + 4, u.fw, kFw), u.ist.packe(p + 20), u.soll.packe(p + 25), p[30] = u.offen;
    p += kSatz;
  }
  // Ältere Fassungen überspringen Sätze mit der Kennung 0. Nach einem Schritt zurück bleibt so alles andere erhalten
  for (size_t i = 0; i < n_; ++i) {
    const Uhr& u = u_[i];
    if (!u.ist.neu && !u.soll.neu) continue;
    memset(p, 0, kSatz);
    w32(p + 4, u.id), p[8] = static_cast<uint8_t>(u.ist.neu | u.soll.neu << 1), u.ist.mehr.packe(p + 9), u.soll.mehr.packe(p + 9 + UhrMehr::kBytes);
    p += kSatz;
  }
  return static_cast<size_t>(p - ziel);
}
void MatrixUhren::lade(const uint8_t* p, size_t n) {
  n_ = 0;
  for (; n >= kSatz; p += kSatz, n -= kSatz) {
    Uhr u;
    u.id = u32(p);
    if (Uhr* v = u.id ? nullptr : such(u32(p + 4))) {
      v->ist.neu = v->ist.mehr.lies(p + 9) && p[8] & 1;
      v->soll.neu = v->soll.mehr.lies(p + 9 + UhrMehr::kBytes) && p[8] & 2;
      continue;
    }
    if (n_ == kMax) continue;
    if (!u.id || such(u.id) || !u.ist.lies(p + 20) || !u.soll.lies(p + 25)) continue;
    memcpy(u.fw, p + 4, kFw);
    u.fw[kFw - 1] = 0;
    u.offen = p[30];
    u_[n_++] = u;
  }
  ++fassung_;
}

}  // namespace tafflyn
