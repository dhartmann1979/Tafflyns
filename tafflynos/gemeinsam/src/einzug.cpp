// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "tafflyn/einzug.hpp"

#include <string.h>

namespace tafflyn {

namespace {
constexpr uint8_t kKoffer = 7, kAbreise = 17;  // NestFern in nest.hpp, das hier niemand einbinden kann
constexpr size_t kHuelle = 10;                 // „ALFS“, Version, Länge, siehe wrapBlob
constexpr const char* kStumm = "Das Gerät antwortet nicht mehr. Sieh bitte nach, ob dort schon ein neues Ei wartet.";

uint32_t crc(const uint8_t* p, size_t n) {  // wie crc32 in util.hpp, das die Standardbibliothek braucht
  uint32_t c = 0xFFFFFFFFu;
  while (n--) {
    c ^= *p++;
    for (int i = 0; i < 8; ++i) c = c >> 1 ^ (0xEDB88320u & (0u - (c & 1)));
  }
  return ~c;
}
uint32_t u32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | static_cast<uint32_t>(p[3]) << 24; }

struct Kopf { uint32_t kennung, id, fassung, roh; uint8_t stufe, form; unsigned tage; char name[25]; };

// SicherungKopf aus sicherung.cpp, samt Prüfsumme über alles
bool lies(const uint8_t* d, size_t n, Kopf& k) {
  if (n < kHuelle + 4 + 32 || memcmp(d, "ALFS", 4) || (d[4] | d[5] << 8) != 1) return false;
  const size_t m = u32(d + 6);
  if (m != n - kHuelle - 4 || crc(d + kHuelle, m) != u32(d + kHuelle + m)) return false;
  d += kHuelle;
  const size_t l = d[16];
  if (l > 24 || 17 + l + 13 > m) return false;
  k.kennung = u32(d), k.id = u32(d + 4), k.fassung = u32(d + 8);
  memcpy(k.name, d + 17, l), k.name[l] = 0;
  d += 17 + l;
  k.stufe = d[0], k.form = d[1], k.tage = d[2] | d[3] << 8, k.roh = u32(d + 9);
  return k.kennung != 0;
}
bool enthaelt(const uint8_t* d, size_t n, const char* t) {
  const size_t l = strlen(t);
  for (size_t i = 0; i + l <= n; ++i) if (!memcmp(d + i, t, l)) return true;
  return false;
}
}  // namespace

void Einzug::sage(const char* t, size_t n) {
  if (!n) n = strlen(t);
  if (n >= sizeof meldung_) for (n = sizeof meldung_ - 1; n && (t[n] & 0xC0) == 0x80;) --n;  // kein halber Buchstabe
  memcpy(meldung_, t, n), meldung_[n] = 0;
}

void Einzug::lade(const EinzugEintrag* l, size_t n) {
  n_ = 0;
  for (size_t i = 0; i < n && n_ < kPlaetze; ++i) if (l[i].lage && l[i].kennung) l_[n_++] = l[i];
}

EinzugEintrag* Einzug::finde(uint32_t kennung) {
  for (size_t i = 0; i < n_; ++i) if (l_[i].kennung == kennung) return &l_[i];
  return nullptr;
}

const char* Einzug::beginne(uint32_t id, uint32_t s) {
  if (!id) return "Dieses Tafflyn kenne ich nicht.";
  if (schritt_ != Schritt::Ruhe) return "Es zieht gerade schon jemand ein.";
  for (size_t i = 0; i < n_; ++i) if (l_[i].lage == EinzugEintrag::Abreise) return "Ein Einzug ist noch nicht abgeschlossen.";
  if (n_ == kPlaetze) return "In Tafflyns Welt ist keine Wohnung mehr frei.";
  schritt_ = Schritt::Packt;
  wer_ = id, kennung_ = 0, seit_ = s, versuche_ = 0, nr_ = 0;
  meldung_[0] = 0;
  frageKoffer(s);
  return "";
}

void Einzug::frageKoffer(uint32_t s) {
  zuletzt_ = s;
  sieht_ = false;
  nr_ = h_.frage(wer_, kKoffer, nullptr, 0);
}

void Einzug::frageAbreise(EinzugEintrag& e, uint32_t s) {
  zuletzt_ = s;
  sieht_ = false;
  vorher_ = e.gefragt;
  e.gefragt = 1;
  // Erst merken, dann fragen: Fällt jetzt der Strom aus, darf niemand glauben, die Bitte sei nie hinausgegangen
  if (!vorher_ && !merke()) { e.gefragt = 0; return; }
  uint8_t w[8 + 2 + sizeof kWeltName - 1] = {};
  for (int i = 0; i < 4; ++i) w[i] = static_cast<uint8_t>(e.kennung >> 8 * i), w[4 + i] = static_cast<uint8_t>(e.fassung >> 8 * i);
  w[8] = sizeof kWeltName - 1;
  memcpy(w + 10, kWeltName, sizeof kWeltName - 1);
  nr_ = h_.frage(e.id, kAbreise, w, sizeof w);
  if (!nr_ && !vorher_) e.gefragt = 0;  // sie ging gar nicht hinaus
}

void Einzug::tick(uint32_t s) {
  if (schritt_ == Schritt::Ruhe) {  // nach einem Neustart geht es dort weiter, wo es stand
    for (size_t i = 0; i < n_ && schritt_ == Schritt::Ruhe; ++i)
      if (l_[i].lage == EinzugEintrag::Abreise) schritt_ = Schritt::Reist, wer_ = l_[i].id, kennung_ = l_[i].kennung, seit_ = s, zuletzt_ = s, frisch_ = false;
    return;
  }
  const uint32_t her = s - seit_;
  if (schritt_ == Schritt::Packt) {
    if (nr_ || s - zuletzt_ < kNochmalS) return;
    if (her > kAufgebenS || versuche_ >= kVersuche) return bleibt("Das Gerät war nicht zu erreichen. Es bleibt, wo es ist.");
    return frageKoffer(s);
  }
  EinzugEintrag* e = finde(kennung_);
  if (!e || e->lage != EinzugEintrag::Abreise) { schritt_ = Schritt::Ruhe; return; }
  const bool lange = her > kAufgebenS;
  if (lange && e->gefragt) sage(kStumm);
  if (nr_ || s - zuletzt_ < (lange ? 60 : kNochmalS)) return;
  if (lange && !e->gefragt) return bleibt("Das Gerät war nicht zu erreichen. Es bleibt, wo es ist.");
  // Ein alter Koffer zählt nicht: Lebt es dort noch, hat es inzwischen Neues erlebt, das mit soll
  if (!frisch_ || s - gepackt_ > kFrischS) return siehNach(s);
  frageAbreise(*e, s);
}

void Einzug::siehNach(uint32_t s) {
  frageKoffer(s);
  sieht_ = nr_ != 0;
}

void Einzug::nimm(const uint8_t* d, size_t n, uint32_t s) {
  Kopf k;
  if (!lies(d, n, k) || k.id != wer_) {  // unterwegs beschädigt
    if (++versuche_ >= kVersuche) bleibt("Der Koffer kam nicht heil an. Es bleibt, wo es ist.");
    return;
  }
  EinzugEintrag* e = finde(k.kennung);
  // Dieselbe Fassung: Es ist nie wirklich ausgezogen und hat dort weitergelebt, der Koffer vom Gerät ist der neuere. Eine höhere kommt aus
  // einer Sicherung und kann weniger wissen, darüber entscheidet nicht der Funk
  const bool doppelt = e && e->lage == EinzugEintrag::Wohnt && k.fassung == e->fassung;
  if (e && ((e->lage == EinzugEintrag::Wohnt && !doppelt) || (e->lage == EinzugEintrag::Rueckweg && k.fassung <= e->fassung)))
    return bleibt("Es wohnt schon hier. Auf dem Gerät lebt es noch einmal, aus einer Sicherung.");
  if (k.tage < kAusgewachsenTage) return bleibt("Es ist noch nicht ausgewachsen.");
  if (kennung_ && kennung_ != k.kennung) return bleibt("Auf dem Gerät lebt inzwischen jemand anderes.");
  if (!h_.legeKoffer(k.kennung, d, n)) return bleibt("Die Basis konnte den Koffer nicht speichern. Es bleibt, wo es ist.");
  const bool neu = !e;
  if (neu) e = &l_[n_++], *e = EinzugEintrag();
  e->kennung = kennung_ = k.kennung;
  e->id = k.id, e->fassung = k.fassung, e->stufe = k.stufe, e->form = k.form;
  e->lage = EinzugEintrag::Abreise, e->gefragt = 0;
  strcpy(e->name, k.name);
  h_.aussehen(k.id, *e);
  if (!merke()) return bleibt("Die Basis konnte den Einzug nicht speichern. Es bleibt, wo es ist.");
  schritt_ = Schritt::Reist;
  gepackt_ = s, frisch_ = true;
  frageAbreise(*e, s);
}

bool Einzug::antwort(unsigned nr, uint8_t lage, const uint8_t* d, size_t n, uint32_t s) {
  if (!nr || nr != nr_) return false;
  nr_ = 0;
  zuletzt_ = s;
  const char* const text = reinterpret_cast<const char*>(d);
  if (schritt_ == Schritt::Packt) {
    if (lage == 1) nimm(d, n, s);
    else if (lage == 2) bleibt(n ? text : "Das Gerät möchte gerade nicht.", n);
    else if (lage == 6) bleibt("Dafür braucht die Funkbrücke eine neuere Fassung.");
    else ++versuche_;
    return true;
  }
  EinzugEintrag* e = finde(kennung_);
  if (!e) return true;
  if (sieht_) nachgesehen(*e, lage, d, n, s);
  else if (lage == 1) wohnt(*e);
  else if (lage == 2 && !vorher_) bleibt(n ? text : "Das Gerät möchte gerade nicht.", n);
  else if (lage == 2) {  // Es kann schon ausgezogen sein und neu angefangen haben. Wer lebt dort jetzt?
    siehNach(s);
  } else if (lage == 6 && !vorher_) {  // Die Brücke hat sie nicht angenommen. Bei 3 bis 5 kann sie angekommen sein, nur die Antwort nicht
    e->gefragt = 0;
    merke();
  }
  return true;
}

void Einzug::nachgesehen(EinzugEintrag& e, uint8_t lage, const uint8_t* d, size_t n, uint32_t s) {
  sieht_ = false;
  Kopf k;
  if (lage == 1 && lies(d, n, k)) {
    if (k.kennung != e.kennung) e.gefragt ? wohnt(e) : bleibt("Auf dem Gerät lebt inzwischen jemand anderes.");
    else if (k.fassung != e.fassung) bleibt("Es lebt weiter auf dem Gerät.");
    else nimm(d, n, s);  // Es ist noch da, denn wer auszieht, gibt keinen Koffer mehr heraus: mit dem neuen noch einmal
  } else if (lage == 2 && enthaelt(d, n, "kein Ei ausgesucht")) {  // aus app_main.cpp des Mainmoduls
    if (e.gefragt) wohnt(e);
    else bleibt("Auf dem Gerät wartet ein neues Ei.");
  }
}

void Einzug::wohnt(EinzugEintrag& e) {
  e.lage = EinzugEintrag::Wohnt, e.gefragt = 0, e.seit = h_.uhr();
  // Geht das nicht auf die Karte, steht dort weiter „gefragt“, und nach einem Neustart klärt es sich erneut
  sage(merke() ? "" : "Die Basis konnte den Einzug noch nicht speichern.");
  schritt_ = Schritt::Ruhe;
  nr_ = 0;
}

void Einzug::bleibt(const char* warum, size_t n) {
  sage(warum, n);
  schritt_ = Schritt::Ruhe;
  nr_ = 0;
  if (EinzugEintrag* e = kennung_ ? finde(kennung_) : nullptr; e && e->lage == EinzugEintrag::Abreise) entferne(e);
}

void Einzug::entferne(EinzugEintrag* e) {
  const uint32_t kennung = e->kennung;
  *e = l_[--n_];
  if (merke()) h_.loescheKoffer(kennung);  // sonst stünde nach einem Neustart ein Einzug ohne Koffer da
}

const EinzugEintrag* Einzug::rueckweg() const {
  for (size_t i = 0; i < n_; ++i) if (l_[i].lage == EinzugEintrag::Rueckweg) return &l_[i];
  return nullptr;
}

const char* Einzug::zurueck(uint32_t kennung) {
  EinzugEintrag* e = finde(kennung);
  if (!e || e->lage != EinzugEintrag::Wohnt) return "Es wohnt nicht in Tafflyns Welt.";
  if (rueckweg()) return "Es packt schon ein anderes Tafflyn den Koffer.";
  e->lage = EinzugEintrag::Rueckweg, e->gefragt = 0, e->an = 0;
  if (merke()) return "";
  e->lage = EinzugEintrag::Wohnt;
  return "Die Basis konnte das nicht speichern.";
}

const char* Einzug::bleibtDoch(uint32_t kennung) {
  EinzugEintrag* e = finde(kennung);
  if (!e || e->lage != EinzugEintrag::Rueckweg) return "Hier ist nichts zu entscheiden.";
  if (e->gefragt) return "Sein Koffer ist schon auf dem Gerät. Sieh bitte dort nach, ob es angekommen ist.";
  e->lage = EinzugEintrag::Wohnt;
  if (merke()) return "";
  e->lage = EinzugEintrag::Rueckweg;
  return "Die Basis konnte das nicht speichern.";
}

bool Einzug::gib(uint32_t kennung, uint32_t an, size_t bis, size_t gesamt, uint32_t s) {
  EinzugEintrag* e = finde(kennung);
  if (!e || e->lage != EinzugEintrag::Rueckweg || !an) return false;
  if (e->an && e->an != an && (e->gefragt || s - gabSeit_ < 60)) return false;  // ein anderes Gerät war schneller
  e->an = an;
  if (bis >= gesamt && !e->gefragt) {
    e->gefragt = 1;
    if (!merke()) return e->gefragt = 0, false;
  }
  gabSeit_ = s;
  return true;
}

bool Einzug::angekommen(uint32_t kennung, uint32_t fassung) {
  EinzugEintrag* e = finde(kennung);
  // Ohne vollen Koffer kann es nicht von hier sein, etwa aus einer Sicherung am PC. Dann entscheidet der Mensch, nicht der Funk
  if (!e || e->lage != EinzugEintrag::Rueckweg || !e->gefragt || fassung <= e->fassung) return false;
  entferne(e);
  return true;
}

const char* Einzug::entscheide(uint32_t kennung, bool ausgezogen) {
  EinzugEintrag* e = finde(kennung);
  if (e && e->lage == EinzugEintrag::Rueckweg && e->gefragt) {  // ausgezogen = es ist auf dem Gerät angekommen
    if (ausgezogen) return entferne(e), "";
    e->lage = EinzugEintrag::Wohnt, e->gefragt = 0, e->an = 0;
    return merke() ? "" : "Die Basis konnte das nicht speichern.";
  }
  if (!e || (!offen(*e) && e->lage != EinzugEintrag::Zurueck)) return "Hier ist nichts zu entscheiden.";
  if (ausgezogen) return wohnt(*e), meldung_;
  // Der Koffer bleibt liegen: Eine späte Bitte könnte das Gerät noch erreichen
  e->lage = EinzugEintrag::Zurueck;
  schritt_ = Schritt::Ruhe;
  nr_ = 0;
  sage(merke() ? "" : "Die Basis konnte das nicht speichern.");
  return meldung_;
}

bool rueckwegAus(const EinzugEintrag& e, const uint8_t* koffer, size_t n, draht::Rueckweg& r) {
  Kopf k;
  if (!lies(koffer, n, k) || k.kennung != e.kennung || k.fassung != e.fassung) return false;
  r = draht::Rueckweg();
  r.kennung = k.kennung, r.id = k.id, r.fassung = k.fassung, r.bytes = static_cast<uint32_t>(n), r.roh = k.roh;
  r.tage = static_cast<uint16_t>(k.tage), r.stufe = k.stufe, r.form = k.form;
  memcpy(r.bild, e.bild, r.bildLen = e.bildLen);
  strcpy(r.name, k.name);
  return true;
}

}  // namespace tafflyn
