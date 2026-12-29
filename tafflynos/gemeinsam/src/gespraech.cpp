// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "tafflyn/gespraech.hpp"

#include <string.h>

#include "tafflyn/besuch.hpp"

namespace tafflyn {
namespace gespraech {
namespace {

// Paket wie in mesh.cpp: 25 Byte Kopf, Nutzlast, 8 Byte Siegel. Typen und Reihenfolgen stehen in mesh.hpp, memory.hpp,
// wille.hpp, geist.hpp, hobby.cpp und miteinander.hpp, test_gespraech.cpp vergleicht sie
constexpr size_t kKopf = 25, kSiegel = 8;
enum : uint8_t { Ruf = 0x01, Profil = 0x03, Frage = 0x10, Bericht = 0x11, Wort = 0x12, Kunst = 0x13, Geschenk = 0x15, Satz = 0x16, Werk = 0x17,
                 Umgang = 0x18, Brief = 0x19, Spiel = 0x20, Klatsch = 0x30, Tschuess = 0x7F };

struct Leser {
  const uint8_t *p, *ende;
  bool gut = true;
  uint8_t u8() { return p < ende ? *p++ : (gut = false, 0); }
  uint16_t u16() { const uint8_t a = u8(); return static_cast<uint16_t>(a | u8() << 8); }
  uint32_t u32() { const uint32_t a = u16(); return a | static_cast<uint32_t>(u16()) << 16; }
  // Fremder Text: nur gültiges UTF-8 ohne Steuerzeichen, wie utf8Sauber
  template <size_t N> void text(char (&z)[N], size_t n) {
    z[0] = 0;
    if (static_cast<size_t>(ende - p) < n) { gut = false; p = ende; return; }
    const uint8_t* q = p;
    p += n;
    size_t o = 0;
    for (size_t i = 0; i < n;) {
      const uint8_t c = q[i];
      const size_t l = c < 0x80 ? 1 : c >= 0xC2 && c < 0xE0 ? 2 : c >= 0xE0 && c < 0xF0 ? 3 : c >= 0xF0 && c < 0xF5 ? 4 : 0;
      bool ok = l && i + l <= n && c >= 0x20 && c != 0x7F;
      for (size_t k = 1; ok && k < l; ++k) ok = (q[i + k] & 0xC0) == 0x80;
      if (ok && l > 2) {
        const uint8_t d = q[i + 1];
        ok = !((c == 0xE0 && d < 0xA0) || (c == 0xED && d > 0x9F) || (c == 0xF0 && d < 0x90) || (c == 0xF4 && d > 0x8F));
      }
      if (!ok) { ++i; continue; }
      if (o + l >= N) break;
      memcpy(z + o, q + i, l), o += l, i += l;
    }
    z[o] = 0;
  }
  template <size_t N> void kurz(char (&z)[N]) { const size_t n = u8(); text(z, n); }
  template <size_t N> void lang(char (&z)[N]) { const size_t n = u16(); text(z, n); }
};

// Was ein Tafflyn von sich erzählt. mit: wenn dabeisteht, worum es ging
struct Erlebnis { const char *ohne, *mit; };
const Erlebnis kErlebt[] = {
    {nullptr, nullptr},
    {"Ich bin gerade erst geschlüpft!", nullptr},
    {"Ich habe etwas Leckeres gegessen.", nullptr},
    {"Ich habe einen Glimmerkeks bekommen!", nullptr},
    {"Ich habe gespielt, das war toll!", "Ich habe gespielt: "},
    {nullptr, nullptr},
    {"Ich bin gelobt worden!", nullptr},
    {"Ich bin ausgeschimpft worden.", nullptr},
    {"Ich war baden.", nullptr},
    {"Ich musste Medizin nehmen.", nullptr},
    {nullptr, nullptr},
    {"Ich habe ein neues Wort gelernt!", "Ich habe ein neues Wort gelernt: "},
    {"Ich habe jemanden getroffen.", "Ich habe jemanden getroffen: "},
    {"Ich habe neue Freunde gefunden!", "Ich kenne jetzt noch jemanden: "},
    {"Ich habe ein Geschenk bekommen!", "Ich habe ein Geschenk bekommen: "},
    {"Ich habe etwas verschenkt.", nullptr},
    {"Ich habe einen neuen Ort entdeckt!", "Ich habe einen neuen Ort entdeckt: "},
    {nullptr, nullptr},
    {"Ich habe mich erschreckt!", nullptr},
    {"Ich bin gewachsen!", nullptr},
    {nullptr, nullptr},
    {nullptr, nullptr},
    {"Ich habe etwas von einem Freund gelernt.", "Ich habe etwas von einem Freund gelernt: "},
    {nullptr, nullptr},
    {"Ich habe allein gespielt.", nullptr},
    {"Ich war lange allein.", nullptr},
    {nullptr, nullptr},
    {"Ich habe geschafft, was ich mir vorgenommen hatte!", nullptr},
    {"Ich habe eine neue Kunst erfunden!", "Ich habe eine neue Kunst erfunden: "}};
constexpr int kErlebnisse = sizeof kErlebt / sizeof kErlebt[0];

const char* const kKuenste[] = {"Kugel", "Pfütze", "Kreisel", "Winken", "Hüpfer", "Kullern", "Summen", "Zwinkern",
                                "Wurzeln", "Rascheln", "Funkeln", "Sternschnuppe", "Funkenflug", "Zischen", "Welle", "Blubbern",
                                "Fels", "Beben", "Schweben", "Nieseln", "Farbspiel", "Unsichtbar", "Echo", "Doppelgänger"};
const char* const kDinge[] = {"Mahlzeiten", "Obst", "Glimmerkekse", "Spielen", "Streicheln", "Waschen", "Kunststücke",
                              "Regen", "Schnee", "Frühaufstehen", "laute Musik", "Stille", "Kürbissuppe", "Gewitter", "Socken"};
const char* const kWerke[4][5] = {{"Schal", "Mütze", "Pulli", "Socken", "Decke"},
                                  {"Wiesenbild", "Meerbild", "Nachtbild", "Bergbild", "Traumbild"},
                                  {"Segelschiff", "Rakete", "Leuchtturm", "Häuschen", "Windmühle"},
                                  {"Perlenkette", "Sternanhänger", "Krone", "Laterne", "Traumfänger"}};
const char* const kSpielfragen[] = {nullptr, "Spielen wir Ball?", "Spielen wir Verstecken?", "Spielen wir Fangen?", "Singen wir zusammen?",
                                    "Willst du einen Witz hören?", "Gehen wir schwimmen?"};
template <class T, size_t N> constexpr size_t anzahl(const T (&)[N]) { return N; }

void haenge(char* z, size_t platz, const char* t) {  // schneidet nie mitten in einem Zeichen
  size_t o = strlen(z);
  while (*t) {
    size_t l = 1;
    while ((t[l] & 0xC0) == 0x80) ++l;
    if (o + l >= platz) break;
    memcpy(z + o, t, l), o += l, t += l;
  }
  z[o] = 0;
}

}  // namespace

void Lauscher::gruppe(const char* passwort) {
  size_t l = strlen(passwort);
  if (l > sizeof pw_ - 1) l = sizeof pw_ - 1;
  memcpy(pw_, passwort, l), pw_[l] = 0;
}

const char* Lauscher::name(uint32_t id) const {
  for (const Name& n : n_) if (id && n.id == id) return n.text;
  return "";
}

void Lauscher::nenne(uint32_t id, const char* name, uint32_t um) {
  if (!name[0]) return;
  Name* q = &n_[0];
  for (Name& n : n_) if (n.id == id) { q = &n; break; } else if (n.um < q->um || (q->id && !n.id)) q = &n;
  q->id = id, q->um = um;
  strcpy(q->text, name);
  // Wer sich erst jetzt vorstellt, hat vorhin auch schon geredet
  for (int i = 0; i < zahl_; ++i) {
    Zeile& z = z_[(anfang_ + i) % kZeilen];
    if (z.von == id && !z.vonName[0]) strcpy(z.vonName, name);
    if (z.an == id && !z.anName[0]) strcpy(z.anName, name);
  }
}

bool Lauscher::schon(uint32_t von, uint16_t nr, uint8_t art) {
  for (const Schon& s : s_) if (s.von == von && s.nr == nr && s.art == art) return true;
  s_[sPlatz_].von = von, s_[sPlatz_].nr = nr, s_[sPlatz_].art = art;
  sPlatz_ = (sPlatz_ + 1) % kSchon;
  return false;
}

void Lauscher::sage(uint32_t von, uint32_t an, uint32_t um, const char* vor, const char* was, const char* nach) {
  Zeile& z = z_[(anfang_ + zahl_) % kZeilen];
  if (zahl_ < kZeilen) ++zahl_;
  else anfang_ = (anfang_ + 1) % kZeilen;
  z = Zeile();
  z.nr = ++nr_, z.von = von, z.an = an, z.um = um;
  strcpy(z.vonName, name(von)), strcpy(z.anName, name(an));
  haenge(z.text, sizeof z.text, vor), haenge(z.text, sizeof z.text, was), haenge(z.text, sizeof z.text, nach);
}

int Lauscher::hoere(const uint8_t* p, size_t n, uint32_t sekunden) {
  if (n < kKopf + kSiegel || n > 250 || !besuch::darf(p, n)) return 0;
  const uint8_t art = p[3];
  switch (art) {  // vor dem Rechnen aussortieren, die meisten Pakete sagen nichts
    case Ruf: case Profil: case Frage: case Bericht: case Wort: case Kunst: case Geschenk: case Satz: case Werk: case Umgang: case Brief: case Spiel:
    case Klatsch: case Tschuess: break;
    default: return 0;
  }
  if (p[2] != 1 || kKopf + p[24] + kSiegel != n) return 0;
  if (!besuch::echt(p, n, pw_)) return 0;  // fremde Gruppe oder verfälscht
  Leser r{p + 8, p + 25};
  const uint32_t von = r.u32();
  const uint16_t nr = r.u16();
  Leser z{p + 20, p + 25};
  const uint32_t an = z.u32();
  Leser d{p + kKopf, p + n - kSiegel};
  if (art == Ruf || art == Profil) {
    char name[13];
    d.kurz(name);
    if (d.gut) nenne(von, name, sekunden);
    return 0;
  }
  if (schon(von, nr, art)) return 0;
  const uint32_t vorher = nr_;
  char a[17], b[17];
  switch (art) {
    case Frage: sage(von, an, sekunden, "Hallo! Was gibt es Neues bei dir?"); break;
    case Bericht: {
      d.u32();
      const int m = d.u8();
      for (int i = 0, k = 0; i < m && i < 10 && k < 3; ++i) {  // das Wichtigste steht vorn
        const uint8_t e = d.u8();
        d.u8(), d.u8(), d.u16();
        d.kurz(a);
        if (!d.gut) break;
        if (e >= kErlebnisse || !kErlebt[e].ohne) continue;
        const bool mit = kErlebt[e].mit && a[0];
        sage(von, an, sekunden, mit ? kErlebt[e].mit : kErlebt[e].ohne, mit ? a : "", mit ? "." : ""), ++k;
      }
      break;
    }
    case Wort:
      d.kurz(a);
      if (d.gut && a[0]) sage(von, an, sekunden, "Ich kenne ein Wort: „", a, "“. Sag mal nach!");
      break;
    case Kunst: {
      d.lang(a);
      const uint8_t k = d.u8();
      if (d.gut && k < anzahl(kKuenste)) sage(von, an, sekunden, "Schau mal, was ich kann: ", kKuenste[k], "!");
      break;
    }
    case Satz: {
      char s[100] = "";
      const int m = d.u8();
      for (int i = 0; i < m && i < 5; ++i) {
        d.lang(b);
        if (!d.gut) return 0;
        if (s[0] && b[0]) haenge(s, sizeof s, " ");
        haenge(s, sizeof s, b);
      }
      if (s[0]) sage(von, an, sekunden, "Bei uns sagt man: „", s, "“");
      break;
    }
    case Geschenk: {
      static const char* const g[] = {"Ich habe dir etwas zu essen mitgebracht!", "Hier, ein Spielzeug für dich!", "Ich schenke dir einen Aufkleber!",
                                      "Ich schenke dir ein Lied!"};
      const uint8_t k = d.u8();
      if (!d.gut) break;
      sage(von, an, sekunden, g[k & 3]);
      if (an) sage(an, von, sekunden, name(von)[0] ? "Danke, " : "Danke", name(von), "!");
      break;
    }
    case Werk: {
      const uint8_t h = d.u8(), w = d.u8();
      if (!d.gut || h >= 4 || w >= 5) break;
      sage(von, an, sekunden, "Das habe ich für dich gemacht: ", kWerke[h][w], "!");
      if (an) sage(an, von, sekunden, "Für mich? Danke!");
      break;
    }
    case Umgang: {
      const uint8_t u = d.u8(), ding = d.u8();
      const int wert = static_cast<int8_t>(d.u8());
      if (!d.gut || ding >= anzahl(kDinge)) break;
      switch (u) {
        case 1: wert > 0 ? sage(von, an, sekunden, "Ich mag ", kDinge[ding], "!") : sage(von, an, sekunden, "Ich mag das nicht: ", kDinge[ding], "."); break;
        case 2: sage(von, an, sekunden, "Du bist toll!"); break;
        case 3: sage(von, an, sekunden, "Na, du Quatschkopf?"); break;
        case 4: sage(von, an, sekunden, "Gar nicht wahr!"); break;
        case 5: sage(von, an, sekunden, "Entschuldigung. Vertragen wir uns?"); break;
        case 6: sage(von, an, sekunden, "Ja, vertragen wir uns!"); break;
        case 7: sage(von, an, sekunden, "Ich bin noch böse."); break;
        case 8: sage(von, an, sekunden, "Sei nicht traurig, ich bin ja da."); break;
        default: break;
      }
      break;
    }
    case Brief: {
      const uint8_t was = d.u8();
      const uint16_t bnr = d.u16();
      // Bis die Quittung da ist, kommt derselbe Brief immer wieder
      if (d.gut && was != 0xFF && !schon(von, bnr, 0xFF)) sage(von, an, sekunden, "Ich habe einen Brief für dich!");
      break;
    }
    case Spiel: {
      const uint8_t schritt = d.u8(), spiel = d.u8();
      const uint16_t sitzung = d.u16();
      d.u8();
      const uint8_t wert = d.u8();
      if (!d.gut || !spiel || spiel >= anzahl(kSpielfragen) || schritt == 4 || schon(von, sitzung, static_cast<uint8_t>(0xE0 + (schritt & 7)))) break;
      if (schritt == 1) sage(von, an, sekunden, kSpielfragen[spiel]);
      if (schritt == 2) sage(von, an, sekunden, "Ja, gern!");
      if (schritt == 3) sage(von, an, sekunden, wert == 1 ? "Ich schlafe gerade." : "Jetzt nicht.");
      if (schritt == 5) sage(von, an, sekunden, wert == 1 && spiel == 5 ? "Hihi, der war gut!" : "Das hat Spaß gemacht!");
      break;
    }
    case Klatsch: {
      d.u32();
      d.kurz(a);
      const uint8_t e = d.u8();
      d.kurz(b);
      if (!d.gut || e != 19 || !a[0]) break;  // Entwickelt
      char s[40] = "";
      haenge(s, sizeof s, a), haenge(s, sizeof s, " ist gewachsen!");
      sage(von, an, sekunden, "Hast du schon gehört? ", s);
      break;
    }
    case Tschuess: sage(von, an, sekunden, "Tschüss, bis bald!"); break;
    default: break;
  }
  return static_cast<int>(nr_ - vorher);
}

}  // namespace gespraech
}  // namespace tafflyn
