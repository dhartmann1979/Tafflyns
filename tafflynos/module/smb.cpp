// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Nach [MS-SMB2] und [MS-NLMP]. Was von der NAS kommt, wird vor dem Benutzen geprüft
#include "smb.h"

#include <stdio.h>
#include <string.h>

namespace {
enum Befehl : uint16_t { Aushandeln, Sitzung, Abmelden, Baum, BaumWeg, Oeffnen, Schliessen, Lesen = 8, Ordner = 14 };
constexpr uint32_t kMehr = 0xC0000016, kWartet = 0x103, kEnde = 0xC0000011, kKeineMehr = 0x80000006, kKopf = 64;

void s16(uint8_t* p, uint32_t v) { p[0] = static_cast<uint8_t>(v), p[1] = static_cast<uint8_t>(v >> 8); }
void s32(uint8_t* p, uint32_t v) { s16(p, v), s16(p + 2, v >> 16); }
void s64(uint8_t* p, uint64_t v) { s32(p, static_cast<uint32_t>(v)), s32(p + 4, static_cast<uint32_t>(v >> 32)); }
uint32_t l16(const uint8_t* p) { return p[0] | static_cast<uint32_t>(p[1]) << 8; }
uint32_t l32(const uint8_t* p) { return l16(p) | l16(p + 2) << 16; }
uint64_t l64(const uint8_t* p) { return l32(p) | static_cast<uint64_t>(l32(p + 4)) << 32; }

// UTF-8 zu UTF-16. Gibt Bytes zurück, 0 = passt nicht. gross: für Benutzernamen
uint32_t weit(const char* t, uint8_t* z, uint32_t max, bool gross = false) {
  uint32_t n = 0;
  for (const uint8_t* p = reinterpret_cast<const uint8_t*>(t); *p;) {
    int l = *p < 0x80 ? 1 : *p >> 5 == 6 ? 2 : *p >> 4 == 14 ? 3 : *p >> 3 == 30 ? 4 : 1;
    uint32_t c = l == 1 ? *p : *p & (0x7Fu >> l);
    ++p;
    for (; l > 1 && *p >> 6 == 2; --l) c = c << 6 | (*p++ & 63);
    if (gross && ((c >= 'a' && c <= 'z') || (c >= 0xE0 && c <= 0xFE && c != 0xF7))) c -= 32;
    if (n + 4 > max) return 0;
    if (c > 0xFFFF) c -= 0x10000, s16(z + n, 0xD800 | c >> 10), n += 2, c = 0xDC00 | (c & 0x3FF);
    s16(z + n, c), n += 2;
  }
  return n;
}
bool schmal(const uint8_t* p, uint32_t n, char* z, size_t max) {
  size_t k = 0;
  for (uint32_t i = 0; i + 1 < n; i += 2) {
    uint32_t c = l16(p + i);
    if (c >= 0xD800 && c < 0xDC00 && i + 3 < n) { const uint32_t d = l16(p + i + 2); if (d >= 0xDC00 && d < 0xE000) c = 0x10000 + ((c - 0xD800) << 10) + (d - 0xDC00), i += 2; }
    if (!c || c == '/' || c == '\\' || k + 5 > max) return false;
    if (c < 0x80) z[k++] = static_cast<char>(c);
    else {
      const int l = c < 0x800 ? 2 : c < 0x10000 ? 3 : 4;
      for (int q = l - 1; q; --q) z[k + static_cast<size_t>(q)] = static_cast<char>(0x80 | (c & 63)), c >>= 6;
      z[k] = static_cast<char>((l == 2 ? 0xC0 : l == 3 ? 0xE0 : 0xF0) | c), k += static_cast<size_t>(l);
    }
  }
  z[k] = 0;
  return k;
}

// MD4 braucht nur noch NTLM, BearSSL bringt es nicht mit
void md4(const uint8_t* d, uint32_t n, uint8_t* z) {
  uint32_t a = 0x67452301, b = 0xEFCDAB89, c = 0x98BADCFE, e = 0x10325476;
  uint8_t bl[64];
  const auto dreh = [](uint32_t v, int s) { return v << s | v >> (32 - s); };
  const uint32_t bloecke = (n + 8) / 64 + 1;
  for (uint32_t i = 0; i < bloecke; ++i) {
    const uint32_t ab = i * 64, da = ab >= n ? 0 : n - ab > 64 ? 64 : n - ab;
    memset(bl, 0, 64);
    if (da) memcpy(bl, d + ab, da);
    if (da < 64 && ab <= n) bl[da] = 0x80;
    if (i == bloecke - 1) s32(bl + 56, n * 8);
    uint32_t x[16], v[4] = {a, b, c, e};
    for (int k = 0; k < 16; ++k) x[k] = l32(bl + 4 * k);
    static const uint8_t folge[3][16] = {{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15}, {0, 4, 8, 12, 1, 5, 9, 13, 2, 6, 10, 14, 3, 7, 11, 15}, {0, 8, 4, 12, 2, 10, 6, 14, 1, 9, 5, 13, 3, 11, 7, 15}};
    static const uint8_t schub[3][4] = {{3, 7, 11, 19}, {3, 5, 9, 13}, {3, 9, 11, 15}};
    for (int r = 0; r < 3; ++r) for (int k = 0; k < 16; ++k) {
      uint32_t* w[4];
      for (int q = 0; q < 4; ++q) w[q] = &v[(q + 16 - k) & 3];
      const uint32_t B = *w[1], C = *w[2], D = *w[3], f = r == 0 ? (B & C) | (~B & D) : r == 1 ? (B & C) | (B & D) | (C & D) : B ^ C ^ D;
      *w[0] = dreh(*w[0] + f + x[folge[r][k]] + (r == 0 ? 0 : r == 1 ? 0x5A827999 : 0x6ED9EBA1), schub[r][k & 3]);
    }
    a += v[0], b += v[1], c += v[2], e += v[3];
  }
  s32(z, a), s32(z + 4, b), s32(z + 8, c), s32(z + 12, e);
}
struct Teil { const void* d; size_t n; };
void hmac(const br_hash_class* art, const uint8_t* k, size_t kn, const Teil* t, int teile, uint8_t* z) {
  br_hmac_key_context s;
  br_hmac_context h;
  br_hmac_key_init(&s, art, k, kn), br_hmac_init(&h, &s, 0);
  for (int i = 0; i < teile; ++i) br_hmac_update(&h, t[i].d, t[i].n);
  br_hmac_out(&h, z);
}
void cmac(const uint8_t* k, const uint8_t* m, uint32_t n, uint8_t* z) {  // AES-128-CMAC, n > 0
  br_aes_small_ctrcbc_keys c;
  br_aes_small_ctrcbc_init(&c, k, 16);
  uint8_t sub[16] = {}, null[16] = {}, l[16] = {};
  br_aes_small_ctrcbc_mac(&c, sub, null, 16);
  const uint32_t voll = (n - 1) / 16 * 16, rest = n - voll;
  for (int mal = 0; mal < (rest == 16 ? 1 : 2); ++mal) {
    const bool u = sub[0] & 0x80;
    for (int i = 0; i < 16; ++i) sub[i] = static_cast<uint8_t>(sub[i] << 1 | (i < 15 ? sub[i + 1] >> 7 : 0));
    if (u) sub[15] ^= 0x87;
  }
  memcpy(l, m + voll, rest);
  if (rest < 16) l[rest] = 0x80;
  for (int i = 0; i < 16; ++i) l[i] ^= sub[i];
  memset(z, 0, 16);
  if (voll) br_aes_small_ctrcbc_mac(&c, z, m, voll);
  br_aes_small_ctrcbc_mac(&c, z, l, 16);
}
// Ein ASN.1-Feld um etwas herum, das schon ab z + 4 steht. Immer mit langer Längenangabe, dann verschiebt sich nichts
uint32_t huelle(uint8_t* z, uint8_t art, uint32_t n) { z[0] = art, z[1] = 0x82, z[2] = static_cast<uint8_t>(n >> 8), z[3] = static_cast<uint8_t>(n); return n + 4; }
const uint8_t kNtlm[] = {'N', 'T', 'L', 'M', 'S', 'S', 'P', 0};
constexpr uint32_t kFlaggen = 0x00000001 | 0x4 | 0x10 | 0x200 | 0x8000 | 0x80000 | 0x800000 | 0x20000000;  // Unicode, Ziel, Unterschrift, NTLM, immer, erweitert, Zielangaben, 128 Bit
}  // namespace

const char* Smb::text(Lage l) {
  switch (l) {
    case Lage::Gut: return "";
    case Lage::Netz: return "Die NAS ist nicht erreichbar. Ist sie eingeschaltet, und stimmt die Adresse?";
    case Lage::Anmeldung: return "Benutzer oder Passwort stimmen nicht.";
    case Lage::Freigabe: return "Diese Freigabe gibt es dort nicht, oder der Benutzer darf sie nicht sehen.";
    case Lage::Verboten: return "Der Benutzer darf diese Freigabe nicht öffnen, oder sie verlangt SMB-Verschlüsselung. Die kann TafflynOS nicht.";
    case Lage::Alt: return "Die NAS spricht keine passende Fassung von SMB. Erlaube dort SMB 2 oder SMB 3.0.";
    case Lage::Geheim: return "Die Freigabe verlangt SMB-Verschlüsselung. Das kann TafflynOS nicht, stelle sie dort auf „optional“.";
    case Lage::Weg: return "Diesen Ordner gibt es in der Freigabe nicht.";
    case Lage::Kaputt: break;
  }
  return "Die NAS hat unverständlich geantwortet.";
}
bool SmbZiel::lies(const char* p) {
  char t[340];
  if (!strncmp(p, "smb:", 4)) p += 4;
  while (*p == ' ') ++p;
  if (strlen(p) >= sizeof t) return false;
  strcpy(t, p);
  for (char* q = t; *q; ++q) if (*q == '\\') *q = '/';
  size_t n = strlen(t);
  while (n && (t[n - 1] == '/' || t[n - 1] == ' ')) t[--n] = 0;
  char* h = t;
  while (*h == '/') ++h;
  char* f = strchr(h, '/');
  if (!f || f == h || !f[1] || f[1] == '/') return false;
  *f++ = 0;
  char* o = strchr(f, '/');
  if (o) { *o++ = 0; while (*o == '/') ++o; }
  if (strlen(h) >= sizeof host || strlen(f) >= sizeof freigabe || (o && strlen(o) >= sizeof ordner)) return false;
  for (const char* q = h; *q; ++q) if (!((*q >= '0' && *q <= '9') || (*q >= 'a' && *q <= 'z') || (*q >= 'A' && *q <= 'Z') || *q == '.' || *q == '-' || *q == '_')) return false;
  strcpy(host, h), strcpy(freigabe, f), strcpy(ordner, o ? o : "");
  return true;
}

uint8_t* Smb::anfang(uint16_t b, uint32_t n) {
  if (kKopf + n > kSenden - 4) return nullptr;
  memset(s_, 0, 4 + kKopf + n);
  uint8_t* k = s_ + 4;
  memcpy(k, "\xFESMB", 4), s16(k + 4, 64), s16(k + 6, dialekt_ > 0x0202), s16(k + 12, b), s16(k + 14, 32);
  s64(k + 24, nr_), s32(k + 36, b == Baum ? 0 : baum_), s64(k + 40, sitzung_);
  befehl_ = b;
  return k + kKopf;
}
void Smb::unterschreibe(uint8_t* m, uint32_t n) {
  uint8_t h[32];
  s32(m + 16, l32(m + 16) | 8), memset(m + 48, 0, 16);
  const Teil t{m, n};
  if (dialekt_ >= 0x0300) cmac(schluessel_, m, n, h); else hmac(&br_sha256_vtable, schluessel_, 16, &t, 1, h);
  memcpy(m + 48, h, 16);
}
bool Smb::genau(uint8_t* z, uint32_t n, uint32_t ab, uint32_t frist) {
  while (n) {
    const int k = netz_.lies(z, static_cast<int>(n));
    if (k > 0) { z += k, n -= static_cast<uint32_t>(k); continue; }
    if (!netz_.verbunden() || plattform::ms() - ab > frist) return false;
    plattform::warte(1);
  }
  return true;
}
bool Smb::ruf(uint32_t n, uint32_t* status, uint32_t frist) {
  if (!p_) p_ = new uint8_t[kPlatz];
  n += kKopf;
  s_[0] = 0, s_[1] = static_cast<uint8_t>(n >> 16), s_[2] = static_cast<uint8_t>(n >> 8), s_[3] = static_cast<uint8_t>(n);
  if (signiert_) unterschreibe(s_ + 4, n);
  const uint32_t ab = static_cast<uint32_t>(plattform::ms());
  const auto weg = [&](Lage l) { netz_.trenne(), baum_ = 0; return scheitere(l); };
  while (!netz_.schreibe(s_, static_cast<int>(n + 4))) { if (!netz_.verbunden() || plattform::ms() - ab > frist) return weg(Lage::Netz); plattform::warte(5); }
  for (;;) {
    uint8_t k[4];
    if (!genau(k, 4, ab, frist)) return weg(Lage::Netz);
    n_ = static_cast<uint32_t>(k[1]) << 16 | static_cast<uint32_t>(k[2]) << 8 | k[3];
    if (k[0] || n_ < kKopf + 2 || n_ > kPlatz) return weg(Lage::Kaputt);
    if (!genau(p_, n_, ab, frist)) return weg(Lage::Netz);
    if (!memcmp(p_, "\xFDSMB", 4)) return weg(Lage::Geheim);
    if (!memcmp(p_, "\xFFSMB", 4)) return weg(Lage::Alt);
    if (memcmp(p_, "\xFESMB", 4) || l16(p_ + 4) != 64) return weg(Lage::Kaputt);
    if (l64(p_ + 24) != nr_ || l16(p_ + 12) != befehl_ || l32(p_ + 8) == kWartet) continue;  // fremde Meldung oder „dauert noch“
    break;
  }
  ++nr_;
  *status = l32(p_ + 8);
  return true;
}
void Smb::trenne() { netz_.trenne(); baum_ = 0, sitzung_ = 0, nr_ = 0, dialekt_ = 0, signiert_ = false; }

bool Smb::anmelden(const SmbZiel& z) {
  uint32_t st;
  const char* nutzer = z.nutzer;
  char bereich[64] = "";  // „BEREICH\name“
  if (const char* q = strchr(nutzer, '\\')) { snprintf(bereich, sizeof bereich, "%.*s", static_cast<int>(q - nutzer), nutzer); nutzer = q + 1; }
  if (!*nutzer) nutzer = "guest";
  // Erste Runde: NegTokenInit mit NTLM als einzigem Verfahren
  uint8_t* b = anfang(Sitzung, 24 + 100);
  static const uint8_t oid[] = {6, 6, 0x2B, 6, 1, 5, 5, 2}, mech[] = {0xA0, 0x0E, 0x30, 0x0C, 6, 0x0A, 0x2B, 6, 1, 4, 1, 0x82, 0x37, 2, 2, 0x0A};
  uint8_t* g = b + 24;  // 0x60 { oid, A0 { 30 { mech, A2 { 04 { ntlm }}}}}
  uint8_t* i = g + 4 + sizeof oid + 8 + sizeof mech + 8;
  memcpy(i, kNtlm, 8), s32(i + 8, 1), s32(i + 12, kFlaggen);
  uint32_t n = 32;
  n = huelle(i - 4, 4, n), n = huelle(i - 8, 0xA2, n);
  memcpy(i - 8 - sizeof mech, mech, sizeof mech), n += sizeof mech;
  n = huelle(i - 12 - sizeof mech, 0x30, n), n = huelle(i - 16 - sizeof mech, 0xA0, n);
  memcpy(g + 4, oid, sizeof oid), n = huelle(g, 0x60, n + sizeof oid);
  s16(b, 25), b[3] = 1, s16(b + 12, kKopf + 24), s16(b + 14, n);
  if (!ruf(24 + n, &st)) return false;
  if (st != kMehr || n_ < kKopf + 8) return scheitere(st == 0 ? Lage::Kaputt : Lage::Anmeldung);
  sitzung_ = l64(p_ + 40);
  // Antwort: die Aufgabe steckt irgendwo im NegTokenResp
  const uint8_t* c = nullptr;
  for (uint32_t k = kKopf + 8; k + 48 <= n_; ++k) if (!memcmp(p_ + k, kNtlm, 8) && l32(p_ + k + 8) == 2) { c = p_ + k; break; }
  if (!c) return scheitere(Lage::Kaputt);
  const uint32_t rest = n_ - static_cast<uint32_t>(c - p_), an = l16(c + 40), ao = l32(c + 44);
  if (an > 1000 || ao > rest || an > rest - ao) return scheitere(Lage::Kaputt);
  static uint8_t info[1100];  // die Verbindung gehört einer Aufgabe, und bis zum nächsten ruf wartet hier nichts
  uint8_t aufgabe[8], zeit[8] = {}, w[260], nt[16], v2[16], proof[16], basis[16], meine[8];
  memcpy(aufgabe, c + 24, 8);
  for (uint32_t k = 0; k + 4 <= an;) { const uint8_t* f = c + ao + k; const uint32_t art = l16(f), l = l16(f + 2); if (!art || k + 4 + l > an) break; if (art == 7 && l == 8) memcpy(zeit, f + 4, 8); k += 4 + l; }
  if (!l64(zeit)) s64(zeit, (static_cast<uint64_t>(plattform::uhrzeit()) + 11644473600ull) * 10000000ull);
  plattform::zufall(meine, 8);
  md4(w, weit(z.passwort, w, sizeof w), nt);
  uint32_t wn = weit(nutzer, w, 128, true);
  wn += weit(bereich, w + wn, sizeof w - wn);
  { const Teil t{w, wn}; hmac(&br_md5_vtable, nt, 16, &t, 1, v2); }
  memset(info, 0, 28), info[0] = info[1] = 1, memcpy(info + 8, zeit, 8), memcpy(info + 16, meine, 8), memcpy(info + 28, c + ao, an), memset(info + 28 + an, 0, 4);
  const uint32_t in = 28 + an + 4;
  { const Teil t[2] = {{aufgabe, 8}, {info, in}}; hmac(&br_md5_vtable, v2, 16, t, 2, proof); }
  { const Teil t{proof, 16}; hmac(&br_md5_vtable, v2, 16, &t, 1, basis); }
  // Zweite Runde: NegTokenResp mit der Lösung
  b = anfang(Sitzung, 24 + 16 + 72 + 24 + 16 + in + 128 + 128 + 40);
  if (!b) return scheitere(Lage::Kaputt);
  g = b + 24, i = g + 16;  // A1 { 30 { A2 { 04 { ntlm }}}}
  memcpy(i, kNtlm, 8), s32(i + 8, 3), s32(i + 60, kFlaggen);
  uint32_t o = 64;
  const auto feld = [&](uint32_t wo, uint32_t l) { s16(i + wo, l), s16(i + wo + 2, l), s32(i + wo + 4, o), o += l; };
  feld(28, weit(bereich, i + o, 128)), feld(36, weit(nutzer, i + o, 128)), feld(44, weit("TafflynOS", i + o, 40));
  feld(12, 24);  // LM bleibt null
  memcpy(i + o, proof, 16), memcpy(i + o + 16, info, in), feld(20, 16 + in);
  feld(52, 0);
  n = huelle(i - 4, 4, o), n = huelle(i - 8, 0xA2, n), n = huelle(i - 12, 0x30, n), n = huelle(i - 16, 0xA1, n);
  s16(b, 25), b[3] = 1, s16(b + 12, kKopf + 24), s16(b + 14, n);
  if (!ruf(24 + n, &st)) return false;
  if (st) return scheitere(st == 0xC0000022 && dialekt_ >= 0x0300 ? Lage::Geheim : Lage::Anmeldung);  // verboten, obwohl das Passwort stimmt: So lehnt Samba ab, wenn Verschlüsselung Pflicht ist
  const uint32_t art = l16(p_ + kKopf + 2);
  if (art & 4) return scheitere(Lage::Geheim);
  if (art & 3) return true;  // Gast: keine Unterschrift
  memcpy(schluessel_, basis, 16);
  if (dialekt_ >= 0x0300) {
    static const uint8_t eins[4] = {0, 0, 0, 1}, laenge[4] = {0, 0, 0, 128}, null = 0;
    const Teil t[5] = {{eins, 4}, {"SMB2AESCMAC", 12}, {&null, 1}, {"SmbSign", 8}, {laenge, 4}};
    uint8_t h[32];
    hmac(&br_sha256_vtable, basis, 16, t, 5, h), memcpy(schluessel_, h, 16);
  }
  signiert_ = true;
  return true;
}
bool Smb::verbinde(const SmbZiel& z, uint16_t port) {
  uint32_t st;
  trenne();
  lage_ = Lage::Gut;
  if (!netz_.verbinde(z.host, port)) return scheitere(Lage::Netz);
  uint8_t* b = anfang(Aushandeln, 36 + 8);
  static const uint16_t kann[] = {0x0202, 0x0210, 0x0300, 0x0302};
  s16(b, 36), s16(b + 2, 4), s16(b + 4, 1), plattform::zufall(b + 12, 16);
  for (int i = 0; i < 4; ++i) s16(b + 36 + 2 * i, kann[i]);
  const auto weg = [&](Lage l) { trenne(); return scheitere(l); };
  if (!ruf(44, &st)) return lage_ == Lage::Netz && nr_ == 0 ? weg(Lage::Alt) : false;  // manche legen bei fremden Fassungen einfach auf
  if (st || n_ < kKopf + 64) return weg(Lage::Alt);
  dialekt_ = static_cast<uint16_t>(l16(p_ + kKopf + 4)), lesen_ = l32(p_ + kKopf + 32);
  if (dialekt_ < 0x0202 || dialekt_ > 0x0302) return weg(Lage::Alt);
  if (lesen_ > kStueck) lesen_ = kStueck;
  if (lesen_ < 4096) return weg(Lage::Kaputt);
  if (!anmelden(z)) { const Lage l = lage_; return weg(l); }
  char pfad[160];
  snprintf(pfad, sizeof pfad, "\\\\%s\\%s", z.host, z.freigabe);
  b = anfang(Baum, 8 + 330);
  const uint32_t n = weit(pfad, b + 8, 330);
  s16(b, 9), s16(b + 4, kKopf + 8), s16(b + 6, n);
  if (!ruf(8 + n, &st)) return false;
  if (st || n_ < kKopf + 16) return weg(st == 0xC0000022 ? Lage::Verboten : Lage::Freigabe);
  if (l32(p_ + kKopf + 4) & 0x8000) return weg(Lage::Geheim);
  baum_ = l32(p_ + 36);
  return baum_ || weg(Lage::Kaputt);
}
bool Smb::oeffne(const char* pfad, Datei* d, bool ordner) {
  uint32_t st;
  d->offen = false;
  if (!da()) return scheitere(Lage::Netz);
  uint8_t* b = anfang(Oeffnen, 56 + 1600);
  const uint32_t n = weit(pfad, b + 56, 1600);
  if (*pfad && !n) return scheitere(Lage::Weg);
  for (uint32_t i = 0; i < n; i += 2) if (l16(b + 56 + i) == '/') b[56 + i] = '\\';
  s16(b, 57), s32(b + 4, 2), s32(b + 24, ordner ? 0x00100081 : 0x00120089), s32(b + 32, 7), s32(b + 36, 1), s32(b + 40, ordner ? 1 : 0x40), s16(b + 44, kKopf + 56), s16(b + 46, n);
  if (!ruf(56 + (n ? n : 1), &st)) return false;
  if (st) return scheitere(Lage::Weg);
  if (n_ < kKopf + 80) return scheitere(Lage::Kaputt);
  d->groesse = l64(p_ + kKopf + 48), memcpy(d->id, p_ + kKopf + 64, 16), d->offen = true, lage_ = Lage::Gut;
  return true;
}
int Smb::lies(Datei& d, uint64_t ab, void* z, uint32_t n) {
  uint32_t st, da_ = 0;
  if (!d.offen || !da()) return scheitere(Lage::Netz), -1;
  while (da_ < n && ab < d.groesse) {
    const uint32_t will = n - da_ < lesen_ ? n - da_ : lesen_;
    uint8_t* b = anfang(Lesen, 49);
    s16(b, 49), b[2] = 0x50, s32(b + 4, will), s64(b + 8, ab), memcpy(b + 16, d.id, 16);
    if (!ruf(49, &st)) return -1;
    if (st == kEnde) break;
    const uint32_t wo = p_[kKopf + 2], k = n_ >= kKopf + 16 ? l32(p_ + kKopf + 4) : 0;
    if (st || !k || k > will || wo > n_ || k > n_ - wo) return scheitere(Lage::Kaputt), -1;
    memcpy(static_cast<uint8_t*>(z) + da_, p_ + wo, k), da_ += k, ab += k;
  }
  return static_cast<int>(da_);
}
void Smb::schliesse(Datei& d) {
  uint32_t st;
  if (!d.offen) return;
  d.offen = false;
  if (!da()) return;
  const Lage alt = lage_;
  uint8_t* b = anfang(Schliessen, 24);
  s16(b, 24), memcpy(b + 8, d.id, 16);
  if (ruf(24, &st)) lage_ = alt;
}
bool Smb::Liste::naechster(Eintrag* e) {
  while (!ende_) {
    if (ab_ >= n_) {
      uint32_t st;
      if (!d_.offen || !s_.da()) { ende_ = true; return s_.scheitere(Lage::Netz); }
      uint8_t* b = s_.anfang(Ordner, 34);
      s16(b, 33), b[2] = 1, b[3] = erstes_, memcpy(b + 8, d_.id, 16), s16(b + 24, kKopf + 32), s16(b + 26, 2), s32(b + 28, s_.lesen_ < 32768 ? s_.lesen_ : 32768), b[32] = '*';
      erstes_ = false;
      if (!s_.ruf(34, &st)) { ende_ = true; return false; }
      if (st == kKeineMehr || st == 0xC000000F) { ende_ = true, s_.lage_ = Lage::Gut; return false; }
      const uint32_t wo = l16(s_.p_ + kKopf + 2), n = s_.n_ >= kKopf + 8 ? l32(s_.p_ + kKopf + 4) : 0;
      if (st || n < 64 || n > 32768 || wo > s_.n_ || n > s_.n_ - wo) { ende_ = true; return s_.scheitere(Lage::Kaputt); }
      if (!p_) p_ = new uint8_t[32768];
      memcpy(p_, s_.p_ + wo, n), n_ = n, ab_ = 0;
    }
    const uint8_t* f = p_ + ab_;
    const uint32_t rest = n_ - ab_;
    if (rest < 64) { ende_ = true; return s_.scheitere(Lage::Kaputt); }
    const uint32_t weiter = l32(f), l = l32(f + 60);
    if (l > rest - 64 || (weiter && (weiter < 64 || weiter > rest))) { ende_ = true; return s_.scheitere(Lage::Kaputt); }
    ab_ = weiter ? ab_ + weiter : n_;
    if (!schmal(f + 64, l, e->name, sizeof e->name) || !strcmp(e->name, ".") || !strcmp(e->name, "..")) continue;
    e->groesse = l64(f + 40), e->zeit = l64(f + 24), e->ordner = l32(f + 56) & 0x10;
    if (l32(f + 56) & 0x400) continue;  // Verweise könnten im Kreis führen
    s_.lage_ = Lage::Gut;
    return true;
  }
  return false;
}
