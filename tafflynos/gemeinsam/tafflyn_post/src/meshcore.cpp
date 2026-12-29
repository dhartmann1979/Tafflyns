// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "tafflyn/meshcore.hpp"

#include <algorithm>
#include <cstring>

#include "tafflyn/crypto.hpp"
#include "tafflyn/util.hpp"
#include "ed_25519.h"

#ifdef TAFFLYN_BEARSSL
#include <bearssl_block.h>
#elif defined(ESP_PLATFORM)
#include "mbedtls/aes.h"
#else
#include <openssl/evp.h>
#endif

namespace tafflyn {

namespace {
enum : uint8_t { kText = 2, kAck = 3, kVorstellung = 4, kWeg = 8, kMehrteilig = 10 };
enum : uint8_t { kFlut = 1, kDirekt = 2 };
constexpr size_t kInhaltMax = 184, kWegMax = 64, kBlock = 16, kMac = 2, kNameMax = 31;
constexpr size_t kKontakteMax = 32, kAusgangMax = 16;
constexpr uint32_t kAntwortMs = 200;

// n ist ein Vielfaches von 16
bool aes(bool zu, const uint8_t* k, uint8_t* d, size_t n) {
#ifdef TAFFLYN_BEARSSL
  br_aes_ct_cbcenc_keys e;
  br_aes_ct_cbcdec_keys a;
  if (zu) br_aes_ct_cbcenc_init(&e, k, 16);
  else br_aes_ct_cbcdec_init(&a, k, 16);
  for (size_t i = 0; i < n; i += kBlock) {                 // CBC über einen Block mit Nullen davor ist ECB
    uint8_t iv[kBlock] = {};
    if (zu) br_aes_ct_cbcenc_run(&e, iv, d + i, kBlock);
    else br_aes_ct_cbcdec_run(&a, iv, d + i, kBlock);
  }
  return true;
#elif defined(ESP_PLATFORM)
  mbedtls_aes_context c;
  mbedtls_aes_init(&c);
  bool ok = (zu ? mbedtls_aes_setkey_enc(&c, k, 128) : mbedtls_aes_setkey_dec(&c, k, 128)) == 0;
  for (size_t i = 0; ok && i < n; i += kBlock) ok = mbedtls_aes_crypt_ecb(&c, zu ? MBEDTLS_AES_ENCRYPT : MBEDTLS_AES_DECRYPT, d + i, d + i) == 0;
  mbedtls_aes_free(&c);
  return ok;
#else
  EVP_CIPHER_CTX* c = EVP_CIPHER_CTX_new();
  int l = 0;
  const bool ok = EVP_CipherInit_ex(c, EVP_aes_128_ecb(), nullptr, k, nullptr, zu) == 1 && EVP_CIPHER_CTX_set_padding(c, 0) == 1 &&
                  EVP_CipherUpdate(c, d, &l, d, static_cast<int>(n)) == 1;
  EVP_CIPHER_CTX_free(c);
  return ok;
#endif
}

uint64_t abdruck(const MeshPaket& p) {
  Sha256 h;
  const uint8_t art = p.art();
  h.update(&art, 1);
  h.update(p.inhalt.data(), p.inhalt.size());
  uint8_t o[32];
  h.final(o);
  uint64_t v;
  std::memcpy(&v, o, sizeof v);
  return v;
}

size_t wegBytes(uint8_t l) { return static_cast<size_t>(l & 63) * ((l >> 6) + 1); }

uint32_t ackVon(const uint8_t* klar, size_t n, const MeshKnoten& absender) {
  Sha256 h;
  h.update(klar, n);
  h.update(absender.data(), absender.size());
  uint8_t o[32];
  h.final(o);
  uint32_t a;
  std::memcpy(&a, o, 4);
  return a;
}
}  // namespace

uint16_t loraVorspann(uint8_t sf) { return sf <= 8 ? 32 : 16; }

uint32_t loraLuftzeitMs(const LoraEinstellung& e, size_t bytes) {  // Datenblatt SX1262, 6.1.4, mit Kopf und Prüfsumme
  const uint32_t symbolUs = static_cast<uint32_t>((uint64_t{1000000} << e.sf) / e.bandbreite);
  const int spar = symbolUs >= 16000 ? 2 : 0;
  const int bits = std::max(0, static_cast<int>(8 * bytes) + 16 - 4 * e.sf + 8 + 20);
  const int je = 4 * (e.sf - spar);
  const uint32_t symbole = 8 + static_cast<uint32_t>((bits + je - 1) / je) * e.cr;
  return static_cast<uint32_t>((uint64_t{symbolUs} * (4 * (loraVorspann(e.sf) + symbole) + 17) / 4 + 999) / 1000);
}

bool MeshPaket::lies(const uint8_t* d, size_t n) {
  if (n < 3) return false;
  kopf = d[0];
  size_t i = (kopf & 3) == 0 || (kopf & 3) == 3 ? 5 : 1;    // Bereichskennung überlesen
  if (kopf >> 6 || i >= n) return false;                   // nur Fassung 1
  wegLaenge = d[i++];
  const size_t w = wegBytes(wegLaenge);
  if (wegLaenge >> 6 == 3 || w > kWegMax || i + w >= n || n - i - w > kInhaltMax) return false;
  weg.assign(d + i, d + i + w);
  inhalt.assign(d + i + w, d + n);
  return true;
}

std::vector<uint8_t> MeshPaket::schreib() const {
  std::vector<uint8_t> d{kopf, wegLaenge};
  d.insert(d.end(), weg.begin(), weg.end());
  d.insert(d.end(), inhalt.begin(), inhalt.end());
  return d;
}

bool MeshFunk::saatGut(const std::array<uint8_t, 32>& saat) {
  uint8_t pub[32], geheim[64];
  ed25519_create_keypair(pub, geheim, saat.data());
  return pub[0] != 0 && pub[0] != 0xFF;
}

MeshFunk::MeshFunk(const std::array<uint8_t, 32>& saat) { ed25519_create_keypair(ich_.data(), geheim_.data(), saat.data()); }

void MeshFunk::kontakte(const std::vector<MeshKnoten>& neu) {
  std::vector<Kontakt> k;
  for (const auto& id : neu) {
    if (id == ich_ || k.size() >= kKontakteMax || std::any_of(k.begin(), k.end(), [&](const Kontakt& x) { return x.id == id; })) continue;
    if (const Kontakt* alt = finde(id)) { k.push_back(*alt); continue; }
    Kontakt x;
    x.id = id;
    ed25519_key_exchange(x.geheim.data(), id.data(), geheim_.data());
    if (x.geheim == std::array<uint8_t, 32>{}) continue;   // kein gültiger Schlüssel: Den Tausch könnte jeder nachrechnen
    k.push_back(std::move(x));
  }
  kontakte_ = std::move(k);
}

MeshFunk::Kontakt* MeshFunk::finde(const MeshKnoten& id) {
  for (auto& k : kontakte_) if (k.id == id) return &k;
  for (auto& f : fremde_) if (f.id == id && bereit(f)) return &f;
  return nullptr;
}

void MeshFunk::fremde(bool an, const std::vector<MeshKnoten>& bekannte) {
  fremdeAn_ = an;
  if (!an) return fremde_.clear();
  for (const auto& id : bekannte) merke(id, 0);
}

MeshFunk::Fremder* MeshFunk::merke(const MeshKnoten& id, uint32_t ms) {
  if (id == ich_ || std::any_of(kontakte_.begin(), kontakte_.end(), [&](const Kontakt& k) { return k.id == id; })) return nullptr;
  auto f = std::find_if(fremde_.begin(), fremde_.end(), [&](const Fremder& x) { return x.id == id; });
  if (f == fremde_.end()) {
    if (fremde_.size() >= kFremdeMax) fremde_.erase(std::min_element(fremde_.begin(), fremde_.end(), [](const Fremder& a, const Fremder& b) { return a.ms < b.ms; }));
    fremde_.push_back({});
    f = fremde_.end() - 1;
    f->id = id;
  }
  if (ms) f->ms = ms;
  return &*f;
}

bool MeshFunk::bereit(Fremder& f) {
  if (!f.gerechnet) ed25519_key_exchange(f.geheim.data(), f.id.data(), geheim_.data()), f.gerechnet = true;
  return f.geheim != std::array<uint8_t, 32>{};
}

void MeshFunk::vergissWeg(const MeshKnoten& an) {
  if (Kontakt* k = finde(an)) k->wegBekannt = false;
}

bool MeshFunk::gesehen(const MeshPaket& p) {
  const uint64_t a = abdruck(p);
  if (std::find(gesehen_.begin(), gesehen_.end(), a) != gesehen_.end()) return true;
  gesehen_[gesehenAb_++ % gesehen_.size()] = a;
  return false;
}

std::vector<uint8_t> MeshFunk::packe(const Kontakt& k, const std::vector<uint8_t>& klar) const {
  std::vector<uint8_t> d(2 + kMac + (klar.size() + kBlock - 1) / kBlock * kBlock, 0);
  d[0] = k.id[0];
  d[1] = ich_[0];
  std::memcpy(d.data() + 2 + kMac, klar.data(), klar.size());
  if (!aes(true, k.geheim.data(), d.data() + 2 + kMac, d.size() - 2 - kMac)) return {};
  uint8_t mac[32];
  hmacSha256(k.geheim.data(), k.geheim.size(), d.data() + 2 + kMac, d.size() - 2 - kMac, mac);
  std::memcpy(d.data() + 2, mac, kMac);
  return d;
}

void MeshFunk::hinaus(MeshPaket&& p, uint32_t ab, uint8_t rang) {
  if (p.inhalt.empty() || p.inhalt.size() > kInhaltMax) return;
  gesehen(p);                                              // kommt es als Echo zurück, ist es nicht neu
  if (ausgang_.size() >= kAusgangMax) return;
  ausgang_.push_back({p.schreib(), ab, rang});
}

void MeshFunk::anKontakt(MeshPaket&& p, const Kontakt& k, uint32_t ab, uint8_t rang) {
  p.kopf = static_cast<uint8_t>((p.kopf & ~3) | (k.wegBekannt ? kDirekt : kFlut));
  p.wegLaenge = k.wegBekannt ? k.wegLaenge : 0;
  p.weg = k.wegBekannt ? k.weg : std::vector<uint8_t>();
  hinaus(std::move(p), ab, rang);
}

bool MeshFunk::sende(const MeshKnoten& an, uint32_t zeit, uint8_t versuch, const std::string& t, uint32_t ms, uint32_t& ack, uint32_t& warteMs) {
  const Kontakt* k = finde(an);
  if (!k || t.empty() || t.size() > kMeshText || ausgang_.size() >= kAusgangMax) return false;
  std::vector<uint8_t> klar;
  for (int i = 0; i < 4; ++i) klar.push_back(static_cast<uint8_t>(zeit >> (8 * i)));
  klar.push_back(versuch & 3);
  klar.insert(klar.end(), t.begin(), t.end());
  ack = ackVon(klar.data(), klar.size(), ich_);
  MeshPaket p;
  p.kopf = kText << 2;
  p.inhalt = packe(*k, klar);
  if (p.inhalt.empty()) return false;
  const uint32_t luft = loraLuftzeitMs(lora, 2 + p.inhalt.size() + (k->wegBekannt ? k->weg.size() : 0));
  warteMs = k->wegBekannt ? 500 + (luft * 6 + 250) * ((k->wegLaenge & 63) + 1u) : 500 + luft * 16;  // wie MeshCores eigene App
  anKontakt(std::move(p), *k, ms, 1);
  return true;
}

void MeshFunk::vorstellen(const std::string& name, uint32_t zeit, uint32_t ms, bool weit) {
  MeshPaket p;
  p.kopf = static_cast<uint8_t>(kVorstellung << 2 | (weit ? kFlut : kDirekt));
  std::vector<uint8_t> m(ich_.begin(), ich_.end());
  for (int i = 0; i < 4; ++i) m.push_back(static_cast<uint8_t>(zeit >> (8 * i)));
  std::vector<uint8_t> daten{0x81};                        // Endgerät mit Namen, ohne Standort
  daten.insert(daten.end(), name.begin(), name.begin() + static_cast<long>(std::min(name.size(), kNameMax)));
  std::vector<uint8_t> alles = m;
  alles.insert(alles.end(), daten.begin(), daten.end());
  uint8_t u[64];
  ed25519_sign(u, alles.data(), alles.size(), ich_.data(), geheim_.data());
  p.inhalt = std::move(m);
  p.inhalt.insert(p.inhalt.end(), u, u + sizeof u);
  p.inhalt.insert(p.inhalt.end(), daten.begin(), daten.end());
  hinaus(std::move(p), ms, 3);
}

void MeshFunk::wegZurueck(const Kontakt& k, const MeshPaket& p, uint8_t art, const std::vector<uint8_t>& zusatz, uint32_t ab, bool direkt) {
  std::vector<uint8_t> klar{p.wegLaenge};
  klar.insert(klar.end(), p.weg.begin(), p.weg.end());
  klar.push_back(art);
  if (zusatz.empty()) {
    uint8_t z[4] = {};
    if (zufall) zufall(z, sizeof z);
    klar.insert(klar.end(), z, z + sizeof z);
  } else {
    klar.insert(klar.end(), zusatz.begin(), zusatz.end());
  }
  MeshPaket r;
  r.kopf = kWeg << 2;
  r.inhalt = packe(k, klar);
  if (direkt) return anKontakt(std::move(r), k, ab, 1);
  r.kopf |= kFlut;
  hinaus(std::move(r), ab, 2);
}

void MeshFunk::empfange(const uint8_t* d, size_t n, uint32_t ms) {
  MeshPaket p;
  if (!p.lies(d, n)) return;
  auto quittung = [&](const uint8_t* a, size_t l) {
    uint32_t v;
    if (l < sizeof v || !bestaetigt) return;
    std::memcpy(&v, a, sizeof v);
    bestaetigt(v);
  };
  const auto& i = p.inhalt;
  if (p.art() == kAck) return quittung(i.data(), i.size());  // auch, wenn es noch für andere unterwegs ist: Mehrmals schadet nicht
  if (p.art() == kMehrteilig) {
    if ((i[0] & 15) == kAck) quittung(i.data() + 1, i.size() - 1);
    return;
  }
  if (p.art() == kVorstellung && fremdeAn_) {
    // Schlüssel 32, Zeit 4, Unterschrift 64, dann Angaben wie in funkverkehr.cpp. 1 = ein Endgerät
    if (i.size() < 101 || (i[100] & 15) != 1 || gesehen(p)) return;
    std::vector<uint8_t> m(i.begin(), i.begin() + 36);
    m.insert(m.end(), i.begin() + 100, i.end());
    if (ed25519_verify(i.data() + 36, m.data(), m.size(), i.data()) != 1) return;
    MeshKnoten id;
    std::copy_n(i.begin(), 32, id.begin());
    const size_t ab = 101 + (i[100] & 0x10 ? 8 : 0) + (i[100] & 0x20 ? 2 : 0) + (i[100] & 0x40 ? 2 : 0);
    if (Fremder* f = merke(id, ms | 1); f && i[100] & 0x80 && ab < i.size()) f->name = utf8Sauber(std::string(i.begin() + static_cast<long>(ab), i.end()), 32);
    return;
  }
  if (!p.flut() && p.wegLaenge & 63) return;               // noch auf dem Weg über andere
  if ((p.art() != kText && p.art() != kWeg) || i.size() < 2 + kMac + kBlock || (i.size() - 2 - kMac) % kBlock || i[0] != ich_[0]) return;
  if (gesehen(p)) return;
  for (auto& k : kontakte_) if (k.id[0] == i[1] && lies(k, p, ms, nullptr)) return;
  for (auto& f : fremde_) if (f.id[0] == i[1] && bereit(f) && lies(f, p, ms, &f)) return;
}

bool MeshFunk::lies(Kontakt& k, const MeshPaket& p, uint32_t ms, const Fremder* f) {  // false = nicht von ihm
  const auto& i = p.inhalt;
  uint8_t mac[32];
  hmacSha256(k.geheim.data(), k.geheim.size(), i.data() + 2 + kMac, i.size() - 2 - kMac, mac);
  if (!gleichKonstant(mac, i.data() + 2, kMac)) return false;
  std::vector<uint8_t> klar(i.begin() + 2 + kMac, i.end());
  if (aes(false, k.geheim.data(), klar.data(), klar.size())) inhaltFuerMich(k, p, klar, ms, f);
  return true;
}

void MeshFunk::inhaltFuerMich(Kontakt& k, const MeshPaket& p, std::vector<uint8_t>& klar, uint32_t ms, const Fremder* f) {
  if (p.art() == kWeg) {
    const uint8_t l = klar[0];
    const size_t w = wegBytes(l);
    if (l >> 6 == 3 || w > kWegMax || 1 + w + 1 > klar.size()) return;
    k.wegBekannt = true;
    k.wegLaenge = l;
    k.weg.assign(klar.begin() + 1, klar.begin() + 1 + static_cast<long>(w));
    if ((klar[1 + w] & 15) == kAck && klar.size() >= 2 + w + 4 && bestaetigt) {
      uint32_t v;
      std::memcpy(&v, klar.data() + 2 + w, sizeof v);
      bestaetigt(v);
    }
    if (p.flut()) wegZurueck(k, p, 0xFF, {}, ms + 500, true);
    return;
  }
  if (klar[4] >> 2) return;                                // nur einfacher Text
  const size_t ende = static_cast<size_t>(std::find(klar.begin() + 5, klar.end(), 0) - klar.begin());
  if (ende == 5) return;
  const std::string t(klar.begin() + 5, klar.begin() + static_cast<long>(ende));
  const uint32_t zeit = klar[0] | klar[1] << 8 | klar[2] << 16 | static_cast<uint32_t>(klar[3]) << 24;
  if (f ? !fremd || !fremd(k.id, f->name, zeit, t) : !text || !text(k.id, t)) return;
  const uint32_t a = ackVon(klar.data(), ende, k.id);
  std::vector<uint8_t> ack(6);
  std::memcpy(ack.data(), &a, 4);
  ack[4] = ende + 1 < klar.size() ? klar[ende + 1] : 0;    // hier versteckt MeshCore die Nummer später Versuche
  if (zufall) zufall(&ack[5], 1);
  if (p.flut()) return wegZurueck(k, p, kAck, ack, ms + kAntwortMs, false);
  MeshPaket r;
  r.kopf = kAck << 2;
  r.inhalt = std::move(ack);
  anKontakt(std::move(r), k, ms + kAntwortMs, 0);
}

bool MeshFunk::naechster(uint32_t ms, std::vector<uint8_t>& d) {
  auto b = ausgang_.end();
  for (auto i = ausgang_.begin(); i != ausgang_.end(); ++i)
    if (static_cast<int32_t>(ms - i->ab) >= 0 && (b == ausgang_.end() || i->rang < b->rang)) b = i;
  if (b == ausgang_.end()) return false;
  d = std::move(b->d);
  ausgang_.erase(b);
  return true;
}

}  // namespace tafflyn
