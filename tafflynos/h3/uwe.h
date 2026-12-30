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
// ESP-NOW über denselben Chip: ganze Action-Rahmen nach 802.11 mit ihrem Kopf (24 Bytes), ohne Prüfsumme am Ende. Alles wird abgefragt, nichts ruft zurück
int uwe_aktion (int kanal, const unsigned char *mac);	// 0 = Kanal des WLANs (nötig, wenn WLAN läuft), 1 bis 13 = ohne WLAN hier bleiben, -1 = aus
int uwe_aktion_kanal (void);				// worauf er gerade hört, 0 = nirgends
unsigned uwe_aktion_senden (const void *rahmen, unsigned n);	// Nummer, 0 = gerade nicht. Den Absender setzt der Treiber ein
int uwe_aktion_fertig (unsigned *nummer);		// 1 = bestätigt (Rundruf: gesendet), 0 = nicht, -1 = nichts Neues
unsigned uwe_aktion_lesen (void *p, unsigned max, int *staerke);	// Länge, 0 = nichts da. Bitte regelmäßig, am Kabel treibt es den Chip an
void uwe_adresse (unsigned char *mac);			// so heißt dieser Rechner im Funk
int lx_aktion (int kanal);					// uwe_aktion mit der Adresse dieses Rechners
int lx_blau (int an);						// dasselbe mit der Adresse dieses Rechners
void h3_funk (int an);						// Meldungen des Chips wecken den Prozessor
// für die Probe
void uwe_antwort (const unsigned char *ein, unsigned char *aus);
unsigned uwe_einstellungen (const char *text, unsigned char *ziel);
void uwe_pmk (const char *wort, const unsigned char *name, unsigned n, unsigned char *aus);
#ifdef __cplusplus
}
#endif
