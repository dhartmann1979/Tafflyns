// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Alles, was TafflynOS sich merkt, steht in einer SQLite-Datenbank: SD:/tafflynos.db. Dateien bleiben nur, was der Pi zum Starten braucht
// (config.txt, Kernel, update.txt), die Musik, die Firmware im Vorrat und Tafflyns Welt.
// Jeder Aufruf läuft am Stück durch, wie früher eine Datei: Andere Aufgaben kommen erst danach dran. Nur die wöchentliche Pflege macht Pausen
#pragma once
#include <circle/string.h>
#include <circle/types.h>

struct sqlite3_stmt;

namespace datenbank
{
boolean Oeffnen (void);			// gleich nach dem Einhängen der Karte. Übernimmt dabei Dateien aus älteren Fassungen
void Starten (void);			// Aufgabe für Pflege, tägliche Kopie und das Aufräumen der übernommenen Dateien
void Schliessen (void);			// vor einem Neustart

// Für eine zweite Datenbank (das Verzeichnis der NAS): führt f auf dem Stapel von SQLite aus. Darin nie auf etwas warten
void Auf (void (*f) (void *), void *p);
template <class F> void Rufe (F f) { Auf ([] (void *q) { (*(F *) q) (); }, &f); }

// Ablage: Name wie früher der Pfad, zum Beispiel „mesh/modem.txt“. Pfade mit „SD:/“ davor gehen auch
boolean Gehoert (const char *pPfad);	// steht das in der Datenbank und nicht in einer Datei?
unsigned Lesen (const char *pName, void *pZiel, unsigned nMax);	// 0 = fehlt, leer oder zu groß
boolean Schreiben (const char *pName, const void *p, unsigned n);
int Groesse (const char *pName);	// -1 = gibt es nicht
boolean Loeschen (const char *pName);	// „mesh/*“ löscht alles darunter
typedef void TEintrag (const char *pName, unsigned nGroesse, void *pParam);
void Liste (const char *pAnfang, TEintrag *pFund, void *pParam);	// alle, deren Name so beginnt, nach Namen

// Protokoll: jeder Start hat eine Nummer, die letzten zehn bleiben
void ProtokollBeginn (void);
boolean Protokoll (const char *pText, unsigned n);
unsigned ProtokollLesen (unsigned nDavor, char *pZiel, unsigned nMax);	// das Ende davon. nMax = 0: nur die Größe

// Verlauf: ein Wert je Minute und Quelle („pi“, „bruecke“ oder die Kennung eines Tafflyns)
struct TMinute { u32 nZeit; int w[6]; };		// Bedeutung der Werte kennt nur, wer sie schreibt
boolean VerlaufSchreiben (const char *pQuelle, const TMinute *p, unsigned n);
unsigned VerlaufLesen (const char *pQuelle, u32 nAb, unsigned nSchritt, CString *pZiel, unsigned nMax);	// JSON-Zeilen [zeit,w0,…], je Schritt Mittelwerte

// Musik: gemerkte Angaben je Lied, damit der Start nicht jede Datei öffnen muss
unsigned LiedLesen (const char *pPfad, u32 nGroesse, void *pZiel, unsigned nMax);
boolean LiedSchreiben (const char *pPfad, u32 nGroesse, const void *p, unsigned n);
void Sammeln (boolean bBeginn);			// viele Änderungen auf einmal: davor TRUE, danach FALSE

// Sicherung: jede Nacht gepackt nach SD:/sicherung/tafflynos-<Tag>.db.gz, die letzten sieben bleiben
unsigned Sicherungen (char (*pTage)[11], unsigned nMax);	// „2026-12-27“, neueste zuerst. pTage braucht nMax + 1 Plätze
boolean Sichern (void);
const char *Annehmen (const u8 *p, unsigned n);			// gepackte Datenbank, wird beim nächsten Start eingesetzt. Leer = hat geklappt
const char *Zurueckholen (const char *pTag);

// Pflege
const char *PflegeSetzen (boolean bAn, unsigned nTag, unsigned nStunde);	// nTag: 0 = Montag
void PflegeJetzt (void);
void Json (CString *pZiel);
}
