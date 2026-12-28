// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "tafflyn/postamt.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "tafflyn/crypto.hpp"
#include "tafflyn/serial.hpp"
#include "tafflyn/util.hpp"
#include "tafflyn/x25519.hpp"

namespace tafflyn {

namespace {
constexpr uint8_t kFassung = 1, kKlarFassung = 1;
constexpr uint32_t kMin = 60000, kTagS = 86400;
constexpr uint32_t kPausen[] = {1 * kMin, 5 * kMin, 15 * kMin, 60 * kMin, 360 * kMin};  // wenn ein Päckchen gescheitert ist
constexpr uint32_t kStill = 30 * kMin;                     // der Postweg versucht es selbst eine Weile
constexpr uint32_t kFragen[] = {3 * kMin, 15 * kMin, 60 * kMin, 360 * kMin};  // Empfänger: Teile fehlen
constexpr uint8_t kAnhang = 1, kKannBeilage = 1;
constexpr size_t kSendungenMax = 40, kNameMax = 24;

template <size_t N> uint32_t pause(const uint32_t (&p)[N], uint8_t stufe) { return p[std::min<size_t>(stufe, N - 1)]; }
bool vorbei(uint32_t ms, uint32_t wann) { return static_cast<int32_t>(ms - wann) >= 0; }
uint32_t zeitVon(uint64_t nr) { return static_cast<uint32_t>(nr); }

std::string nrText(uint64_t nr) {
  char b[20];
  std::snprintf(b, sizeof b, "%08x%08x", static_cast<unsigned>(nr >> 32), static_cast<unsigned>(nr));
  return b;
}
bool nrLesen(const std::string& s, uint64_t& nr) {
  if (s.size() != 16) return false;
  nr = 0;
  for (char c : s) {
    const int w = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
    if (w < 0) return false;
    nr = nr << 4 | static_cast<uint64_t>(w);
  }
  return true;
}

Siegelschluessel freundSchluessel(const std::array<uint8_t, 32>& geheim, const std::array<uint8_t, 32>& ich, const std::array<uint8_t, 32>& du) {
  uint8_t s[32];
  x25519(s, geheim.data(), du.data());
  Siegelschluessel k{};
  if (std::all_of(s, s + 32, [](uint8_t b) { return b == 0; })) return k;
  HmacSha256 h(s, sizeof s);
  h.update("alf-freund-1", 13);
  h.update(std::min(ich, du).data(), 32);
  h.update(std::max(ich, du).data(), 32);
  h.final(k.data());
  return k;
}
}  // namespace

std::string postwegCode(uint32_t modul, const std::array<uint8_t, 32>& k) {
  std::vector<uint8_t> d;
  for (int i = 24; i >= 0; i -= 8) d.push_back(static_cast<uint8_t>(modul >> i));
  d.insert(d.end(), k.begin(), k.end());
  Sha256 h;
  uint8_t p[32];
  h.update(d.data(), d.size());
  h.final(p);
  d.insert(d.end(), p, p + 4);
  return codeText(kPostwegCode, d);
}

uint32_t PostFreund::pruefzahl() const {
  uint8_t h[32];
  hmacSha256(k.data(), k.size(), reinterpret_cast<const uint8_t*>("pruefzahl"), 9, h);
  return (static_cast<uint32_t>(h[0]) << 24 | static_cast<uint32_t>(h[1]) << 16 | static_cast<uint32_t>(h[2]) << 8 | h[3]) % 1000000;
}

const char* postLageText(PostBrief::Lage l) {
  static const char* const t[] = {"wartet", "unterwegs", "zugestellt", "gescheitert", "neu", "gelesen"};
  static_assert(sizeof t / sizeof *t == static_cast<size_t>(PostBrief::Lage::Count));
  return t[static_cast<size_t>(l)];
}

// ---------------------------------------------------------------- Aufheben

std::vector<uint8_t> Postamt::packen() const {
  std::vector<uint8_t> d;
  Writer w(d);
  w.u8(kFassung);
  w.bytes(geheim_.data(), 32);
  w.u32(letzteZeit_);
  w.u8(static_cast<uint8_t>(freunde_.size()));
  for (const auto& f : freunde_) {
    w.bytes(f.pub.data(), 32);
    w.bytes(f.knoten.data(), 32);
    w.str(f.name);
    w.u8(f.gemeldet);
    w.u8(static_cast<uint8_t>(f.tafflyns.size()));
    for (const auto& t : f.tafflyns) w.u32(t.id), w.str(t.name);
  }
  w.u16(static_cast<uint16_t>(briefe_.size()));
  for (const auto& b : briefe_) {
    w.u64(b.nr);
    w.u32(b.freund);
    w.u32(b.von);
    w.u32(b.an);
    w.u32(b.zeit);
    w.u8(static_cast<uint8_t>(b.lage));
    w.str(b.text);
  }
  w.u8(static_cast<uint8_t>(std::count_if(sendungen_.begin(), sendungen_.end(), [](const Sendung& s) { return s.art != Art::Quittung; })));
  for (const auto& s : sendungen_) {
    if (s.art == Art::Quittung) continue;                  // fragt drüben jemand noch einmal, gibt es eine neue
    w.u64(s.nr);
    w.u32(s.freund);
    w.u8(static_cast<uint8_t>(s.art));
    w.u8(s.versuch);
    w.u8(s.stufe);
    w.u8(s.da);
    w.u16(static_cast<uint16_t>(s.d.size()));
    w.bytes(s.d.data(), s.d.size());
  }
  w.u8(static_cast<uint8_t>(halbe_.size()));
  for (const auto& h : halbe_) {
    w.u64(h.nr);
    w.u32(h.freund);
    w.u8(h.anzahl);
    w.u8(h.da);
    w.u8(static_cast<uint8_t>(h.letzter));
    w.bytes(h.d.data(), h.d.size());                       // immer anzahl * kNutz
  }
  w.u8(static_cast<uint8_t>(gesehen_.size()));
  for (uint64_t n : gesehen_) w.u64(n);
  // Anhang seit den Brieffreunden. Ältere Firmware liest nur bis hierher
  w.u8(kAnhang);
  w.u8(tauschen_);
  for (const auto& f : freunde_) w.u8(f.kann);
  w.u8(static_cast<uint8_t>(std::count_if(briefe_.begin(), briefe_.end(), [](const PostBrief& b) { return !b.beilage.empty(); })));
  for (const auto& b : briefe_) {
    if (b.beilage.empty()) continue;
    w.u64(b.nr);
    w.u8(static_cast<uint8_t>(b.beilage.size()));
    w.bytes(b.beilage.data(), b.beilage.size());
  }
  w.u8(static_cast<uint8_t>(anfragen_.size()));
  for (const auto& a : anfragen_) {
    w.bytes(a.pub.data(), 32);
    w.bytes(a.knoten.data(), 32);
    w.str(a.durch);
    w.u8(static_cast<uint8_t>(a.tafflyns.size()));
    for (const auto& t : a.tafflyns) w.u32(t.id), w.str(t.name);
  }
  w.u8(static_cast<uint8_t>(abgelehnt_.size()));
  for (const auto& a : abgelehnt_) w.bytes(a.data(), 32);
  funkfreunde.packen(w);
  w.u32(crc32(d.data(), d.size()));
  return d;
}

bool Postamt::laden(const std::vector<uint8_t>& d) {
  if (d.size() < 40) return false;
  Reader ende(d.data() + d.size() - 4, 4);
  if (ende.u32() != crc32(d.data(), d.size() - 4)) return false;
  Reader r(d.data(), d.size() - 4);
  if (r.u8() != kFassung) return false;
  r.bytes(geheim_.data(), 32);
  x25519Basis(pub_.data(), geheim_.data());
  letzteZeit_ = r.u32();
  for (int n = r.u8(); n > 0 && r.ok(); --n) {
    PostFreund f;
    r.bytes(f.pub.data(), 32);
    r.bytes(f.knoten.data(), 32);
    f.name = r.str();
    f.gemeldet = r.u8();
    for (int t = r.u8(); t > 0 && r.ok(); --t) {
      PostTafflyn x;
      x.id = r.u32();
      x.name = r.str();
      f.tafflyns.push_back(std::move(x));
    }
    if (!r.ok()) break;
    f.k = freundSchluessel(geheim_, pub_, f.pub);
    freunde_.push_back(std::move(f));
  }
  for (int n = r.u16(); n > 0 && r.ok(); --n) {
    PostBrief b;
    b.nr = r.u64();
    b.freund = r.u32();
    b.von = r.u32();
    b.an = r.u32();
    b.zeit = r.u32();
    b.lage = static_cast<PostBrief::Lage>(std::min<uint8_t>(r.u8(), static_cast<uint8_t>(PostBrief::Lage::Gelesen)));
    b.text = r.str();
    if (r.ok()) briefe_.push_back(std::move(b));
  }
  for (int n = r.u8(); n > 0 && r.ok(); --n) {
    Sendung s;
    s.nr = r.u64();
    s.freund = r.u32();
    s.art = static_cast<Art>(r.u8());
    s.versuch = r.u8();
    s.stufe = r.u8();
    s.da = r.u8();
    s.d.resize(std::min<size_t>(r.u16(), r.remaining()));
    r.bytes(s.d.data(), s.d.size());
    if (r.ok() && !s.d.empty()) sendungen_.push_back(std::move(s));
  }
  for (int n = r.u8(); n > 0 && r.ok(); --n) {
    Halb h;
    h.nr = r.u64();
    h.freund = r.u32();
    h.anzahl = r.u8();
    h.da = r.u8();
    h.letzter = r.u8();
    h.d.resize(std::min<size_t>(h.anzahl * kNutz, r.remaining()));
    r.bytes(h.d.data(), h.d.size());
    if (r.ok()) halbe_.push_back(std::move(h));
  }
  for (int n = r.u8(); n > 0 && r.ok(); --n) gesehen_.push_back(r.u64());
  if (!r.ok()) return false;
  if (r.remaining()) ladenAnhang(r);
  return true;
}

void Postamt::ladenAnhang(Reader& r) {                     // unlesbar kostet höchstens den Anhang, nie Freunde und Briefe
  if (r.u8() != kAnhang) return;
  tauschen_ = r.u8();
  for (auto& f : freunde_) f.kann = r.u8();
  for (int n = r.u8(); n > 0 && r.ok(); --n) {
    PostBrief* b = brief(r.u64());
    std::vector<uint8_t> d(std::min<size_t>(r.u8(), r.remaining()));
    r.bytes(d.data(), d.size());
    if (b && r.ok()) b->beilage = std::move(d);
  }
  for (int n = r.u8(); n > 0 && r.ok(); --n) {
    PostAnfrage a;
    r.bytes(a.pub.data(), 32);
    r.bytes(a.knoten.data(), 32);
    a.durch = r.str();
    for (int t = r.u8(); t > 0 && r.ok(); --t) {
      PostTafflyn x;
      x.id = r.u32();
      x.name = r.str();
      a.tafflyns.push_back(std::move(x));
    }
    if (r.ok() && anfragen_.size() < kAnfragenMax) anfragen_.push_back(std::move(a));
  }
  for (int n = r.u8(); n > 0 && r.ok(); --n) {
    std::array<uint8_t, 32> a;
    r.bytes(a.data(), 32);
    if (r.ok() && abgelehnt_.size() < kAbgelehntMax) abgelehnt_.push_back(a);
  }
  if (r.ok()) funkfreunde.laden(r);
}

void Postamt::einrichten() {
  if (eingerichtet()) return;
  zufall(geheim_.data(), geheim_.size());
  x25519Basis(pub_.data(), geheim_.data());
  schmutzig();
}

size_t Postamt::bytes() const {
  size_t n = 0;
  for (const auto& b : briefe_) n += 29 + b.text.size() + b.beilage.size();
  for (const auto& s : sendungen_) n += 20 + s.d.size();
  for (const auto& h : halbe_) n += 15 + h.d.size();
  return n;
}
bool Postamt::voll() const { return briefe_.size() >= kBriefeMax || bytes() + 1200 > kBytesMax; }  // ein Brief liegt anfangs doppelt da: lesbar und versiegelt

// ---------------------------------------------------------------- Freunde

PostFreund* Postamt::finde(uint32_t id) {
  for (auto& f : freunde_) if (f.id() == id) return &f;
  return nullptr;
}
const PostFreund* Postamt::freund(uint32_t id) const { return const_cast<Postamt*>(this)->finde(id); }

std::string Postamt::karte() const {
  if (!eingerichtet() || knoten_ == MeshKnoten{}) return "";
  std::vector<uint8_t> d(pub_.begin(), pub_.end());
  d.insert(d.end(), knoten_.begin(), knoten_.end());
  return codeAus(kFreundCode, d);
}

const char* Postamt::freundDazu(const std::string& code, const std::string& name, uint32_t& id) {
  std::vector<uint8_t> d;
  if (!codeLesen(kFreundCode, code, d) || d.size() != 64) return "Der Code stimmt nicht. Er beginnt mit TF1, prüf ihn bitte Zeichen für Zeichen";
  PostFreund f;
  std::copy(d.begin(), d.begin() + 32, f.pub.begin());
  std::copy(d.begin() + 32, d.end(), f.knoten.begin());
  if (f.pub == pub_) return "Das ist dein eigener Code. Gib den Code deines Freundes ein";
  id = f.id();
  if (const char* grund = aufnehmen(std::move(f), name)) return grund;
  abgelehnt_.erase(std::remove(abgelehnt_.begin(), abgelehnt_.end(), finde(id)->pub), abgelehnt_.end());
  anfragen_.erase(std::remove_if(anfragen_.begin(), anfragen_.end(), [&](const PostAnfrage& a) { return a.id() == id; }), anfragen_.end());
  return nullptr;
}

const char* Postamt::aufnehmen(PostFreund f, const std::string& name) {
  if (name.empty() || name.size() > kNameMax) return "Bitte gib deinem Freund einen Namen mit höchstens 24 Zeichen";
  f.k = freundSchluessel(geheim_, pub_, f.pub);
  if (f.k == Siegelschluessel{}) return "Der Code ist ungültig";
  f.name = name;
  if (PostFreund* alt = finde(f.id())) {                       // neue Poststelle drüben oder nur ein neuer Name
    if (alt->pub != f.pub) return "Der Code ist ungültig";
    alt->knoten = f.knoten;
    alt->name = name;
  } else {
    if (freunde_.size() >= kFreundeMax) return "Mehr als 16 Freunde kann die Basis sich nicht merken";
    freunde_.push_back(std::move(f));
  }
  freundeNeu_ = haushaltNeu_ = true;
  haushaltMs_ = 0;
  schmutzig();
  return nullptr;
}

// ---------------------------------------------------------------- Brieffreunde von Besuchen

void Postamt::adressenTauschen(bool an) {
  if (tauschen_ != an) tauschen_ = an, schmutzig();
}

std::vector<uint8_t> Postamt::adresse() const {
  if (!eingerichtet() || knoten_ == MeshKnoten{}) return {};
  std::vector<uint8_t> d(pub_.begin(), pub_.end());
  d.insert(d.end(), knoten_.begin(), knoten_.end());
  return d;
}

void Postamt::besuch(const std::vector<uint8_t>& d, const PostTafflyn& wer, const std::string& durch) {
  if (!tauschen_ || !eingerichtet() || d.size() != 64 || !wer.id || wer.name.empty()) return;
  PostAnfrage a;
  std::copy(d.begin(), d.begin() + 32, a.pub.begin());
  std::copy(d.begin() + 32, d.end(), a.knoten.begin());
  if (a.pub == pub_ || std::find(abgelehnt_.begin(), abgelehnt_.end(), a.pub) != abgelehnt_.end()) return;
  if (freundSchluessel(geheim_, pub_, a.pub) == Siegelschluessel{}) return;
  auto merke = [&](std::vector<PostTafflyn>& l) {
    if (std::any_of(l.begin(), l.end(), [&](const PostTafflyn& t) { return t.id == wer.id; }) || l.size() >= 8) return;
    l.push_back({wer.id, utf8Sauber(wer.name, kNameMax)});
    schmutzig();
  };
  // Der Funk der Tafflyns ist offen, jeder könnte eine Adresse behaupten: Auch ein neuer Knoten eines Freundes wird erst gefragt
  if (PostFreund* f = finde(a.id()); f && f->pub == a.pub && f->knoten == a.knoten) return merke(f->tafflyns);
  auto alt = std::find_if(anfragen_.begin(), anfragen_.end(), [&](const PostAnfrage& x) { return x.pub == a.pub; });
  if (alt == anfragen_.end()) {
    if (anfragen_.size() >= kAnfragenMax) anfragen_.erase(anfragen_.begin());
    a.durch = utf8Sauber(durch, kNameMax);
    anfragen_.push_back(std::move(a));
    alt = anfragen_.end() - 1;
  } else {
    alt->knoten = a.knoten;
  }
  merke(alt->tafflyns);
}

const char* Postamt::anfrageJa(uint32_t id, const std::string& name) {
  const auto a = std::find_if(anfragen_.begin(), anfragen_.end(), [&](const PostAnfrage& x) { return x.id() == id; });
  if (a == anfragen_.end()) return "Diese Anfrage gibt es nicht mehr";
  PostFreund f;
  f.pub = a->pub;
  f.knoten = a->knoten;
  f.tafflyns = a->tafflyns;
  std::string n = name;
  if (const PostFreund* alt = finde(id); n.empty() && alt) n = alt->name;
  if (n.empty()) n = utf8Sauber("Familie " + (a->tafflyns.empty() ? std::string("Tafflyn") : a->tafflyns.front().name), kNameMax);
  if (const char* grund = aufnehmen(std::move(f), n)) return grund;
  anfragen_.erase(a);
  return nullptr;
}

bool Postamt::anfrageNein(uint32_t id) {
  const auto a = std::find_if(anfragen_.begin(), anfragen_.end(), [&](const PostAnfrage& x) { return x.id() == id; });
  if (a == anfragen_.end()) return false;
  if (!finde(id)) {                                        // bei einem Freund bleibt nur der alte Knoten
    if (abgelehnt_.size() >= kAbgelehntMax) abgelehnt_.erase(abgelehnt_.begin());
    abgelehnt_.push_back(a->pub);
  }
  anfragen_.erase(a);
  schmutzig();
  return true;
}

int Postamt::aufgeben(uint32_t von, uint32_t an, const std::string& text, const std::vector<uint8_t>& beilage, uint32_t ms) {
  const PostFreund* ziel = nullptr;
  for (const auto& f : freunde_)
    if (std::any_of(f.tafflyns.begin(), f.tafflyns.end(), [&](const PostTafflyn& t) { return t.id == an; })) ziel = &f;
  if (!ziel) return -1;
  const uint32_t jetzt = uhr();
  if (!jetzt) return 0;
  auto alter = [&](const PostBrief& b) { return jetzt > b.zeit ? jetzt - b.zeit : 0; };
  if (std::count_if(briefe_.begin(), briefe_.end(), [&](const PostBrief& b) { return b.eigen() && b.von && alter(b) < kTagS; }) >= kSelbstAmTag) return 0;
  if (briefe_.size() >= kBriefeMax / 2) {                  // der Rest gehört den Menschen. Sonst kämen sie bald nicht mehr zum Schreiben
    const auto b = std::find_if(briefe_.begin(), briefe_.end(), [&](const PostBrief& x) {
      return x.von && x.an && alter(x) > kAufhebenS && (x.lage == PostBrief::Lage::Zugestellt || x.lage == PostBrief::Lage::Gescheitert || x.lage == PostBrief::Lage::Gelesen);
    });
    if (b == briefe_.end() || !loesche(b->nr)) return 0;
  }
  return schreibe(ziel->id(), von, an, text, ms, beilage) ? 0 : 1;
}

void Postamt::funkfreundeAn(bool an) {
  if (funkfreunde.an == an) return;
  funkfreunde.an = an;
  freundeNeu_ = true;                                      // der Postweg erfährt es damit
  schmutzig();
}

bool Postamt::freundWeg(uint32_t id) {
  const auto f = std::find_if(freunde_.begin(), freunde_.end(), [&](const PostFreund& x) { return x.id() == id; });
  if (f == freunde_.end()) return false;
  freunde_.erase(f);
  auto weg = [&](auto& l) { l.erase(std::remove_if(l.begin(), l.end(), [&](const auto& x) { return x.freund == id; }), l.end()); };
  weg(briefe_), weg(sendungen_), weg(halbe_);
  freundeNeu_ = true;
  schmutzig();
  return true;
}

void Postamt::postweg(bool da, const MeshKnoten& knoten) {
  if (da && !da_) {
    freundeNeu_ = true;
    for (auto& s : sendungen_) s.offen = static_cast<uint8_t>(~s.da & ((1 << s.teile()) - 1));  // was er schon hat, übergeht er
  }
  da_ = da;
  if (da) knoten_ = knoten;
}

void Postamt::tafflyns(const std::vector<PostTafflyn>& t) {
  auto gleich = [](const PostTafflyn& a, const PostTafflyn& b) { return a.id == b.id && a.name == b.name; };
  if (t.size() == hier_.size() && std::equal(t.begin(), t.end(), hier_.begin(), gleich)) return;
  hier_ = t;
  haushaltNeu_ = true;
}

void Postamt::haushalt(uint32_t ms) {
  if (!haushaltNeu_ || (haushaltMs_ && ms - haushaltMs_ < 360 * kMin) || !uhr()) return;
  haushaltNeu_ = false;
  haushaltMs_ = ms | 1;
  std::vector<uint8_t> d;
  for (const auto& t : hier_) {
    const size_t n = std::min(t.name.size(), kNameMax);
    if (d.size() + 5 + n > kPostText) break;
    Writer w(d);
    w.u32(t.id);
    w.u8(static_cast<uint8_t>(n));
    w.bytes(t.name.data(), n);
  }
  if (d.size() < kPostText) d.push_back(kKannBeilage);     // ein einzelnes Byte am Ende übergehen ältere Basen
  sendungen_.erase(std::remove_if(sendungen_.begin(), sendungen_.end(), [](const Sendung& s) { return s.art == Art::Haushalt; }), sendungen_.end());
  for (const auto& f : freunde_) verschicke(f, Art::Haushalt, 0, 0, uhr(), d.data(), d.size(), neueNr(), ms);
}

// ---------------------------------------------------------------- Hinaus

uint64_t Postamt::neueNr() {
  // Nie zweimal dieselbe, auch nicht nach einem Neustart ohne Uhr: Sonst hielte die andere Seite den Brief für bekannt
  letzteZeit_ = std::max(uhr(), letzteZeit_ + 1);
  schmutzig();
  return static_cast<uint64_t>(pub_[0]) << 56 | static_cast<uint64_t>(pub_[1]) << 48 | static_cast<uint64_t>(pub_[2]) << 40 | static_cast<uint64_t>(pub_[3]) << 32 | letzteZeit_;
}

std::vector<uint8_t> Postamt::dazu(const std::array<uint8_t, 32>& absender, uint64_t nr) const {
  std::vector<uint8_t> d(absender.begin(), absender.end());
  Writer(d).u64(nr);
  return d;
}

void Postamt::verschicke(const PostFreund& f, Art art, uint32_t von, uint32_t an, uint32_t zeit, const uint8_t* text, size_t n, uint64_t nr, uint32_t ms) {
  std::vector<uint8_t> klar;
  Writer w(klar);
  w.u8(kKlarFassung);
  w.u8(static_cast<uint8_t>(art));
  w.u32(von);
  w.u32(an);
  w.u32(zeit);
  w.bytes(text, n);
  Siegelnonce nonce;
  zufall(nonce.data(), nonce.size());
  const auto zu = versiegle(f.k, nonce, dazu(pub_, nr), klar.data(), klar.size());
  if (zu.empty() || sendungen_.size() >= kSendungenMax) return;
  Sendung s;
  s.nr = nr;
  s.freund = f.id();
  s.art = art;
  s.d.assign(nonce.begin(), nonce.end());
  s.d.insert(s.d.end(), zu.begin(), zu.end());
  s.offen = static_cast<uint8_t>((1 << s.teile()) - 1);
  s.faellig = ms + kStill;
  sendungen_.push_back(std::move(s));
}

const char* Postamt::schreibe(uint32_t freund, uint32_t von, uint32_t an, const std::string& text, uint32_t ms, const std::vector<uint8_t>& beilage) {
  const PostFreund* f = finde(freund);
  if (!f) return "Diesen Freund gibt es nicht";
  if (text.empty()) return "Der Brief ist leer";
  if (text.size() > kPostText) return "Der Brief ist zu lang. Es passen rund 480 Zeichen hinein, Umlaute zählen doppelt";
  if (!uhr()) return "Die Basis kennt die Uhrzeit noch nicht. Versuch es in ein paar Minuten noch einmal";
  if (voll() || sendungen_.size() >= kSendungenMax) return "Es liegen schon zu viele Briefe auf der Basis. Lösch bitte alte";
  PostBrief b;
  b.nr = neueNr();
  b.freund = freund;
  b.von = von;
  b.an = an;
  b.zeit = uhr();
  b.text = text;
  if (f->kann & kKannBeilage && beilage.size() <= kBeilageMax && text.size() + beilage.size() < kPostText) b.beilage = beilage;
  schickeBrief(*f, b, ms);
  briefe_.push_back(std::move(b));
  schmutzig();
  return nullptr;
}

void Postamt::schickeBrief(const PostFreund& f, const PostBrief& b, uint32_t ms) {
  std::vector<uint8_t> d;
  const bool mit = !b.beilage.empty();
  if (mit) d.push_back(static_cast<uint8_t>(b.beilage.size())), d.insert(d.end(), b.beilage.begin(), b.beilage.end());
  d.insert(d.end(), b.text.begin(), b.text.end());
  verschicke(f, mit ? Art::BriefMit : Art::Brief, b.von, b.an, b.zeit, d.data(), d.size(), b.nr, ms);
}

void Postamt::quittiere(const PostFreund& f, uint64_t nr, uint8_t fehlt, uint32_t ms) {
  std::vector<uint8_t> d;
  Writer w(d);
  w.u64(nr);
  w.u8(fehlt);
  verschicke(f, Art::Quittung, 0, 0, uhr(), d.data(), d.size(), neueNr(), ms);
}

PostBrief* Postamt::brief(uint64_t nr) {
  for (auto& b : briefe_) if (b.nr == nr) return &b;
  return nullptr;
}

void Postamt::fertig(uint64_t nr, PostBrief::Lage l) {
  if (PostBrief* b = brief(nr)) if (b->eigen()) b->lage = l;
  sendungen_.erase(std::remove_if(sendungen_.begin(), sendungen_.end(), [&](const Sendung& s) { return s.nr == nr; }), sendungen_.end());
  schmutzig();
}

bool Postamt::gelesen(uint64_t nr) {
  PostBrief* b = brief(nr);
  if (!b || b->eigen()) return false;
  if (b->lage != PostBrief::Lage::Gelesen) b->lage = PostBrief::Lage::Gelesen, schmutzig();
  return true;
}

bool Postamt::ungelesen(uint64_t nr) {
  PostBrief* b = brief(nr);
  if (!b || b->eigen()) return false;
  if (b->lage != PostBrief::Lage::Neu) b->lage = PostBrief::Lage::Neu, schmutzig();
  return true;
}

bool Postamt::nochmal(uint64_t nr, uint32_t ms) {
  PostBrief* b = brief(nr);
  const PostFreund* f = b ? finde(b->freund) : nullptr;
  if (!f || b->lage != PostBrief::Lage::Gescheitert || !uhr() || sendungen_.size() >= kSendungenMax) return false;
  b->nr = neueNr();
  b->lage = PostBrief::Lage::Wartet;
  schickeBrief(*f, *b, ms);
  return true;
}

bool Postamt::loesche(uint64_t nr) {
  const auto b = std::find_if(briefe_.begin(), briefe_.end(), [&](const PostBrief& x) { return x.nr == nr; });
  if (b == briefe_.end()) return false;
  fertig(nr, b->lage);
  briefe_.erase(b);
  return true;
}

size_t Postamt::ungelesen() const {
  return static_cast<size_t>(std::count_if(briefe_.begin(), briefe_.end(), [](const PostBrief& b) { return b.lage == PostBrief::Lage::Neu; }));
}

const PostBrief* Postamt::dran(uint32_t wesen, int& wieviele) const {
  std::vector<const PostBrief*> l;
  for (const auto& b : briefe_) if (b.lage == PostBrief::Lage::Neu && (!b.an || b.an == wesen)) l.push_back(&b);
  wieviele = static_cast<int>(l.size());
  return l.empty() ? nullptr : l[uhr() / kWechselS % l.size()];
}

// ---------------------------------------------------------------- Herein

void Postamt::empfange(const PostNachricht& m, uint32_t ms) {
  if (m.typ == PostNachricht::Typ::Fremd) {                // nur im Arbeitsspeicher, also gleich abhaken
    funkfreunde.kommt(m, hier_, uhr());
    if (geaendert) geaendert();
    PostNachricht ok;
    ok.typ = PostNachricht::Typ::Ok;
    ok.lnr = m.lnr;
    sende(ok);
  } else if (m.typ == PostNachricht::Typ::Stand && funkfreunde.stand(m)) {
    if (geaendert) geaendert();
  } else if (m.typ == PostNachricht::Typ::Stand) stand(m, ms);
  else if (m.typ == PostNachricht::Typ::Da) paeckchen(m, ms);
}

void Postamt::stand(const PostNachricht& m, uint32_t ms) {
  uint64_t nr;
  if (!nrLesen(m.nr, nr)) return;
  const auto s = std::find_if(sendungen_.begin(), sendungen_.end(), [&](const Sendung& x) { return x.nr == nr; });
  if (s == sendungen_.end() || m.teil < 1 || m.teil > s->teile()) return;
  const uint8_t alle = static_cast<uint8_t>((1 << s->teile()) - 1), bit = static_cast<uint8_t>(1 << (m.teil - 1));
  if (m.stand == PostStand::Gescheitert) {
    meldung_ = m.grund;
    if (s->art == Art::Quittung) return fertig(nr, PostBrief::Lage::Wartet);
    if (s->da & bit || s->offen & bit) return;             // überholt
    s->faellig = ms + pause(kPausen, s->stufe);            // mehrere Teile scheitern meist zusammen: eine Pause
    return;
  }
  if (m.stand == PostStand::Wartet) return;
  meldung_.clear();
  PostBrief* b = brief(nr);
  if (b && b->lage == PostBrief::Lage::Wartet) b->lage = PostBrief::Lage::Unterwegs, schmutzig();
  if (m.stand != PostStand::Angekommen || s->da & bit) return;
  s->da |= bit;
  if (s->art == Art::Quittung) return fertig(nr, PostBrief::Lage::Wartet);
  if (s->da == alle) s->stufe = 0, s->faellig = ms + 15 * kMin;  // ab jetzt fehlt nur noch die Quittung der Basis drüben
  schmutzig();
}

void Postamt::paeckchen(const PostNachricht& m, uint32_t ms) {
  if (std::find(quittungen_.begin(), quittungen_.end(), m.lnr) != quittungen_.end()) return;
  auto weg = [&] { quittungen_.push_back(m.lnr); schmutzig(); };
  const auto f = std::find_if(freunde_.begin(), freunde_.end(), [&](const PostFreund& x) { return x.knoten == m.knoten; });
  if (f == freunde_.end() || m.d.size() <= kPostKopf || m.d.size() > kPostPaket) return weg();
  const uint64_t nr = Reader(m.d.data(), 8).u64();
  const uint8_t teil = m.d[8], anzahl = m.d[9] & 15;       // darüber: der wievielte Versuch
  const size_t n = m.d.size() - kPostKopf;
  if (!teil || teil > anzahl || anzahl > 5 || (teil < anzahl && n != kNutz) || static_cast<uint32_t>(nr >> 32) != f->id() ||
      (uhr() && uhr() > zeitVon(nr) && uhr() - zeitVon(nr) > (kTageMax + 1) * kTagS)) return weg();
  if (std::find(gesehen_.begin(), gesehen_.end(), nr) != gesehen_.end()) {  // unsere Quittung kam wohl nicht an
    if (teil == 1) quittiere(*f, nr, 0, ms);
    return weg();
  }
  auto h = std::find_if(halbe_.begin(), halbe_.end(), [&](const Halb& x) { return x.nr == nr && x.anzahl == anzahl; });
  if (h == halbe_.end()) {
    if (anzahl > 1 && voll()) return;                      // ohne Quittung bleibt es beim Postweg
    if (halbe_.size() >= kHalbMax) halbe_.erase(halbe_.begin());
    Halb neu;
    neu.nr = nr;
    neu.freund = f->id();
    neu.anzahl = anzahl;
    neu.d.resize(anzahl * kNutz);
    halbe_.push_back(std::move(neu));
    h = halbe_.end() - 1;
  }
  std::copy(m.d.begin() + kPostKopf, m.d.end(), h->d.begin() + static_cast<long>((teil - 1u) * kNutz));
  if (teil == anzahl) h->letzter = n;
  h->da |= static_cast<uint8_t>(1 << (teil - 1));
  h->ms = ms;
  if (h->da != (1 << anzahl) - 1) return weg();
  std::vector<uint8_t> d(h->d.begin(), h->d.begin() + static_cast<long>((anzahl - 1u) * kNutz + h->letzter)), klar;
  Siegelnonce nonce;
  bool gut = d.size() > nonce.size() + kSiegel;
  if (gut) std::copy(d.begin(), d.begin() + nonce.size(), nonce.begin());
  gut = gut && oeffne(f->k, nonce, dazu(f->pub, nr), d.data() + nonce.size(), d.size() - nonce.size(), klar);
  if (gut && !angekommen(*f, nr, klar, ms)) return void(halbe_.erase(h));  // kein Platz: Der Postweg bringt es später wieder
  halbe_.erase(h);
  weg();
}

bool Postamt::angekommen(PostFreund& f, uint64_t nr, const std::vector<uint8_t>& klar, uint32_t ms) {
  Reader r(klar);
  if (r.u8() != kKlarFassung) return true;
  const Art art = static_cast<Art>(r.u8());
  PostBrief b;
  b.von = r.u32();
  b.an = r.u32();
  b.zeit = r.u32();
  if (!r.ok()) return true;
  const uint8_t* text = klar.data() + kKlarKopf;
  size_t n = klar.size() - kKlarKopf;
  if ((art == Art::Brief || art == Art::BriefMit) && voll()) return false;
  if (!f.gemeldet) {
    f.gemeldet = true;
    haushaltNeu_ = true;                                   // vorher hat er uns vielleicht noch nicht gekannt
    haushaltMs_ = 0;
    for (auto& s : sendungen_) if (s.freund == f.id()) s.faellig = ms;  // jetzt hört er uns
  }
  if (art == Art::Quittung) {
    const uint64_t zu = r.u64();
    const uint8_t fehlt = r.u8();
    const auto s = std::find_if(sendungen_.begin(), sendungen_.end(), [&](const Sendung& x) { return x.nr == zu && x.freund == f.id(); });
    if (!r.ok() || s == sendungen_.end()) return true;
    if (!fehlt) return fertig(zu, PostBrief::Lage::Zugestellt), true;
    s->da &= static_cast<uint8_t>(~fehlt);
    s->faellig = ms;
    return true;
  }
  if (gesehen_.size() >= kGesehen) gesehen_.erase(gesehen_.begin());
  gesehen_.push_back(nr);
  if (art == Art::Haushalt) {
    f.tafflyns.clear();
    while (r.remaining() >= 5) {
      PostTafflyn t;
      t.id = r.u32();
      const size_t l = std::min<size_t>(r.u8(), r.remaining());
      t.name.resize(l);
      r.bytes(&t.name[0], l);
      f.tafflyns.push_back(std::move(t));
    }
    f.kann = r.remaining() ? r.u8() : 0;
  } else if ((art == Art::Brief || art == Art::BriefMit) && n > 0 && n <= kPostText) {
    if (art == Art::BriefMit) {
      const size_t l = *text;
      if (l > kBeilageMax || l + 1 >= n) return quittiere(f, nr, 0, ms), true;
      b.beilage.assign(text + 1, text + 1 + l);
      text += l + 1, n -= l + 1;
    }
    b.nr = nr;
    b.freund = f.id();
    b.lage = PostBrief::Lage::Neu;
    b.text.assign(reinterpret_cast<const char*>(text), n);
    briefe_.push_back(std::move(b));
  }
  quittiere(f, nr, 0, ms);
  return true;
}

// ---------------------------------------------------------------- Takt

void Postamt::tick(uint32_t ms) {
  if (!eingerichtet()) return;
  haushalt(ms);
  if (schmutz_ && ms - gespeichertMs_ >= 1000) {           // mehreres auf einmal: schont den Flash
    gespeichertMs_ = ms;
    if (speichere(packen())) {
      schmutz_ = false;
      if (geaendert) geaendert();
    }
  }
  const uint32_t jetzt = uhr();
  if (jetzt) {
    for (size_t i = 0; i < sendungen_.size(); ++i) {
      if (jetzt <= zeitVon(sendungen_[i].nr) || jetzt - zeitVon(sendungen_[i].nr) < kTageMax * kTagS) continue;
      fertig(sendungen_[i].nr, PostBrief::Lage::Gescheitert);
      break;
    }
    const auto alt = std::find_if(halbe_.begin(), halbe_.end(), [&](const Halb& h) { return jetzt > zeitVon(h.nr) && jetzt - zeitVon(h.nr) > (kTageMax + 1) * kTagS; });
    if (alt != halbe_.end()) halbe_.erase(alt), schmutzig();
  }
  if (!postwegBereit()) return;
  if (freundeNeu_ || ms - freundeMs_ > 60 * kMin) {        // die Uhrzeit braucht er auch ab und zu
    PostNachricht m;
    m.typ = PostNachricht::Typ::Freunde;
    m.zeit = jetzt;
    for (const auto& f : freunde_) m.freunde.push_back(f.knoten);
    m.fremde = funkfreunde.an;
    if (m.fremde) m.bekannte = funkfreunde.zuhoeren();
    if (!sende(m)) return;
    freundeNeu_ = false;
    freundeMs_ = ms;
  }
  for (PostNachricht m; funkfreunde.naechste(m);) {
    if (!sende(m)) return;
    funkfreunde.unterwegs(m.nr);
  }
  if (!schmutz_) while (!quittungen_.empty()) {            // erst jetzt darf der Postweg es vergessen
    PostNachricht m;
    m.typ = PostNachricht::Typ::Ok;
    m.lnr = quittungen_.front();
    if (!sende(m)) return;
    quittungen_.erase(quittungen_.begin());
  }
  for (auto& h : halbe_) {
    if (!h.ms) h.ms = ms;
    if (h.gefragt >= 8 || ms - h.ms < pause(kFragen, h.gefragt)) continue;
    ++h.gefragt;
    h.ms = ms;
    if (const PostFreund* f = finde(h.freund)) quittiere(*f, h.nr, static_cast<uint8_t>(~h.da & ((1 << h.anzahl) - 1)), ms);
    break;
  }
  for (auto& s : sendungen_) {
    const uint8_t alle = static_cast<uint8_t>((1 << s.teile()) - 1);
    if (!s.offen && s.art != Art::Quittung) {
      if (!s.faellig) s.faellig = ms + kStill;
      if (vorbei(ms, s.faellig)) {
        // Fehlt nur die Quittung, genügt Teil 1, um noch einmal zu fragen
        s.offen = s.da == alle ? 1 : static_cast<uint8_t>(~s.da & alle);
        s.versuch = (s.versuch + 1) & 15;
        s.faellig = ms + std::max(kStill, s.da == alle ? pause(kPausen, static_cast<uint8_t>(s.stufe + 3)) : 0u);
        if (s.stufe < 15) ++s.stufe;
        schmutzig();
      }
    }
    const PostFreund* f = finde(s.freund);
    for (int i = 0; f && s.offen && i < s.teile(); ++i) {
      if (!(s.offen & 1 << i)) continue;
      PostNachricht m;
      m.typ = PostNachricht::Typ::Ab;
      m.nr = nrText(s.nr);
      m.teil = static_cast<uint8_t>(i + 1);
      m.knoten = f->knoten;
      Writer w(m.d);
      w.u64(s.nr);
      w.u8(m.teil);
      w.u8(static_cast<uint8_t>(s.versuch << 4 | s.teile()));
      const size_t ab = static_cast<size_t>(i) * kNutz;
      w.bytes(s.d.data() + ab, std::min(kNutz, s.d.size() - ab));
      if (!sende(m)) return;
      s.offen &= static_cast<uint8_t>(~(1 << i));
    }
  }
}

}  // namespace tafflyn
