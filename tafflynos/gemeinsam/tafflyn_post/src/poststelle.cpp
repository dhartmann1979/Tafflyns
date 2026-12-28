// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "tafflyn/poststelle.hpp"

#ifndef TAFFLYN_OHNE_DATEIEN
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "tafflyn/crypto.hpp"
#include "tafflyn/util.hpp"

namespace tafflyn {

namespace {
constexpr uint32_t kPausen[] = {60000, 300000};            // nach dem ersten und zweiten Fehlversuch
constexpr uint32_t kNochmalMs = 60000;                     // so lange auf die Quittung der Basis warten
constexpr uint32_t kZeitAnfang = 1767225600;               // 1.1.2026, solange niemand die Uhrzeit kennt
constexpr const char* kPost = "TP1:";
constexpr const char* kProbe = "TP0:";
const char kZeichen[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

bool vorbei(uint32_t ms, uint32_t wann) { return static_cast<int32_t>(ms - wann) >= 0; }

#ifndef TAFFLYN_OHNE_DATEIEN
struct Datei {
  FILE* f;
  ~Datei() { if (f) std::fclose(f); }
};
#endif
}  // namespace

std::string base64(const std::vector<uint8_t>& d) {
  std::string s;
  for (size_t i = 0; i < d.size(); i += 3) {
    const size_t n = std::min<size_t>(3, d.size() - i);
    const uint32_t w = static_cast<uint32_t>(d[i] << 16 | (n > 1 ? d[i + 1] << 8 : 0) | (n > 2 ? d[i + 2] : 0));
    for (size_t k = 0; k < 4; ++k) s += k <= n ? kZeichen[w >> (18 - 6 * k) & 63] : '=';
  }
  return s;
}

bool ausBase64(const std::string& s, std::vector<uint8_t>& d) {
  d.clear();
  if (s.size() % 4) return false;
  const size_t fuell = s.size() > 1 && s.back() == '=' ? 1 + (s[s.size() - 2] == '=') : 0;
  uint32_t w = 0;
  for (size_t i = 0; i < s.size(); ++i) {
    const char* z = i + fuell >= s.size() ? kZeichen : std::strchr(kZeichen, s[i]);
    if (!z || !*z) return d.clear(), false;
    w = w << 6 | static_cast<uint32_t>(z - kZeichen);
    if (i % 4 == 3) for (int b = 16; b >= 0; b -= 8) d.push_back(static_cast<uint8_t>(w >> b));
  }
  d.resize(d.size() - fuell);
  return true;
}

Poststelle::Poststelle(MeshFunk& f, std::string ordner) : f_(f), ordner_(std::move(ordner)) {
  f_.text = [this](const MeshKnoten& von, const std::string& t) { return angekommen(von, t); };
  f_.fremd = [this](const MeshKnoten& von, const std::string& name, uint32_t zeit, const std::string& t) { return fremdAngekommen(von, name, zeit, t); };
  f_.bestaetigt = [this](uint32_t ack) {
    // Auch verspätet: Es zählt, was wirklich ankam
    for (auto& a : aus_) if (a.offen() && a.versuche && a.ack == ack) {
      if (&a == laufend()) laufTeil_ = 0;
      ++gesendet_;
      return setze(a, PostStand::Angekommen);
    }
  };
}

std::string Poststelle::pfad(uint32_t lnr) const {
  char b[16];
  std::snprintf(b, sizeof b, "/%08x.tpp", static_cast<unsigned>(lnr));
  return ordner_ + b;
}

void Poststelle::vergiss(uint32_t lnr) const {
#ifndef TAFFLYN_OHNE_DATEIEN
  if (!ordner_.empty()) std::remove(pfad(lnr).c_str());
#endif
}

bool Poststelle::beginne() {
  ein_.clear();
  lnr_ = 0;
  if (ordner_.empty()) return true;
#ifndef TAFFLYN_OHNE_DATEIEN
  mkdir(ordner_.c_str(), 0775);
  DIR* d = opendir(ordner_.c_str());
  if (!d) return false;
  while (const dirent* e = readdir(d)) {
    unsigned n;
    int l = 0;
    if (std::sscanf(e->d_name, "%8x.tpp%n", &n, &l) == 1 && l == 12 && !e->d_name[12]) ein_.push_back({n, false, 0});
  }
  closedir(d);
  std::remove((ordner_ + "/halb.tmp").c_str());
  std::sort(ein_.begin(), ein_.end(), [](const Ein& a, const Ein& b) { return a.lnr < b.lnr; });
  if (!ein_.empty()) lnr_ = ein_.back().lnr;
#endif
  return true;
}

// Datei: Absender (32), Päckchen, Prüfwert (4). Erst schreiben und zurücklesen, dann bestätigt der Funk den Empfang
bool Poststelle::angekommen(const MeshKnoten& von, const std::string& t) {
  if (t.compare(0, 4, kProbe) == 0) return true;
  std::vector<uint8_t> d(von.begin(), von.end()), inhalt;
  if (t.compare(0, 4, kPost) != 0 || !ausBase64(t.substr(4), inhalt) || inhalt.size() <= kPostKopf || inhalt.size() > kPostPaket) return false;
  d.insert(d.end(), inhalt.begin(), inhalt.end());
  uint8_t h[32];
  Sha256 s;
  s.update(d.data(), d.size());
  s.final(h);
  uint64_t wert;
  std::memcpy(&wert, h, sizeof wert);
  if (std::find(gesehen_.begin(), gesehen_.end(), wert) != gesehen_.end()) return true;  // nur die Bestätigung ging verloren
  if (ein_.size() >= kEinMax) return false;
  const uint32_t lnr = lnr_ + 1;
  if (ordner_.empty()) {
    ein_.push_back({lnr, false, 0, std::move(d)});
  } else {
#ifndef TAFFLYN_OHNE_DATEIEN
  d.insert(d.end(), h, h + 4);
  const std::string halb = ordner_ + "/halb.tmp";
  {
    Datei f{std::fopen(halb.c_str(), "wb")};
    if (!f.f || std::fwrite(d.data(), 1, d.size(), f.f) != d.size() || std::fflush(f.f) != 0 || fsync(fileno(f.f)) != 0) return false;
  }
  if (std::rename(halb.c_str(), pfad(lnr).c_str()) != 0) return false;
  PostNachricht probe;
  if (!lies(lnr, probe) || probe.d != inhalt) return std::remove(pfad(lnr).c_str()), false;
  ein_.push_back({lnr, false, 0});
#endif
  }
  lnr_ = lnr;
  gesehen_[gesehenAb_++ % gesehen_.size()] = wert;
  ++empfangen_;
  return true;
}

// Ein anderer Nutzer schreibt von Hand. false = ohne Bestätigung, dann sieht er, dass es nicht ankam
bool Poststelle::fremdAngekommen(const MeshKnoten& von, const std::string& name, uint32_t zeit, const std::string& t) {
  if (!fremde_ || !verbunden_ || t.compare(0, 4, kPost) == 0 || t.compare(0, 4, kProbe) == 0) return false;
  const uint32_t wert = fnv1a(t.data(), t.size(), fnv1a(von.data(), von.size()) ^ zeit) | 1;
  if (std::find(fremdGesehen_.begin(), fremdGesehen_.end(), wert) != fremdGesehen_.end()) return true;
  if (fremd_.size() >= kFremdMax) return false;
  Fremd f;
  f.m.typ = PostNachricht::Typ::Fremd;
  f.m.lnr = fremdNr_ = (fremdNr_ + 1) | 0x80000000u;       // Päckchen zählen von 1 an
  f.m.knoten = von;
  f.m.name = name;
  f.m.text = utf8Sauber(t, kMeshText);
  if (f.m.text.empty()) return false;
  fremd_.push_back(std::move(f));
  fremdGesehen_[fremdAb_++ % fremdGesehen_.size()] = wert;
  return true;
}

bool Poststelle::lies(uint32_t lnr, PostNachricht& m) const {
  if (ordner_.empty()) {
    const auto e = std::find_if(ein_.begin(), ein_.end(), [&](const Ein& x) { return x.lnr == lnr; });
    if (e == ein_.end() || e->d.size() <= 32) return false;
    m.typ = PostNachricht::Typ::Da;
    m.lnr = lnr;
    std::copy(e->d.begin(), e->d.begin() + 32, m.knoten.begin());
    m.d.assign(e->d.begin() + 32, e->d.end());
    return true;
  }
#ifdef TAFFLYN_OHNE_DATEIEN
  return false;
#else
  Datei f{std::fopen(pfad(lnr).c_str(), "rb")};
  std::vector<uint8_t> b(32 + kPostPaket + 4 + 1);
  if (!f.f) return false;
  b.resize(std::fread(b.data(), 1, b.size(), f.f));
  if (b.size() <= 32 + kPostKopf + 4 || b.size() > 32 + kPostPaket + 4) return false;
  uint8_t h[32];
  Sha256 s;
  s.update(b.data(), b.size() - 4);
  s.final(h);
  if (std::memcmp(h, b.data() + b.size() - 4, 4) != 0) return false;
  m.typ = PostNachricht::Typ::Da;
  m.lnr = lnr;
  std::copy(b.begin(), b.begin() + 32, m.knoten.begin());
  m.d.assign(b.begin() + 32, b.end() - 4);
  return true;
#endif
}

void Poststelle::setze(Aus& a, PostStand s, const char* grund) {
  if (a.stand == s) return;
  a.stand = s;
  a.grund = grund;
  a.gemeldet = false;
  if (s == PostStand::Gescheitert) ++gescheitert_;
}

void Poststelle::empfange(const PostNachricht& m, uint32_t ms) {
  using T = PostNachricht::Typ;
  if (m.typ == T::Ab || m.typ == T::Antwort) return aufgeben(m, ms);
  if (m.typ == T::Freunde) {
    f_.kontakte(m.freunde);
    if (fremde_ && !m.fremde) fremd_.clear();
    fremde_ = m.fremde;
    f_.fremde(m.fremde, m.bekannte);
    if (m.zeit) uhr_ = m.zeit, uhrMs_ = ms;
    for (auto& a : aus_)
      if (a.offen() && !a.text.empty()) {
        if (!fremde_) setze(a, PostStand::Gescheitert, "Ausgeschaltet");
      } else if (a.offen() && std::find(m.freunde.begin(), m.freunde.end(), a.an) == m.freunde.end()) setze(a, PostStand::Gescheitert, "Kein Freund mehr");
    return;
  }
  if (m.typ != T::Ok) return;
  if (m.lnr >> 31) return void(fremd_.erase(std::remove_if(fremd_.begin(), fremd_.end(), [&](const Fremd& f) { return f.m.lnr == m.lnr; }), fremd_.end()));
  const auto i = std::find_if(ein_.begin(), ein_.end(), [&](const Ein& e) { return e.lnr == m.lnr; });
  if (i == ein_.end()) return;
  vergiss(m.lnr);
  ein_.erase(i);
}

void Poststelle::aufgeben(const PostNachricht& m, uint32_t ms) {
  const bool antwort = m.typ == PostNachricht::Typ::Antwort;
  const uint8_t teil = antwort ? 1 : m.teil;
  auto ablehnen = [&](const char* grund) {
    PostNachricht r;
    r.typ = PostNachricht::Typ::Stand;
    r.nr = m.nr;
    r.teil = teil;
    r.stand = PostStand::Gescheitert;
    r.grund = grund;
    melde(r);
  };
  if (antwort ? m.text.empty() || m.text.size() > kMeshText : m.d.empty() || m.d.size() > kPostPaket) return ablehnen("Zu groß");
  const auto& k = f_.kontakte();
  if (antwort) {
    if (!fremde_ || !f_.kennt(m.knoten)) return ablehnen("Dieser Knoten ist unbekannt");
  } else if (std::none_of(k.begin(), k.end(), [&](const auto& x) { return x.id == m.knoten; })) return ablehnen("Kein Freund dieser Poststelle");
  auto alt = std::find_if(aus_.begin(), aus_.end(), [&](const Aus& a) { return a.nr == m.nr && a.teil == teil; });
  if (alt != aus_.end()) {
    // Kennt die Basis den Ausgang schon und fragt wieder, will sie das Päckchen wirklich noch einmal senden
    if ((alt->offen() || !alt->gemeldet) && alt->an == m.knoten && alt->d == m.d && alt->text == m.text) return void(alt->gemeldet = false);
    if (&*alt == laufend()) laufTeil_ = 0;
    aus_.erase(alt);
  }
  if (aus_.size() >= kAusMax) {
    const auto fertig = std::find_if(aus_.begin(), aus_.end(), [](const Aus& a) { return !a.offen() && a.gemeldet; });
    if (fertig == aus_.end()) return ablehnen("Lager voll");
    aus_.erase(fertig);
  }
  Aus a;
  a.nr = m.nr;
  a.teil = teil;
  a.an = m.knoten;
  a.d = m.d;
  a.text = m.text;
  a.faellig = a.seit = ms;
  aus_.push_back(std::move(a));
}

size_t Poststelle::wartend() const { return static_cast<size_t>(std::count_if(aus_.begin(), aus_.end(), [](const Aus& a) { return a.offen(); })); }

uint32_t Poststelle::luftLetzteStunde(uint32_t ms) const {
  uint32_t s = 0;
  for (const auto& l : luft_) if (ms - l.ms < kStundeMs) s += l.dauer;
  return s;
}

bool Poststelle::darfFunken(uint32_t ms) const { return luftLetzteStunde(ms) < kLuftMs; }

void Poststelle::gefunkt(uint32_t dauer, uint32_t ms) { luft_.push_back({ms, dauer, false}); }

uint32_t Poststelle::stempel(uint32_t ms) { return letzteZeit_ = std::max(std::max(zeit(ms), kZeitAnfang), letzteZeit_ + 1); }

Poststelle::Aus* Poststelle::laufend() {
  for (auto& a : aus_) if (laufTeil_ && a.nr == laufNr_ && a.teil == laufTeil_) return &a;
  return nullptr;
}

void Poststelle::ohneAntwort(uint32_t ms) {
  Aus* a = laufend();
  laufTeil_ = 0;
  if (!a || !a->offen()) return;
  if (a->versuche >= kVersuche) return setze(*a, PostStand::Gescheitert, "Keine Antwort");
  if (a->versuche == kVersuche - 1) f_.vergissWeg(a->an);  // zuletzt noch einmal in alle Richtungen
  // Wer gerade nicht antwortet, bekommt auch die übrigen Päckchen erst später: spart Sendezeit
  const MeshKnoten an = a->an;
  const uint32_t wann = ms + kPausen[a->versuche - 1];
  for (auto& x : aus_) if (x.offen() && x.an == an && !vorbei(x.faellig, wann)) x.faellig = wann;
}

void Poststelle::tick(uint32_t ms, bool verbunden) {
  while (!luft_.empty() && ms - luft_.front().ms >= kStundeMs) luft_.pop_front();
  if (laufTeil_ && vorbei(ms, wartenBis_)) ohneAntwort(ms);
  for (auto& a : aus_) if (a.offen() && ms - a.seit >= kVerfallMs) setze(a, PostStand::Gescheitert, "Zu lange gewartet");
  const auto texte = std::count_if(luft_.begin(), luft_.end(), [](const Luft& l) { return l.text; });
  if (!laufTeil_ && darfFunken(ms) && static_cast<size_t>(texte) < kTexteStunde) {
    for (auto& a : aus_) {
      if (!a.offen() || !vorbei(ms, a.faellig)) continue;
      uint32_t warte = 0;
      if (!a.zeit) a.zeit = stempel(ms);
      if (!f_.sende(a.an, a.zeit, static_cast<uint8_t>(a.versuche), a.text.empty() ? kPost + base64(a.d) : a.text, ms, a.ack, warte)) break;
      ++a.versuche;
      setze(a, PostStand::Gesendet);
      luft_.push_back({ms, 0, true});
      a.faellig = wartenBis_ = ms + warte + loraLuftzeitMs(f_.lora, 190);
      laufNr_ = a.nr;
      laufTeil_ = a.teil;
      break;
    }
  }
  if (verbunden && !verbunden_) {
    for (auto& a : aus_) a.gemeldet = false;
    for (auto& e : ein_) e.gemeldet = false;
    for (auto& f : fremd_) f.gemeldet = false;
  }
  verbunden_ = verbunden;
  if (!verbunden) return;
  for (auto& a : aus_) {
    if (a.gemeldet) continue;
    PostNachricht m;
    m.typ = PostNachricht::Typ::Stand;
    m.nr = a.nr;
    m.teil = a.teil;
    m.stand = a.stand;
    m.grund = a.grund;
    if (!melde(m)) return;
    a.gemeldet = true;
  }
  for (auto& f : fremd_) {
    if (f.gemeldet && ms - f.ms < kNochmalMs) continue;
    if (!melde(f.m)) return;
    f.gemeldet = true;
    f.ms = ms;
  }
  for (size_t i = 0; i < std::min(ein_.size(), kOhneQuittung); ++i) {
    Ein& e = ein_[i];
    if (e.gemeldet && ms - e.ms < kNochmalMs) continue;
    PostNachricht m;
    if (!lies(e.lnr, m)) {                                 // beschädigt: Der Absender schickt es noch einmal
      vergiss(e.lnr);
      gesehen_.fill(0);
      ein_.erase(ein_.begin() + static_cast<long>(i));
      return;
    }
    if (!melde(m)) return;
    e.gemeldet = true;
    e.ms = ms;
  }
}

}  // namespace tafflyn
