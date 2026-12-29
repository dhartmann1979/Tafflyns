// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "tafflyn/umschlag.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "tafflyn/util.hpp"

namespace tafflyn {

std::string briefNummer(uint64_t nr) {
  std::string s(16, '0');
  for (size_t i = 16; i--; nr >>= 4) s[i] = "0123456789ABCDEF"[nr & 15];
  return s;
}
uint64_t briefNummer(const std::string& s) { return s.size() <= 16 ? std::strtoull(s.c_str(), nullptr, 16) : 0; }

// ---------------------------------------------------------------- beim Tafflyn

void Umschlag::lage(int n, uint64_t aeltester) {
  neu = std::clamp(n, 0, 99);
  if (aeltester == nr) return;                             // sonst hat ihn schon jemand anders gelesen
  nr = 0;
  von.clear();
  text.clear();
  vonId = 0;
  beilage.clear();
  d_.clear();
  stelle = 0;
  versucht = 0;
}

bool Umschlag::stueck(uint64_t brief, int teil, int teile, const std::string& d) {
  if (!brief || teile < 1 || teile > kTeile || teil < 0 || teil >= teile || d.empty()) return false;
  if (brief != nr) lage(neu, 0), nr = brief;
  if (!text.empty()) return true;
  d_.resize(static_cast<size_t>(teile));
  d_[static_cast<size_t>(teil)] = d;
  std::string s;
  for (const auto& x : d_) {
    if (x.empty()) return true;
    s += x;
  }
  d_.clear();
  const size_t p = s.find('\n');
  if (p == std::string::npos) return false;
  std::string kopf = s.substr(0, p);
  if (const size_t t = kopf.find('\t'); t != std::string::npos) {
    char* e = nullptr;
    vonId = static_cast<uint32_t>(std::strtoul(kopf.c_str() + t + 1, &e, 16));
    beilage.resize(std::min(kFernBeilage, std::strlen(e) / 2));
    if (*e != '\t' || !hexLesen(e + 1, beilage.data(), beilage.size())) beilage.clear();
    kopf.resize(t);
  }
  von = utf8Sauber(kopf, 60);
  text = utf8Sauber(s.substr(p + 1), 480);
  return !text.empty();
}

const char* kurzantwort(int i) {
  static const char* const k[kKurzantworten + 1] = {"", "Ja, gern!", "Heute nicht", "Vielen Dank!", "Bis bald!"};
  return k[i > 0 && i <= kKurzantworten ? i : 0];
}

bool Umschlag::antworte(int was) {
  if (!kurz || !gelesen || !*kurzantwort(was)) return false;
  kurzNr = gelesen;
  kurzWas = was;
  return true;
}

std::string Umschlag::antwort() const {
  const std::string s = briefNummer(text.empty() ? 0 : nr) + " " + briefNummer(gelesen);
  return kurz && kurzNr ? s + " " + briefNummer(kurzNr) + " " + std::to_string(kurzWas) : s;
}

// ---------------------------------------------------------------- bei der Basis

UmschlagBote::Haus& UmschlagBote::haus(uint32_t wesen) {
  for (auto& h : haeuser_) if (h.wesen == wesen) return h;
  haeuser_.push_back({});
  haeuser_.back().wesen = wesen;
  return haeuser_.back();
}

void UmschlagBote::tick(uint32_t ms, bool ruhig) {
  if (auftrag_ || !ruhig || !fuer) return;
  const auto geraete = d_.geraete();
  haeuser_.erase(std::remove_if(haeuser_.begin(), haeuser_.end(), [&](const Haus& h) {
    return std::none_of(geraete.begin(), geraete.end(), [&](const Geraet& g) { return g.id == h.wesen; });
  }), haeuser_.end());
  for (const auto& g : geraete) {
    if (!g.fern || g.kontaktVor > kDaMs) continue;
    Haus& h = haus(g.id);
    if (h.wartenMs && ms - h.ms < h.wartenMs) continue;
    if (tausche(g.id, h, ms)) return;
    if (Fremd f; h.brieffreund && fremd && (!h.fremdMs || ms - h.fremdMs >= kFremdMs) && fremd(g.id, f)) {
      h.fremdMs = ms | 1;
      fremdNr_ = f.nr;
      if (frage(g.id, Was::Fremd, std::string("fremd ") + (f.erst ? "1 " : "0 ") + (f.schluss ? "1 " : "0 ") + f.text)) return;
    }
    const Post p = fuer(g.id);
    if (p.neu < 0) continue;
    if (holeAb(g.id, h, ms)) return;
    if (h.neuling && !p.neu) continue;                     // noch nie Post gehabt: nicht stören
    std::string s;
    const bool lage = h.gesagt != p.neu || h.gesagtNr != p.nr || ((p.neu || (h.gelesenMs && ms - h.gelesenMs < kKurzMs)) && ms - h.ms > kNachsehenMs);
    if (lage) {
      s = "post " + std::to_string(p.neu) + " " + briefNummer(p.nr) + (kurz ? " " + briefNummer(h.kurz) : "");
      h.gesagt = p.neu;
      h.gesagtNr = p.nr;
    } else if (p.nr && h.dort != p.nr) {
      if (h.bringt != p.nr) h.bringt = p.nr, h.teil = 0;
      char id[16] = "";
      if (h.brieffreund && p.vonId) std::snprintf(id, sizeof id, "\t%08X\t", static_cast<unsigned>(p.vonId));
      const std::string alles = p.von + id + (*id ? hexText(p.beilage.data(), p.beilage.size()) : "") + "\n" + p.text;
      const int teile = static_cast<int>((alles.size() + kStueck - 1) / kStueck);
      if (h.teil >= teile || teile > Umschlag::kTeile) {   // alles geschickt und doch nicht da
        h.teil = 0;
        h.ms = ms;
        h.wartenMs = kNachsehenMs;
        continue;
      }
      s = "postteil " + briefNummer(p.nr) + " " + std::to_string(h.teil) + " " + std::to_string(teile) + " :" + alles.substr(static_cast<size_t>(h.teil) * kStueck, kStueck);
      ++h.teil;
    } else {
      continue;
    }
    h.ms = ms;
    h.wartenMs = 0;
    h.neuling = false;
    if (!frage(g.id, lage ? Was::Lage : Was::Teil, s)) h.gesagt = -1, h.teil = 0, h.wartenMs = kPauseMs;
    return;
  }
}

bool UmschlagBote::frage(uint32_t wesen, Was was, const std::string& s) {
  antwort_.clear();
  wer_ = wesen;
  was_ = was;
  auftrag_ = d_.frage(wesen, s);
  return auftrag_ != 0;
}

// Nennt dem Tafflyn die Adresse dieses Haushalts und holt die, die es bei Besuchen bekommen hat
bool UmschlagBote::tausche(uint32_t wesen, Haus& h, uint32_t ms) {
  Postadresse d{};
  if (!adresse || (h.karteWarten && ms - h.karteMs < h.karteWarten) || !adresse(d)) return false;
  char q[24];
  std::snprintf(q, sizeof q, "postkarte %08X ", static_cast<unsigned>(h.karteQuittung));
  h.karteMs = ms;
  h.karteWarten = kPauseMs;                                // falls die Antwort ausbleibt
  return frage(wesen, Was::Karte, q + (d == Postadresse{} ? "-" : hexText(d.data(), d.size())));
}

void UmschlagBote::getauscht(uint32_t wesen, Haus& h, uint32_t ms) {
  h.brieffreund = true;
  h.karteQuittung = 0;
  h.karteMs = ms;
  h.karteWarten = kAbholenMs;
  Adresse a;                                               // „<nr 8> <id 8> <adresse 128> <name>“
  if (antwort_.size() < 148 || antwort_[8] != ' ' || antwort_[17] != ' ' || antwort_[146] != ' ') return;
  a.id = static_cast<uint32_t>(std::strtoul(antwort_.substr(9, 8).c_str(), nullptr, 16));
  a.name = utf8Sauber(antwort_.substr(147), 24);
  if (!a.id || a.name.empty() || !hexLesen(antwort_.substr(18, 128), a.d.data(), a.d.size())) return;
  if (besuch) besuch(wesen, a);
  h.karteQuittung = static_cast<uint32_t>(std::strtoul(antwort_.substr(0, 8).c_str(), nullptr, 16));
  h.karteWarten = 1000;                                    // gleich quittieren, vielleicht hat es noch eine
}

// Fragt ab und zu, ob ein Tafflyn etwas für ferne Freunde geschrieben hat, und nennt ihm dabei, wen es dort gibt
bool UmschlagBote::holeAb(uint32_t wesen, Haus& h, uint32_t ms) {
  if (!ferne || !aufgeben || (!h.quittung && h.besucht && ms - h.abholMs < kAbholenMs)) return false;
  const std::vector<Ferner> alle = ferne();
  if (alle.empty() && !h.quittung) return false;
  std::string s = "fernpost " + std::to_string(h.quittung) + " ";
  size_t n = 0;
  for (size_t i = 0; i < alle.size() && n < kFernFreunde; ++i) {  // bei vielen reihum
    const Ferner& f = alle[(i + h.runde) % alle.size()];
    char id[12];
    std::snprintf(id, sizeof id, "%08X:", static_cast<unsigned>(f.id));
    std::string name = utf8Sauber(f.name, 24);
    std::replace(name.begin(), name.end(), ';', ' ');
    if (name.empty() || s.size() + name.size() + 10 > kListe) continue;
    s += (n++ ? ";" : "") + std::string(id) + name;
  }
  ++h.runde;
  h.besucht = true;
  h.abholMs = ms;
  return frage(wesen, Was::Abholen, s);
}

void UmschlagBote::abgeholt(uint32_t wesen, Haus& h) {
  h.quittung = 0;                                          // hat es gehört
  char* p = nullptr;
  const long nr = std::strtol(antwort_.c_str(), &p, 10);
  if (nr <= 0 || nr > 0xFFFF || *p != ' ' || antwort_.size() < static_cast<size_t>(p - antwort_.c_str()) + 11) return;
  const uint32_t an = static_cast<uint32_t>(std::strtoul(p + 1, &p, 16));
  if (*p != ' ') return;
  std::string rest = p + 1;
  std::vector<uint8_t> beilage;
  if (const size_t z = rest.find('\n'); z != std::string::npos) {
    beilage.resize(std::min(kFernBeilage, (rest.size() - z - 1) / 2));
    if (!hexLesen(rest.substr(z + 1), beilage.data(), beilage.size())) beilage.clear();
    rest.resize(z);
  }
  const std::string text = utf8Sauber(rest, kFernText);
  const int wie = std::abs(h.zuletzt) == nr ? (h.zuletzt > 0 ? 1 : -1) : text.empty() ? -1 : aufgeben(wesen, an, text, beilage);
  if (wie) h.zuletzt = h.quittung = wie * static_cast<int>(nr);
}

bool UmschlagBote::stueck(const Stueck& s, const std::vector<uint8_t>& daten, uint32_t ms) {
  if (!auftrag_ || s.nr != auftrag_ || s.wesen != wer_) return false;
  if (antwort_.size() < 700) antwort_.append(daten.begin(), daten.end());
  if (!s.letztes) return true;
  auftrag_ = 0;
  Haus& h = haus(s.wesen);
  if (was_ == Was::Karte) {                                // ältere Firmware kennt das nicht
    if (s.ok) getauscht(s.wesen, h, ms);
    else h.brieffreund = false, h.karteMs = ms, h.karteWarten = kStummMs;
    return true;
  }
  if (was_ == Was::Fremd) {
    if (fremdFertig) fremdFertig(fremdNr_, s.wesen, s.ok ? utf8Sauber(antwort_, 160) : std::string());
    return true;
  }
  if (was_ == Was::Abholen) {                              // ältere Firmware kennt das nicht: in 20 Minuten wieder
    if (s.ok) abgeholt(s.wesen, h);
    else h.quittung = 0;
    return true;
  }
  h.ms = ms;
  if (!s.ok || (antwort_.size() != 33 && (antwort_.size() != 52 || !kurz))) {                    // ältere Firmware oder noch im Ei
    h.gesagt = -1;
    h.wartenMs = kStummMs;
    return true;
  }
  h.dort = briefNummer(antwort_.substr(0, 16));
  if (was_ == Was::Lage && h.dort != h.gesagtNr) h.teil = 0;           // zum Beispiel neu gestartet
  if (const uint64_t nr = briefNummer(antwort_.substr(17, 16)); nr && gelesen) {
    if (nr != h.gelesen) h.gelesen = nr, h.gelesenMs = ms | 1;
    gelesen(nr);
  }
  if (antwort_.size() == 52) {
    const uint64_t nr = briefNummer(antwort_.substr(34, 16));
    if (nr != h.kurz && kurz(nr, kurzantwort(antwort_[51] - '0'))) h.kurz = nr, h.gesagt = -1;  // gleich quittieren
  }
  return true;
}

bool UmschlagBote::fehler(uint32_t wesen, uint16_t nr, uint32_t ms) {
  if (!auftrag_ || nr != auftrag_ || wesen != wer_) return false;
  auftrag_ = 0;
  Haus& h = haus(wesen);
  if (was_ == Was::Karte) return true;                     // versucht es nach kPauseMs wieder
  if (was_ == Was::Fremd) { if (fremdFertig) fremdFertig(fremdNr_, wesen, {}); return true; }
  if (was_ == Was::Abholen) { h.ms = ms, h.wartenMs = kPauseMs; return true; }
  h.gesagt = -1;                                           // von vorn: Doppeltes schadet nicht
  h.teil = 0;
  h.ms = ms;
  h.wartenMs = kPauseMs;
  return true;
}

}  // namespace tafflyn
