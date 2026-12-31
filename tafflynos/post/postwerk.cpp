// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "postwerk.h"

#include <cstdio>
#include <cstring>

#include "tafflyn/postamt.hpp"
#include "tafflyn/poststelle.hpp"
#include "tafflyn/umschlag.hpp"
#include "tafflyn/util.hpp"

using namespace tafflyn;

namespace postwerk {
namespace {
constexpr uint8_t kFassung = 1;  // Datei: Fassung, Schlüssel im MeshCore-Netz (32), dann Postamt::packen

std::array<uint8_t, 32> saat(const uint8_t* stand, size_t n, void (*zufall)(uint8_t*, size_t)) {
  std::array<uint8_t, 32> s{};
  if (n > 33 && stand[0] == kFassung) return std::memcpy(s.data(), stand + 1, 32), s;
  do zufall(s.data(), 32); while (!MeshFunk::saatGut(s));
  return s;
}
uint64_t nummer(const char* s) {
  uint64_t v = 0;
  for (; *s; ++s) {
    const int w = *s >= '0' && *s <= '9' ? *s - '0' : *s >= 'a' && *s <= 'f' ? *s - 'a' + 10 : -1;
    if (w < 0) return 0;
    v = v << 4 | static_cast<uint64_t>(w);
  }
  return v;
}
void wort(std::string& z, const std::string& s) {
  z += '"';
  for (char c : utf8Sauber(s, 2000)) {
    if (c == '"' || c == '\\' || c == '<') { char b[8]; std::snprintf(b, sizeof b, "\\u%04x", static_cast<unsigned>(c)); z += b; }
    else z += c;
  }
  z += '"';
}
void zahl(std::string& z, const char* name, unsigned v) {
  char b[40];
  std::snprintf(b, sizeof b, "\"%s\":%u,", name, v);
  z += b;
}
}  // namespace

struct Werk::Innen {
  Umwelt u;
  std::array<uint8_t, 32> saat_;
  MeshFunk funk;
  Poststelle stelle;
  Postamt amt;
  std::vector<PostTafflyn> hier, neu;
  std::vector<UmschlagBote::Geraet> geraete, geraeteNeu;
  UmschlagBote bote;
  std::vector<uint8_t> raus;  // wartet, bis der Funk es nimmt

  Innen(const Umwelt& um, const uint8_t* stand, size_t n) : u(um), saat_(saat(stand, n, um.zufall)), funk(saat_), stelle(funk, ""),
      bote(UmschlagBote::Funk{[this] { return geraete; }, [this](uint32_t w, const std::string& s) { return static_cast<uint16_t>(u.frage(w, s.data(), static_cast<unsigned>(s.size()))); }}) {
    bote.fuer = [this](uint32_t w) {
      UmschlagBote::Post p;
      if (amt.freunde().empty()) return p;
      p.neu = 0;
      if (const PostBrief* b = amt.dran(w, p.neu)) {
        const PostFreund* f = amt.freund(b->freund);
        const std::string t = f ? wer(f->tafflyns, b->von) : "";
        p.nr = b->nr, p.von = (t.empty() ? "" : t + " von ") + (f ? f->name : ""), p.text = b->text, p.vonId = b->von, p.beilage = b->beilage;
      }
      return p;
    };
    bote.gelesen = [this](uint64_t nr) { amt.gelesen(nr); };
    bote.kurz = [this](uint64_t nr, const std::string& text) {
      for (const auto& b : amt.briefe()) if (b.nr == nr && !b.eigen()) return !text.empty() && !amt.schreibe(b.freund, 0, b.von, text, jetzt);
      return true;  // den Brief gibt es nicht mehr: nicht ewig fragen
    };
    bote.ferne = [this] {
      std::vector<Ferner> l;
      if (amt.postwegBereit()) for (const auto& f : amt.freunde()) for (const auto& t : f.tafflyns) l.push_back({t.id, t.name});
      return l;
    };
    bote.aufgeben = [this](uint32_t von, uint32_t an, const std::string& t, const std::vector<uint8_t>& b) { return amt.aufgeben(von, an, t, b, jetzt); };
    funk.zufall = [this](uint8_t* d, size_t l) { u.zufall(d, l); };
    amt.zufall = [this](uint8_t* d, size_t l) { u.zufall(d, l); };
    amt.uhr = [this] { return static_cast<uint32_t>(u.uhr()); };
    amt.sende = [this](const PostNachricht& m) { return stelle.empfange(m, jetzt), true; };
    amt.speichere = [this](const std::vector<uint8_t>& d) {
      std::vector<uint8_t> b{kFassung};
      b.insert(b.end(), saat_.begin(), saat_.end());
      b.insert(b.end(), d.begin(), d.end());
      return u.speichere(b.data(), b.size());
    };
    stelle.melde = [this](const PostNachricht& m) { return amt.empfange(m, jetzt), true; };
    stelle.beginne();
    if (n > 33 && stand[0] == kFassung) amt.laden(std::vector<uint8_t>(stand + 33, stand + n));
    amt.einrichten();
    amt.adressenTauschen(false);
  }
  uint32_t jetzt = 0;
  std::string wer(const std::vector<PostTafflyn>& l, uint32_t id) const {
    for (const auto& t : l) if (id && t.id == id) return t.name;
    return "";
  }
};

Werk::Werk(const Umwelt& u, const uint8_t* stand, size_t n) : i_(new Innen(u, stand, n)) {}

void Werk::gehoert(const uint8_t* d, int n, unsigned ms) {
  if (n > 0) i_->funk.empfange(d, static_cast<size_t>(n), ms);
}

void Werk::takt(unsigned ms, bool bereit) {
  Innen& i = *i_;
  i.jetzt = ms;
  i.amt.postweg(bereit, i.funk.ich());
  i.amt.tick(ms);
  if (!bereit) return;
  i.stelle.tick(ms, true);
  if (i.raus.empty() && !i.funk.naechster(ms, i.raus)) return;
  if (!i.u.funke(i.raus.data(), static_cast<int>(i.raus.size()))) return;
  i.stelle.gefunkt(loraLuftzeitMs(i.funk.lora, i.raus.size()), ms);
  i.raus.clear();
}

void Werk::funkwerte(unsigned hz, unsigned bandbreite, int sf, int cr) {
  if (!bandbreite || sf < 5 || cr < 5) return;
  LoraEinstellung& l = i_->funk.lora;
  l.hz = hz, l.bandbreite = bandbreite, l.sf = static_cast<uint8_t>(sf), l.cr = static_cast<uint8_t>(cr);
}

void Werk::hier(int k, int zahl, unsigned id, const char* name, bool da) {
  if (!k) i_->neu.clear(), i_->geraeteNeu.clear();
  if (zahl) {
    i_->neu.push_back({id, utf8Sauber(name, 24)});
    UmschlagBote::Geraet g;
    g.id = id, g.fern = true, g.kontaktVor = da ? 0 : UINT32_MAX;
    i_->geraeteNeu.push_back(g);
  }
  if (k + 1 < zahl) return;
  i_->hier = i_->neu;
  i_->geraete = i_->geraeteNeu;
  i_->amt.tafflyns(i_->hier);
}

void Werk::bote(unsigned ms) { i_->bote.tick(ms, true); }
void Werk::antwort(unsigned wesen, unsigned nr, bool gut, const uint8_t* d, size_t n, unsigned ms) {
  i_->bote.stueck({wesen, static_cast<uint16_t>(nr), true, gut}, {d, d + n}, ms);
}
void Werk::stumm(unsigned wesen, unsigned nr, unsigned ms) { i_->bote.fehler(wesen, static_cast<uint16_t>(nr), ms); }

const char* Werk::freund(const char* karte, const char* name) {
  uint32_t id;
  const char* f = i_->amt.freundDazu(karte, utf8Sauber(name, 25), id);
  return f ? f : "";
}
const char* Werk::freundWeg(unsigned id) { return i_->amt.freundWeg(id) ? "" : "Diese Eltern stehen nicht mehr in der Liste"; }
const char* Werk::schreibe(unsigned freund, unsigned an, const char* text, unsigned ms, unsigned von) {
  const char* f = i_->amt.schreibe(freund, von, an, utf8Sauber(text, 4 * kPostText), ms);
  return f ? f : "";
}
static const char kFehlt[] = "Diesen Brief gibt es nicht mehr";
const char* Werk::gelesen(const char* nr) { return i_->amt.gelesen(nummer(nr)) ? "" : kFehlt; }
const char* Werk::nochmal(const char* nr, unsigned ms) { return i_->amt.nochmal(nummer(nr), ms) ? "" : kFehlt; }
const char* Werk::loesche(const char* nr) { return i_->amt.loesche(nummer(nr)) ? "" : kFehlt; }
unsigned Werk::ungelesen() const { return static_cast<unsigned>(i_->amt.ungelesen()); }

size_t Werk::vonWem(char* ziel, size_t max) const {
  const Innen& i = *i_;
  std::string z;
  const auto& l = i.amt.briefe();
  for (auto b = l.rbegin(); b != l.rend() && z.empty(); ++b)
    if (b->lage == PostBrief::Lage::Neu)
      if (const PostFreund* f = i.amt.freund(b->freund)) z = b->von ? i.wer(f->tafflyns, b->von) : f->name;
  const size_t n = std::min(z.size(), max - 1);
  std::memcpy(ziel, z.data(), n), ziel[n] = 0;
  return n;
}
size_t Werk::json(char* ziel, size_t max) const {
  const Innen& i = *i_;
  std::string z = "{\"da\":";
  z += i.amt.postwegBereit() ? "true" : "false";
  z += ",\"karte\":", wort(z, i.amt.karte());
  z += ",\"meldung\":", wort(z, i.amt.meldung());
  z += ",\"freunde\":[";
  for (const auto& f : i.amt.freunde()) {
    char b[24];
    if (z.back() != '[') z += ',';
    z += '{';
    zahl(z, "id", f.id());
    std::snprintf(b, sizeof b, "%03u %03u", static_cast<unsigned>(f.pruefzahl() / 1000), static_cast<unsigned>(f.pruefzahl() % 1000));
    z += "\"zahl\":\"", z += b, z += "\",\"name\":", wort(z, f.name);
    z += f.gemeldet ? ",\"gemeldet\":true,\"tafflyns\":[" : ",\"gemeldet\":false,\"tafflyns\":[";
    for (const auto& t : f.tafflyns) {
      if (z.back() != '[') z += ',';
      z += '{', zahl(z, "id", t.id), z += "\"name\":", wort(z, t.name), z += '}';
    }
    z += "]}";
  }
  z += "],\"briefe\":[";
  for (const auto& b : i.amt.briefe()) {
    const PostFreund* f = i.amt.freund(b.freund);
    if (!f) continue;
    char nr[20];
    std::snprintf(nr, sizeof nr, "%08x%08x", static_cast<unsigned>(b.nr >> 32), static_cast<unsigned>(b.nr));
    if (z.back() != '[') z += ',';
    z += "{\"nr\":\"", z += nr, z += "\",";
    zahl(z, "freund", b.freund), zahl(z, "von", b.von), zahl(z, "an", b.an), zahl(z, "zeit", b.zeit), zahl(z, "lage", static_cast<unsigned>(b.lage));
    z += "\"vonname\":", wort(z, i.wer(b.eigen() ? i.hier : f->tafflyns, b.von));
    z += ",\"anname\":", wort(z, i.wer(b.eigen() ? f->tafflyns : i.hier, b.an));
    z += ",\"text\":", wort(z, b.text), z += '}';
  }
  z += "]}";
  if (z.size() >= max) return 0;
  std::memcpy(ziel, z.c_str(), z.size() + 1);
  return z.size();
}

namespace {
void feld(std::string& z, const std::string& s) {  // | und ~ trennen, im Text stehen dafür Zeichen, die genauso aussehen
  for (char c : utf8Sauber(s, 2000)) if (c == '|') z += "\u00a6"; else if (c == '~') z += "\u223c"; else z += c;
}
size_t kopiere(const std::string& z, char* ziel) { return std::memcpy(ziel, z.c_str(), z.size() + 1), z.size(); }
}  // namespace

size_t Werk::freundeKurz(char* ziel, size_t max) const {
  std::string z;
  char b[24];
  for (const auto& f : i_->amt.freunde()) {
    const size_t vorher = z.size();
    std::snprintf(b, sizeof b, "%08x|", static_cast<unsigned>(f.id()));
    z += b, feld(z, f.name), z += f.gemeldet ? "|1" : "|0";
    for (const auto& t : f.tafflyns) {
      const size_t ohne = z.size();
      std::snprintf(b, sizeof b, "|%08x|", static_cast<unsigned>(t.id));
      z += b, feld(z, t.name);
      if (z.size() + 2 > max) { z.resize(ohne); break; }
    }
    z += '~';
    if (z.size() + 1 > max) { z.resize(vorher); break; }
  }
  const size_t n = std::min(z.size(), max - 1);
  std::memcpy(ziel, z.data(), n), ziel[n] = 0;
  return n;
}

size_t Werk::briefeKurz(char* ziel, size_t max) const {
  const Innen& i = *i_;
  std::string z;
  const auto& l = i.amt.briefe();
  for (auto b = l.rbegin(); b != l.rend(); ++b) {
    const PostFreund* f = i.amt.freund(b->freund);
    if (!f) continue;
    const size_t vorher = z.size();
    char k[64];
    std::snprintf(k, sizeof k, "%08x%08x|%08x|%u|%u|", static_cast<unsigned>(b->nr >> 32), static_cast<unsigned>(b->nr), static_cast<unsigned>(b->freund), static_cast<unsigned>(b->lage), static_cast<unsigned>(b->zeit));
    z += k;
    feld(z, i.wer(b->eigen() ? i.hier : f->tafflyns, b->von)), z += '|';
    feld(z, i.wer(b->eigen() ? f->tafflyns : i.hier, b->an)), z += '|';
    feld(z, b->text), z += '~';
    if (z.size() + 1 > max) { z.resize(vorher); break; }
  }
  const size_t n = std::min(z.size(), max - 1);
  std::memcpy(ziel, z.data(), n), ziel[n] = 0;
  return n;
}
}  // namespace postwerk
