// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// „Draht“ zwischen der Pi-Basis und einer Funkbrücke (ESP32) im Heimnetz: Pakete über UDP, Port 4290 (docs/51-pi-basis.md).
// Ohne Standardbibliothek, weil derselbe Quelltext auf dem ESP32 und in der Pi-Firmware ohne Betriebssystem läuft.
//
//   Finden:   Suche (Rundruf der Basis) -> Hier (Name, Board, Version der Brücke)
//   Koppeln:  Fest (Prüfsumme des Basis-Schlüssels) -> PubB -> PubP, dann zeigen beide dieselbe sechsstellige Zahl.
//             Ein Mensch bestätigt sie an beiden Seiten. Wer sich dazwischensetzt, bekommt zwei verschiedene Zahlen.
//   Sitzung:  Gruss -> Willkommen, daraus ein frischer Schlüssel. Danach tragen alle Daten Zähler und Prüfsumme
// Der Inhalt ist nicht verschlüsselt: Er geht ohnehin offen über ESP-NOW. Ausnahmen sind Schlüssel, siehe verhuelle(), und der Umzugskoffer, siehe schleier()
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace tafflyn::draht {

constexpr uint16_t kPort = 4290;
constexpr size_t kKopf = 10;                    // 'T' 'D' Fassung Art, danach die Kennung des Absenders
constexpr size_t kDatenKopf = kKopf + 4 + 1;    // Zähler, Inhalt
constexpr size_t kMac = 16;
constexpr size_t kInhaltMax = 1024;
constexpr size_t kPaketMax = kDatenKopf + kInhaltMax + kMac;

enum class Art : uint8_t { Suche = 1, Hier, Fest, PubB, PubP, Ja, Nein, Gruss, Willkommen, Daten = 16 };
enum class Inhalt : uint8_t {
  FunkRein = 1,   // Brücke -> Basis: Empfang (int8), Absender (6), Paket
  FunkRaus = 2,   // Basis -> Brücke: Paket
  Stand = 3,      // Brücke -> Basis: freier Speicher (u32), kleinster (u32), Laufzeit s (u32), Kanal (u8), Tafflyns in der Nähe (u8),
                  // seit 0.2.0 Merkmale (u8): 1 = ohne Display. Danach die Version als Text
                  // Basis -> Brücke: leer, als Lebenszeichen
  Meldung = 4,    // Basis -> Brücke: Text fürs Display (UTF-8)
  Nachbarn = 5,   // Brücke -> Basis: je Tafflyn Empfang (int8), Sekunden seit dem letzten Ruf (u8), Länge und Name
  Sprache = 6,    // Basis -> Brücke: was Tafflyns hier bekommen, u8: Bit 0 Sprachbefehle, Bit 1 Radio, Bit 2 eine Wohnung in Tafflyns Welt. Kommt alle paar Sekunden
                  // Basis -> Brücke: Kennung eines Tafflyns (u32), Bitte um seinen Schlüssel
                  // Brücke -> Basis: Tafflyn (u32), Brücke (u32), verhüllter Schlüssel (32), Länge und Name
  Nachsehen = 7,  // Basis -> Brücke: jetzt nach einer neuen Fassung sehen
  Leben = 8,      // Brücke -> Basis, nach Nachbarn: dessen Platz (u8), Akku in % oder 255 (u8), 1 = schläft, 2 = lädt, 4 = Licht aus, 8 = hat Hunger, 16 = krank (u8), Art des Gedankens (u8, Moment::Art, 0 = keiner),
                  // Länge und Text, was es tut, Länge und Text des Gedankens
  Anfragen = 9,   // Brücke -> Basis: Tafflyns, die sich bekannt machen möchten, je Kennung (u32), Zahl (u16), Länge und Name
                  // Basis -> Brücke: Kennung (u32), Zahl (u16), 1 = ja, 0 = nein (u8)
  Bewohner = 10,  // Brücke -> Basis, nach Leben: dessen Platz (u8), Kennung (u32), 1 = bekannt, 2 = Aussehen da, 4 = möchte in Tafflyns Welt ziehen, 8 = ausgewachsen (u8), Lebensstufe (u8, 0 = Ei … 5 = Senior),
                  // Gestalt (u8), Farbton, Sättigung und Helligkeit (je u8), Anhang (u8, 255 = keiner), Beruf (u8, 0 = keiner), 1 = Lehrling (u8),
                  // Länge und Bytes des Aussehens für den Zeichner im Browser, höchstens 64
  Fern = 11,      // Basis -> Brücke: Kennung eines bekannten Tafflyns (u32), Nummer der Basis (u16), was (u8, NestFern), Angaben
                  // Brücke -> Basis: Kennung (u32), Nummer (u16), Lage (u8: 0 unterwegs, 1 Stück einer Antwort, 2 Stück einer Absage, 3 nicht erreicht,
                  // 4 abgerissen, 5 vielleicht ausgeführt, 6 geht nicht), Stelle in Byte (u32), 1 = letztes Stück (u8), Daten.
                  // Antworten auf die Vollsicherung sind verschleiert, siehe schleier()
  Regung = 12,    // Brücke -> Basis, nach Leben und sofort, wenn sich etwas ändert: Kennung (u32), so lange tut es das schon in Sekunden (u32),
                  // Nummer der letzten kurzen Reaktion (u16, 0 = keine), wie lange her in Zehntelsekunden (u16), Name. Damit läuft das Bild im Browser mit
  Neustart = 13,  // Basis -> Brücke: 1 = neu starten, 2 = auf Werkseinstellungen (u8), danach dreimal 0xA5 gegen Versehen
  Geraet = 14,    // Brücke -> Basis, für jedes bekannte Tafflyn: Kennung, Version und angebotene Version (je u32, 0 = keine), Lage (u8: 0 fertig,
                  // 1 Update liegt bereit, 2 lädt, 3 wartet), Prozent (u8), Board. Kennung 0: neueste Version im Netz, Sekunden seit dem Nachsehen
  Gruppe = 15,    // Brücke -> Basis: Passwort der Tafflyn-Gruppe. Damit unterschreibt die Basis, was sie selbst funkt (Radio)
  Neuling = 16,   // Brücke -> Basis: ein Gerät ohne WLAN bittet um Aufnahme: Kennung (u32), Empfang (i8), Prüfzahl (u16), Länge und Art, Länge und Name
                  // Basis -> Brücke: Kennung (u32), nimm es auf. Die Brücke gibt ihm ihr eigenes WLAN
  Rueckweg = 17,  // Basis -> Brücke: wer aus Tafflyns Welt auf ein leeres Gerät zurück möchte, siehe struct Rueckweg, leer = niemand. Alle paar Sekunden
                  // Brücke -> Basis: 1 (u8), Kennung, Gerät, Stelle (je u32), Länge (u16): schick mir dieses Stück des Koffers
                  //                  2 (u8), Kennung, Gerät, Fassung (je u32): Es ist auf dem Gerät angekommen
  Koffer = 18,    // Basis -> Brücke: ein Stück des Koffers, siehe kofferKopf(), verschleiert
  Himmel = 19,    // Basis -> Brücke, alle paar Sekunden: Wetter und Ort für den Ruf an die Tafflyns, Himmel::packe (himmel.hpp). Leer = nichts mehr da
  Werte = 20,     // Brücke -> Basis, alle zwei Sekunden: ihre Hardware, siehe HardwareWerte
  Badge = 21,     // bis TafflynOS 0.5.63: Bluetooth zum runden Badge über die Brücke. Nummer nicht neu vergeben
  // Nur über das Kabel (funkkabel.hpp):
  Datei = 22,     // Brücke -> Basis: Nummer (u16), Stelle (u32), höchstens so viel (u16), Adresse. Statt aus dem Internet kommt die Datei vom Archiv auf der SD-Karte
                  // Basis -> Brücke: siehe struct DateiStueck
  Uhr = 23,       // Basis -> Brücke, jede Minute: Unix-Zeit (u32), UTC
  Wlan = 24,      // Basis -> Brücke, einmal: Länge und Name, Länge und Passwort. Gilt nur, wenn die Brücke noch kein WLAN kennt
  Probe = 25,     // Messung für ESP-NOW ohne Brücke. Basis -> Brücke: Nummer (u16), Adresse des Funkchips (6), Runden (u8)
                  // Brücke -> Basis: Nummer (u16), 1 = fertig (u8), eigene Adresse (6), Kanal, direkt gesendet, direkt gehört, als Rundruf gehört (je u8), Empfang (i8)
  Licht = 26,     // Basis -> Brücke: Animationen auf ihren LEDs für Update, Abgleich und Umzug (je u8, LedWahl::byte()), danach zur Probe zeigen: LedAnlass (u8, 0 = keine).
                  // Was gilt, steht in HardwareWerte
};

struct Paket {
  Art art;
  uint8_t von[6];
  const uint8_t* daten;
  size_t n;
};
bool lies(const uint8_t* p, size_t n, Paket& aus);
// Ziel braucht kKopf + n Byte. Rückgabe: Länge
size_t baue(uint8_t* ziel, Art art, const uint8_t von[6], const void* daten = nullptr, size_t n = 0);

struct Hier { bool gekoppelt; char name[25], board[25], version[17]; };
size_t baueHier(uint8_t* ziel, const uint8_t von[6], const Hier& h);  // Ziel: kPaketMax
bool liesHier(const Paket& p, Hier& h);

struct Rueckweg {
  uint32_t kennung = 0, id = 0, fassung = 0, bytes = 0, roh = 0, an = 0;  // wie SicherungInfo. an: Nur dieses Gerät bekommt ihn, 0 = noch offen
  uint16_t tage = 0;
  uint8_t stufe = 0, form = 0, bildLen = 0, bild[64] = {};
  char name[25] = "";
};
size_t baueRueckweg(uint8_t* ziel, const Rueckweg& r);     // Ziel kInhaltMax
bool liesRueckweg(const uint8_t* p, size_t n, Rueckweg& r);
constexpr size_t kKofferStueck = 1000;
// Kopf eines Stücks, so lang wie der einer Antwort Fern und nie gleich: So bleibt auch dafür jeder Block von schleier() einmalig
void kofferKopf(uint8_t ziel[12], uint32_t kennung, uint32_t stelle, uint32_t fassung);
bool liesKofferKopf(const uint8_t* p, size_t n, uint32_t& kennung, uint32_t& stelle);

// Was die Brücke über sich selbst misst. Zähler laufen seit ihrem Start. Neue Felder nur hinten anhängen: baueWerte schreibt die Länge mit
struct HardwareWerte {
  static constexpr int16_t kOhneGrad = -1000;
  uint32_t gehoert = 0, gesendet = 0, fehler = 0;  // Funkpakete
  uint32_t block = 0;                              // größter freier Block in Byte
  uint32_t psram = 0, psramFrei = 0;               // KB, 0 = keiner
  uint16_t last = 0;                               // Promille, der stärker belastete Kern
  int16_t grad = kOhneGrad;                        // Zehntel Grad im Chip
  uint16_t mhz = 0, flash = 0, programm = 0, platz = 0;  // MHz, MB, KB, KB
  int8_t rssi = 0, sende = 0;                      // WLAN-Empfang in dBm, Sendeleistung in Viertel dBm
  uint8_t kerne = 1, start = 0, gedrosselt = 0;    // start: esp_reset_reason_t. gedrosselt: Stufe nach einem Spannungseinbruch
  uint8_t mac[6] = {};
  char chip[13] = "";
  uint32_t neu = 0;                                // neuere Fassung ihrer Firmware, 0 = keine bekannt
  int8_t laedt = -1;                               // Prozent davon geladen, 100 = startet gleich neu, -1 = lädt nichts
  uint8_t leds = 0;                                // LEDs an Ring oder Streifen, 0 = keine
  uint8_t led[3] = {};                             // ihre Animationen für Update, Abgleich, Umzug (ledspiel.hpp)
};
constexpr size_t kWerteMax = 80;
size_t baueWerte(uint8_t ziel[kWerteMax], const HardwareWerte& w);
bool liesWerte(const uint8_t* p, size_t n, HardwareWerte& aus);

struct DateiStueck {
  uint16_t nr = 0, status = 0;      // wie HTTP: 200, 302 (daten = neue Adresse), 404
  uint32_t gesamt = 0, stelle = 0;  // Größe der ganzen Datei, Ort dieses Stücks
  const uint8_t* daten = nullptr;
  size_t n = 0;
};
constexpr size_t kDateiKopf = 12, kDateiStueck = 1000;
void dateiKopf(uint8_t ziel[kDateiKopf], const DateiStueck& s);
bool liesDatei(const uint8_t* p, size_t n, DateiStueck& aus);

struct Schluessel { uint8_t k[32]; };
// Gemeinsamer Schlüssel nach dem Austausch, auf beiden Seiten gleich. false: der fremde Schlüssel ist unbrauchbar
bool vereinbare(Schluessel& aus, const uint8_t geheim[32], const uint8_t fremd[32], const uint8_t idP[6], const uint8_t idB[6], const uint8_t pubP[32], const uint8_t pubB[32]);
void festlegung(uint8_t aus[32], const uint8_t pubP[32]);
uint32_t zahl(const Schluessel& s);                       // 0 .. 999999
void jaBeweis(uint8_t aus[kMac], const Schluessel& s);    // so zeigt die Brücke, dass sie bestätigt hat
bool jaGilt(const Paket& p, const Schluessel& s);

// Eine Sitzung nach dem Koppeln. Jede Seite hat ihre eigene Zählung
class Sitzung {
 public:
  void setze(const Schluessel& s, bool basis) { *this = Sitzung(); s_ = s; basis_ = basis; }
  bool offen() const { return lauf_.offen; }
  void schliesse() { lauf_.offen = neu_.offen = false; }
  // Basis: gruss() senden, Willkommen in empfangen() geben. zufall: 16 frische Zufallsbytes
  size_t gruss(uint8_t* ziel, const uint8_t von[6], const uint8_t zufall[16]);
  // Brücke: beantwortet einen Gruss, Ziel kPaketMax. 0 = Prüfsumme falsch. Derselbe Gruss noch einmal bekommt dieselbe Antwort.
  // Läuft schon eine Sitzung, gilt sie weiter, bis das erste echte Paket der neuen kommt: UDP verdoppelt Pakete, und jemand im
  // WLAN könnte einen alten Gruss wieder einspielen. still: Die alte Sitzung schweigt, die neue gilt sofort
  size_t willkommen(uint8_t* ziel, const uint8_t von[6], const Paket& gruss, const uint8_t zufall[16], bool still = false);
  bool nimmWillkommen(const Paket& p);
  size_t sende(uint8_t* ziel, const uint8_t von[6], Inhalt i, const void* daten, size_t n);  // 0 = zu lang oder zu
  // Ein Geheimnis auf dem Weg von der Brücke zur Basis unlesbar machen, höchstens eines je Tafflyn und Sitzung. Zweimal = zurück
  void verhuelle(uint8_t d[32], uint32_t tafflyn) const;
  // Das ganze Gedächtnis eines Tafflyns liest niemand im WLAN mit: verschlüsselt die Daten hinter dem Kopf einer Antwort Fern (Brücke -> Basis).
  // Nummer und Stelle machen jeden Block einmalig. Zweimal = zurück
  static constexpr size_t kFernKopf = 12;
  void schleier(uint8_t* fern, size_t n) const;
  bool empfange(const uint8_t* roh, size_t len, const Paket& p, Inhalt& i, const uint8_t*& daten, size_t& n);

 private:
  struct Lauf {
    Schluessel k{};
    uint32_t raus = 0, rein = 0;
    uint32_t fenster = 0;  // UDP vertauscht Pakete: die letzten 32 Zähler, jeder gilt einmal
    bool offen = false;
  };
  void oeffne(Lauf& l, const uint8_t a[16], const uint8_t b[16]) const;
  static void mac(uint8_t aus[kMac], const Lauf& l, const uint8_t* p, size_t n, bool vonBasis);
  Schluessel s_{};
  Lauf lauf_, neu_;                          // neu_: begrüßt, aber noch nichts daraus gehört (nur Brücke)
  uint8_t zufall_[16] = {}, antwort_[16] = {};  // Basis: Gruss unterwegs. Brücke: letzter Gruss und was sie darauf geantwortet hat
  bool basis_ = false;
};

}  // namespace tafflyn::draht
