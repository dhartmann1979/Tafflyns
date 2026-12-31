// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Was Basis und Reisekapsel miteinander sprechen (docs/48-reisekapsel.md). Beide Seiten benutzen diese Datei, darum
// ohne Speicher vom Heap und ohne Bibliotheken, die es auf dem Badge nicht gibt.
//
// Die Basis fragt, die Kapsel antwortet, immer ein Paket nach dem anderen. Fehlt die Antwort, schickt die Basis dasselbe
// Paket noch einmal und bekommt dieselbe Antwort. Was dazwischen liegt (ESP32-C3, WLAN, Bluetooth), kann nur weiterreichen:
// Verschlüsselt und geprüft wird zwischen Basis und Kapsel.
//
//   offen:      'k', KapselOffen, Inhalt            Antwort mit Bit 7 in der Art
//   versiegelt: 'K', Zähler u32, { KapselWort, Inhalt } verschlüsselt, Siegel 8 Byte
//   Antwort:    'K', derselbe Zähler, { KapselWort, KapselGrund, Inhalt }, Siegel
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "tafflyn/crypto.hpp"

namespace tafflyn {

constexpr size_t kKapselPaket = 244;               // passt in ein Bluetooth-Paket
constexpr size_t kKapselRand = 13, kKapselInhalt = kKapselPaket - kKapselRand - 2;
constexpr size_t kKapselTeil = 192;                // Byte Koffer oder Tagebuch je Paket

enum class KapselOffen : uint8_t {
  Gruss = 1,       // Fassung u8, Basis u32, Zufall 8       -> Fassung u8, Kapsel u32, Zufall 8, kennt dich u8
                   // Fassung 1 nur bei geöffneter Reise. 2 = eine Basis (ab Badge-Firmware 4.6), jederzeit: 0 = gehört noch keiner, 1 = kennt dich, 2 = gehört einer anderen
  Koppeln = 2,     // Basis u32, Versprechen 32             -> Schlüssel 32, Zufall 16; leer = niemand hat Bluetooth geöffnet
                   // mit einem Byte mehr am Ende koppelt eine Basis, jederzeit; leer = das Badge tut gerade etwas anderes
  Zeigen = 3,      // Schlüssel 32, Zufall 16               -> u8 1 = die Zahl steht auf dem Schirm
  Einig = 4,       // Ja der Basis 16                       -> u8 0 = der Mensch überlegt, 1 = ja + Ja der Kapsel 16, 2 = nein
  Lass = 5,        // die Basis will doch nicht              -> nichts
};
enum class KapselWort : uint8_t {
  Stand = 1,       // -> KapselStand
  Beginne = 2,     // Reise 8, Größe u32, SHA-256 32, Gepäck 92, Aussehen -> u32 so viel ist schon da
  Teil = 3,        // Stelle u32, Bytes                     -> u32 so viel ist jetzt da
  Pruefe = 4,      // Reise 8: Koffer vollständig und heil?
  Los = 5,         // Reise 8, Uhrzeit u32: Zu Hause ist es ausgezogen, ab jetzt lebt es hier
  Tagebuch = 6,    // ab Eintrag u16                        -> Einträge
  Koffer = 7,      // Stelle u32                            -> Bytes
  Abgeben = 8,     // Reise 8, gelesene Einträge u16        -> Uhr u32, Einträge u16; ab jetzt lebt es nicht mehr hier
  Leeren = 9,      // Reise 8: Es ist zu Hause angekommen, Koffer und Tagebuch dürfen weg
  Hinweise = 10,   // Minuten u8, wie viele u8, je KapselHinweis u8, Länge u8, Text: ersetzt alle. Nur von einer gekoppelten Basis, auch ohne Reise
  Vergiss = 11,    // die Kopplung mit dieser Basis lösen, ebenso
};
enum class KapselHinweis : uint8_t { Post = 1, Anfrage, Warnung, Update };
constexpr size_t kKapselHinweise = 4, kKapselHinweisText = 24;
enum class KapselGrund : uint8_t { Ok, Besetzt, AndereReise, Kaputt, Flash, Weiter, Unbekannt };  // Weiter: Tagebuch wuchs noch
enum class KapselLage : uint8_t { Leer, Laedt, Wartet, Reist, Abgegeben };  // wie KAPSEL_L_… in kapsel_lager.h

struct KapselStand {
  static constexpr size_t kBytes = 65;
  KapselLage lage = KapselLage::Leer;
  uint8_t akku = 0, laedt = 0, reise[8] = {}, sha[32] = {};
  uint16_t eintraege = 0;
  uint32_t da = 0, groesse = 0, uhr = 0, basis = 0, ab = 0;  // basis hat gepackt; ab = Zeit im Gepäck
};

// ---------------------------------------------------------------- Bytes
inline void setze32(uint8_t* p, uint32_t v) { for (int i = 0; i < 4; ++i) p[i] = static_cast<uint8_t>(v >> (8 * i)); }
inline uint32_t hole32(const uint8_t* p) {
  return p[0] | static_cast<uint32_t>(p[1]) << 8 | static_cast<uint32_t>(p[2]) << 16 | static_cast<uint32_t>(p[3]) << 24;
}

inline void packeStand(const KapselStand& s, uint8_t* d) {
  d[0] = static_cast<uint8_t>(s.lage);
  d[1] = s.akku;
  d[2] = s.laedt;
  std::memcpy(d + 3, s.reise, 8);
  std::memcpy(d + 11, s.sha, 32);
  d[43] = static_cast<uint8_t>(s.eintraege);
  d[44] = static_cast<uint8_t>(s.eintraege >> 8);
  const uint32_t z[] = {s.da, s.groesse, s.uhr, s.basis, s.ab};
  for (int i = 0; i < 5; ++i) setze32(d + 45 + 4 * i, z[i]);
}
inline bool liesStand(KapselStand& s, const uint8_t* d, size_t n) {
  if (n < KapselStand::kBytes || d[0] > static_cast<uint8_t>(KapselLage::Abgegeben)) return false;
  s.lage = static_cast<KapselLage>(d[0]);
  s.akku = d[1];
  s.laedt = d[2];
  std::memcpy(s.reise, d + 3, 8);
  std::memcpy(s.sha, d + 11, 32);
  s.eintraege = static_cast<uint16_t>(d[43] | d[44] << 8);
  uint32_t* z[] = {&s.da, &s.groesse, &s.uhr, &s.basis, &s.ab};
  for (int i = 0; i < 5; ++i) *z[i] = hole32(d + 45 + 4 * i);
  return true;
}

// ---------------------------------------------------------------- Schlüssel

struct KapselStueck { const void* d; size_t n; };
// HMAC(Schlüssel, Zweck || 0 || Stücke). Ohne Schlüssel dient der Zweck auch als gewöhnliche Prüfsumme
template <size_t N>
void kapselAbleiten(uint8_t out[32], const uint8_t key[32], const char* zweck, const KapselStueck (&s)[N]) {
  HmacSha256 h(key, 32);
  h.update(zweck, strlen(zweck) + 1);
  for (const auto& x : s) h.update(x.d, x.n);
  h.final(out);
}

// Beim Koppeln legt sich die Basis zuerst auf ihren Schlüssel fest (Versprechen) und zeigt ihn erst, wenn der der Kapsel
// da ist. So kann niemand dazwischen so lange Schlüssel ausprobieren, bis auf beiden Seiten dieselbe Zahl steht.
inline void kapselVersprechen(uint8_t out[32], uint32_t basis, const uint8_t pubB[32], const uint8_t zB[16]) {
  const uint8_t kein[32] = {};
  uint8_t b[4];
  setze32(b, basis);
  kapselAbleiten(out, kein, "ALF-KAPSEL v1 versprechen", {{b, 4}, {pubB, 32}, {zB, 16}});
}
struct KapselPaar { uint8_t key[32], jaB[32], jaK[32]; uint16_t zahl; };  // vom Ja gehen 16 Byte hinaus
inline bool kapselPaar(KapselPaar& p, const uint8_t gemeinsam[32], uint32_t basis, uint32_t kapsel, const uint8_t pubB[32],
                       const uint8_t pubK[32], const uint8_t zB[16], const uint8_t zK[16]) {
  uint8_t o = 0, a[4], b[4], z[32];
  for (int i = 0; i < 32; ++i) o |= gemeinsam[i];
  if (!o) return false;                            // entarteter Schlüssel (RFC 7748, 6.1)
  setze32(a, basis);
  setze32(b, kapsel);
  kapselAbleiten(p.key, gemeinsam, "ALF-KAPSEL v1 schluessel", {{a, 4}, {b, 4}, {pubB, 32}, {pubK, 32}, {zB, 16}, {zK, 16}});
  kapselAbleiten(z, p.key, "ALF-KAPSEL v1 zahl", {{a, 4}});
  p.zahl = static_cast<uint16_t>(hole32(z) % 10000);
  kapselAbleiten(p.jaB, p.key, "ALF-KAPSEL v1 ja basis", {{a, 4}});
  kapselAbleiten(p.jaK, p.key, "ALF-KAPSEL v1 ja kapsel", {{b, 4}});
  return true;
}

// Eine Sitzung: Beide Seiten steuern Zufall bei, Mitschnitte gelten darum nie wieder
class KapselSiegel {
 public:
  void beginne(const uint8_t key[32], uint32_t basis, uint32_t kapsel, const uint8_t zB[8], const uint8_t zK[8], bool binBasis) {
    uint8_t a[4], b[4], k[32];
    setze32(a, basis);
    setze32(b, kapsel);
    kapselAbleiten(k, key, "ALF-KAPSEL v1 sitzung", {{a, 4}, {b, 4}, {zB, 8}, {zK, 8}});
    for (int i = 0; i < 2; ++i) {                  // 0 = zur Kapsel, 1 = zur Basis
      const uint8_t r[1] = {static_cast<uint8_t>(i)};
      Richtung& ziel = (i == 0) == binBasis ? raus_ : rein_;
      kapselAbleiten(ziel.strom, k, "ALF-KAPSEL v1 strom", {{r, 1}});
      kapselAbleiten(ziel.siegel, k, "ALF-KAPSEL v1 siegel", {{r, 1}});
    }
    da_ = true;
  }
  void ende() { da_ = false; }
  bool da() const { return da_; }

  // Inhalt steht schon ab p + 5. Liefert die Länge des Pakets
  size_t zu(uint8_t* p, uint32_t zaehler, size_t inhalt) const {
    p[0] = 'K';
    setze32(p + 1, zaehler);
    strom(raus_, zaehler, p + 5, inhalt);
    uint8_t t[32];
    pruefe(raus_, p, inhalt + 5, t);
    std::memcpy(p + 5 + inhalt, t, 8);
    return inhalt + kKapselRand;
  }
  // Entschlüsselt an Ort und Stelle. Inhalt ab p + 5, Länge n - kKapselRand
  bool auf(uint8_t* p, size_t n) const {
    if (!da_ || n < kKapselRand || n > kKapselPaket || p[0] != 'K') return false;
    uint8_t t[32];
    pruefe(rein_, p, n - 8, t);
    if (!gleichKonstant(t, p + n - 8, 8)) return false;
    strom(rein_, hole32(p + 1), p + 5, n - kKapselRand);
    return true;
  }

 private:
  struct Richtung { uint8_t strom[32], siegel[32]; };
  static void pruefe(const Richtung& r, const uint8_t* p, size_t n, uint8_t t[32]) { hmacSha256(r.siegel, 32, p, n, t); }
  // HMAC im Zählbetrieb. Jeder Zähler gilt je Sitzung und Richtung nur für einen Inhalt
  static void strom(const Richtung& r, uint32_t zaehler, uint8_t* d, size_t n) {
    uint8_t c[5], b[32];
    setze32(c, zaehler);
    for (size_t i = 0; i < n; ++i) {
      if (i % 32 == 0) {
        c[4] = static_cast<uint8_t>(i / 32);
        hmacSha256(r.strom, 32, c, 5, b);
      }
      d[i] ^= b[i % 32];
    }
  }
  Richtung raus_{}, rein_{};
  bool da_ = false;
};

}  // namespace tafflyn
