// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Funkchip des Orange Pi Zero 2 (UWE5622), siehe uwe.cpp
#pragma once
#ifdef __cplusplus
extern "C" {
#endif
int uwe_beginne (const unsigned char *mac);			// 1 = Firmware läuft
int uwe_verbunden (void);
int uwe_senden (const void *p, unsigned n);
int uwe_lesen (void *p, unsigned n);				// 0 = nichts da
int uwe_gast (const char *name, void (*pause) (unsigned));	// in ein offenes WLAN, wartet bis zu 15 Sekunden
void uwe_router (unsigned char *mac);			// in wessen WLAN wir sind
int uwe_blau (int an, const unsigned char *mac);		// Bluetooth, schaltet den Chip selbst ein. mac wie bei uwe_beginne
int uwe_blau_senden (const void *p, unsigned n);		// ein HCI-Paket mit seinem ersten Byte (H4)
unsigned uwe_blau_lesen (void *p, unsigned max);		// was da ist
int lx_blau (int an);						// dasselbe mit der Adresse dieses Rechners
void h3_funk (int an);						// Meldungen des Chips wecken den Prozessor
// für die Probe
void uwe_antwort (const unsigned char *ein, unsigned char *aus);
unsigned uwe_einstellungen (const char *text, unsigned char *ziel);
void uwe_pmk (const char *wort, const unsigned char *name, unsigned n, unsigned char *aus);
#ifdef __cplusplus
}
#endif
