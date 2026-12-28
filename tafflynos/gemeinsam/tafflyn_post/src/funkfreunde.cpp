// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "tafflyn/funkfreunde.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>

#include "tafflyn/util.hpp"

namespace tafflyn {

namespace {
constexpr uint8_t kFassung = 1;
constexpr uint32_t kTag = 86400;
constexpr const char* kZeichen = "(Tafflyn)";              // so beginnt jede Antwort eines Tafflyns

std::string nrText(uint32_t nr) {                          // Briefe beginnen mit dem Schlüssel der Basis, der ist nie 0
  char b[20];
  std::snprintf(b, sizeof b, "00000000%08x", static_cast<unsigned>(nr));
  return b;
}
bool gleich(const std::string& a, const std::string& b) {  // Groß und klein egal, Umlaute genau
  return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](char x, char y) { return std::tolower(static_cast<unsigned char>(x)) == std::tolower(static_cast<unsigned char>(y)); });
}
// „Bolli: Hallo“, „@Bolli Hallo“: gibt zurück, wo die Nachricht beginnt, 0 = nicht angesprochen
size_t angesprochen(const std::string& t, const std::string& name) {
  const size_t ab = !t.empty() && t[0] == '@' ? 1 : 0;
  if (name.empty() || t.size() < ab + name.size() || !gleich(t.substr(ab, name.size()), name)) return 0;
  size_t i = ab + name.size();
  if (i < t.size() && !std::strchr(":, !?.", t[i])) return 0;
  while (i < t.size() && std::strchr(":, !?.", t[i])) ++i;
  return i;
}
}  // namespace

const char* funkLageText(Funkfreunde::Nachricht::Lage l) {
  static const char* const t[] = {"wartet", "geschrieben", "unterwegs", "angekommen", "gescheitert", "stumm"};
  static_assert(sizeof t / sizeof *t == static_cast<size_t>(Funkfreunde::Nachricht::Lage::Count));
  return t[static_cast<size_t>(l)];
}

const Funkfreunde::Bekannter* Funkfreunde::bekannter(const MeshKnoten& id) const {
  for (const auto& b : b_) if (b.id == id) return &b;
  return nullptr;
}
Funkfreunde::Nachricht* Funkfreunde::finde(uint32_t nr) {
  for (auto& n : n_) if (n.nr == nr) return &n;
  return nullptr;
}

void Funkfreunde::kommt(const PostNachricht& m, const std::vector<PostTafflyn>& hier, uint32_t zeit) {
  if (!an || m.text.empty()) return;
  if (std::any_of(n_.begin(), n_.end(), [&](const Nachricht& n) { return n.lnr == m.lnr && n.von == m.knoten; })) return;
  auto b = std::find_if(b_.begin(), b_.end(), [&](const Bekannter& x) { return x.id == m.knoten; });
  if (b != b_.end() && b->gesperrt) return;
  if (b == b_.end()) {
    if (b_.size() >= kBekannteMax) {                       // der am längsten still war, Gesperrte bleiben gesperrt
      auto alt = b_.end();
      for (auto i = b_.begin(); i != b_.end(); ++i) if (!i->gesperrt && (alt == b_.end() || i->zuletzt < alt->zuletzt)) alt = i;
      if (alt == b_.end()) return;
      b_.erase(alt);
    }
    b_.push_back({});
    b = b_.end() - 1;
    b->id = m.knoten;
  }
  b->name = utf8Sauber(m.name, 24);
  if (n_.size() >= kNachrichtenMax) {
    const auto fertig = std::find_if(n_.begin(), n_.end(), [](const Nachricht& n) { return n.lage >= Nachricht::Lage::Unterwegs; });
    if (fertig == n_.end()) return;
    n_.erase(fertig);
  }
  Nachricht n;
  n.nr = ++zaehler_ ? zaehler_ : ++zaehler_;
  n.lnr = m.lnr;
  n.von = m.knoten;
  n.zeit = zeit;
  n.text = utf8Sauber(m.text, kText);
  if (std::any_of(hier.begin(), hier.end(), [&](const PostTafflyn& t) { return t.id == b->wesen; })) n.wesen = b->wesen;
  size_t laenge = 0;
  for (const auto& t : hier)                               // der längste Name gewinnt: „Bolli“ und „Bolli Zwei“
    if (angesprochen(n.text, t.name) && t.name.size() > laenge) laenge = t.name.size(), n.ab = angesprochen(n.text, t.name), n.wesen = t.id, n.genannt = true;
  const uint8_t heute = zeit && b->tag == zeit / kTag ? b->heute : 0;
  const bool nochmal = std::any_of(n_.begin(), n_.end(), [&](const Nachricht& x) { return x.von == n.von && x.text == n.text; });
  // Andere Automaten und Wiederholungen: keine Antwort, sonst schrieben sie sich endlos
  if (nochmal || n.text.find(kZeichen) != std::string::npos || heute >= kJeTag) n.lage = Nachricht::Lage::Stumm;
  n_.push_back(std::move(n));
}

bool Funkfreunde::fuer(uint32_t wesen, uint32_t zeit, uint32_t ms, Frage& f) {
  if (!an || !zeit) return false;
  const uint32_t tag = zeit / kTag;
  int alle = 0;
  for (const auto& b : b_) if (b.tag == tag) alle += b.heute;
  for (auto& n : n_) {
    if (n.lage != Nachricht::Lage::Wartet) continue;
    const Bekannter* b = bekannter(n.von);
    if (!n.zeit) n.zeit = zeit;
    const int heute = b && b->tag == tag ? b->heute : 0;
    if (!b || b->gesperrt || heute >= kJeTag || (zeit > n.zeit && zeit - n.zeit > kVerfallS)) { n.lage = Nachricht::Lage::Stumm; continue; }
    if (alle >= kAlleAmTag || (b->zuletzt && zeit - std::min(zeit, b->zuletzt) < kPauseS)) continue;
    if (n.versuchtMs && static_cast<int32_t>(ms - n.versuchtMs) < static_cast<int32_t>(kSpaeterMs)) continue;
    if (n.wesen && n.wesen != wesen && (n.genannt || zeit - std::min(zeit, n.zeit) < kAndereS)) continue;
    f.nr = n.nr;
    f.erst = !b->zuletzt;
    f.schluss = heute + 1 >= kJeTag;
    f.text = n.text.substr(n.ab);
    if (f.text.empty()) f.text = "Hallo";
    n.versuchtMs = ms | 1;
    return true;
  }
  return false;
}

bool Funkfreunde::geantwortet(uint32_t nr, uint32_t wesen, const std::string& name, const std::string& text, uint32_t zeit, uint32_t ms) {
  Nachricht* n = finde(nr);
  auto b = n ? std::find_if(b_.begin(), b_.end(), [&](const Bekannter& x) { return x.id == n->von; }) : b_.end();
  if (!n || n->lage != Nachricht::Lage::Wartet || b == b_.end() || b->gesperrt || !an) return false;
  n->versuchtMs = ms | 1;
  if (text.empty() || text.find(kZeichen) == std::string::npos) return false;  // schläft gerade
  n->antwort = utf8Sauber(text, kText);
  n->wer = name;
  n->wesen = b->wesen = wesen;
  n->lage = Nachricht::Lage::Geschrieben;
  if (b->tag != zeit / kTag) b->tag = zeit / kTag, b->heute = 0;
  ++b->heute;
  b->zuletzt = zeit;
  return true;
}

bool Funkfreunde::naechste(PostNachricht& m) {
  for (const auto& n : n_) {
    if (n.lage != Nachricht::Lage::Geschrieben) continue;
    m = {};
    m.typ = PostNachricht::Typ::Antwort;
    m.nr = nrText(n.nr);
    m.knoten = n.von;
    m.text = n.antwort;
    return true;
  }
  return false;
}
void Funkfreunde::unterwegs(const std::string& nr) {
  for (auto& n : n_) if (n.lage == Nachricht::Lage::Geschrieben && nrText(n.nr) == nr) n.lage = Nachricht::Lage::Unterwegs;
}

bool Funkfreunde::stand(const PostNachricht& m) {
  if (m.nr.compare(0, 8, "00000000") != 0) return false;
  for (auto& n : n_) {
    if (nrText(n.nr) != m.nr || n.antwort.empty()) continue;
    if (m.stand == PostStand::Angekommen) n.lage = Nachricht::Lage::Angekommen;
    if (m.stand == PostStand::Gescheitert && n.lage != Nachricht::Lage::Angekommen) n.lage = Nachricht::Lage::Gescheitert;
  }
  return true;
}

std::vector<MeshKnoten> Funkfreunde::zuhoeren() const {
  std::vector<MeshKnoten> l;
  for (const auto& b : b_) if (!b.gesperrt) l.push_back(b.id);
  return l;
}

bool Funkfreunde::sperre(const MeshKnoten& id, bool ja) {
  for (auto& b : b_) {
    if (b.id != id) continue;
    b.gesperrt = ja;
    for (auto& n : n_) if (ja && n.von == id && n.lage < Nachricht::Lage::Unterwegs) n.lage = Nachricht::Lage::Stumm;
    return true;
  }
  return false;
}

bool Funkfreunde::loesche(uint32_t nr) {
  const size_t vorher = n_.size();
  n_.erase(std::remove_if(n_.begin(), n_.end(), [&](const Nachricht& n) { return !nr || n.nr == nr; }), n_.end());
  return !nr || n_.size() != vorher;
}

void Funkfreunde::packen(Writer& w) const {
  w.u8(kFassung);
  w.u8(an);
  w.u8(static_cast<uint8_t>(b_.size()));
  for (const auto& b : b_) {
    w.bytes(b.id.data(), 32);
    w.str(b.name);
    w.u8(b.gesperrt);
    w.u8(b.heute);
    w.u32(b.tag);
    w.u32(b.zuletzt);
    w.u32(b.wesen);
  }
}

void Funkfreunde::laden(Reader& r) {
  if (r.u8() != kFassung) return;
  an = r.u8();
  for (int n = r.u8(); n > 0 && r.ok(); --n) {
    Bekannter b;
    r.bytes(b.id.data(), 32);
    b.name = r.str();
    b.gesperrt = r.u8();
    b.heute = r.u8();
    b.tag = r.u32();
    b.zuletzt = r.u32();
    b.wesen = r.u32();
    if (r.ok() && b_.size() < kBekannteMax) b_.push_back(std::move(b));
  }
}

}  // namespace tafflyn
