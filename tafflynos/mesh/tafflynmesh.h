// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// TafflynMesh: der Repeater von MeshCore, unverändert, dazu Buchführung für Webinterface und Modem-Anzeige
#pragma once
#include <stddef.h>
#include <stdint.h>

#include "plattform.h"

class Zweitmodem;
namespace tafflynmesh {
void starte(Leitung* l, const char* token);
void takt();  // so oft wie möglich, mindestens alle 20 ms
// Befehle wie in der MeshCore-App unter „Repeater“, zum Beispiel „set name Turm“. antwort: mindestens 200 Byte
void befehl(const char* zeile, char* antwort);
// Fragt alle, die mich direkt hören, wer sie sind. false = kein Modem oder eben erst gefragt
bool suche();
// Ping: ein Spurpaket hin und zurück, jede Station darauf schreibt dazu, wie gut sie gehört hat. Kennung: 12 Hexziffern, bei Namenlosen 2 bis 6.
// weg: 0 direkt, 1 über den gelernten Weg, 2 über die berechnete Route. Leer = unterwegs, sonst der Grund. mal: so oft nacheinander, höchstens 20
const char* ping(const char* kennung, int weg, int mal);
void pingEnde();
size_t pingJson(char* ziel, size_t max);  // laufender Ping und die letzten Ergebnisse, 0 = passt nicht
// Entfernt Stationen, die länger als tage still sind (0 = alle), oder nur eine (12 Hexziffern). Wie viele es waren, -1 = Angabe falsch
int raeumeAuf(uint32_t tage, const char* kennung);
void behalte(uint16_t tage);  // so lange bleibt eine stille Station stehen, 0 = für immer
// Für die Karten der Observer: wem diese Station gehört (öffentlicher Schlüssel der MeshCore-App, 64 Hexziffern, oder leer)
void besitzer(const char* schluessel, const char* email);
void neuesModem(Leitung* l, const char* token);
const char* modemFassung();   // leer = nicht verbunden
// Für die Eltern-Post (postdienst.h), die als eigenes Endgerät neben dem Repeater wohnt: alles Gehörte, und fertige Pakete hinaus
void mithoerer(void (*f)(const uint8_t* d, int n));
bool sende(const uint8_t* d, int n);  // false = gerade nicht
struct Funkwerte { bool bereit; uint32_t hz, bandbreite; int sf, cr, dbm; bool weitergeben; };
Funkwerte funkwerte();
void zweites(Zweitmodem* z);  // Weg neben dem Funk, nullptr = keiner
void drehe(uint8_t viertel);  // Anzeige des Modems, Viertelumdrehungen im Uhrzeigersinn
// Das Bild auf dem Modem: Breite (2) | Höhe (2) | Bit 0 E-Ink, Bit 1 und 2 Drehung | Zeilen, je Zeile auf Bytes gerundet. 0 = noch keins
size_t schirm(uint8_t* ziel, size_t max);
size_t statistik(char* ziel, size_t max);  // Stunden, Paketarten, Strecken und Verläufe für Linkkarte und Grafen, 0 = passt nicht
size_t json(char* ziel, size_t max, int hoechstens = 1000);  // Zustand für das Webinterface, 0 = passt nicht. hoechstens: nur so viele Stationen, die zuletzt gehörten
// Für Observer, siehe mqttnetz.h. Die letzten Pakete bleiben liegen, jedes hat eine laufende Nummer
uint32_t pakete();                                       // Nummer, die das nächste bekommt
size_t paketMelden(uint32_t nr, char* ziel, size_t max);  // 0 = nicht mehr da
size_t zustandMelden(char* ziel, size_t max, bool da);
const char* name();
const char* kurz();                                      // die ersten 8 Ziffern der Kennung
const char* kennung();                                   // öffentlicher Schlüssel, große Hexziffern
bool unterschrift(const char* fuer, char* ziel, size_t max);  // Anmeldung für einen Server, gilt eine Stunde
unsigned long ms();
// Für APRS, siehe aprs.h
struct Station { uint8_t id[6]; char name[32]; uint8_t art, stationen; bool nah, mqtt, ort; int16_t rssi; int8_t snr; int32_t lat, lon; uint32_t her, nahHer; };  // her: vor so vielen Sekunden gehört, nahHer: ohne Station dazwischen
struct Ich { int frisch; uint32_t promille, akkuMv, heute; };
struct Tag { unsigned tag, stunde, minute; };
int stationen();
Station station(int i);
struct Weg2 { char a[9], b[9]; int16_t rssi; int8_t snr; uint16_t mal; uint32_t her; bool mqtt; };  // b hat a gehört, kurze Kennungen in Hex, leer = ich
int wege();
Weg2 weg(int i);
Ich ich();
Tag tag(uint32_t unix);
uint32_t sendedauer(int n);  // ms für n Byte
}  // namespace tafflynmesh
