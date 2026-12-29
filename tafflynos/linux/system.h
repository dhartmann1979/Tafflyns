// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Was TafflynOS vom Linux-Kern braucht. system.c kennt nur Linux, geraet.cpp nur Circle, dies hier ist die Grenze dazwischen
#pragma once
#ifdef __cplusplus
extern "C" {
#endif
void lx_schreiben (const void *p, unsigned n);			// Konsole
unsigned long long lx_us (void);				// seit dem Start, Mikrosekunden
void lx_schlaf (unsigned us);
void lx_zufall (void *p, unsigned n);
void *lx_neu (unsigned long n);
void *lx_groesser (void *p, unsigned long n);
void lx_frei (void *p);
void *lx_stapel (unsigned *n);					// legt drauf, was Linux mehr braucht
void lx_stapel_weg (void *p, unsigned n);
unsigned long lx_speicher (int bFrei);				// KB
int lx_modell (char *p, unsigned n);
const char *lx_chip (void);

int lx_karte (void);						// 1 = offen
unsigned long long lx_karte_groesse (void);
int lx_karte_lesen (unsigned long long ort, void *p, unsigned n);
int lx_karte_schreiben (unsigned long long ort, const void *p, unsigned n);

void lx_led (int an);
int lx_grad (void);						// Tausendstel Grad, 0 = unbekannt
unsigned lx_takt (int was);					// Hz. 0 jetzt, 1 kleinster, 2 größter
int lx_takt_setzen (unsigned hz);
void lx_wachhund (unsigned s);
void lx_ende (int aus) __attribute__ ((noreturn));		// 0 = neu starten, 1 = ausschalten

int lx_netz (int wlan, unsigned char mac[6]);			// Nummer der Karte, -1 = keine da
int lx_netz_verbunden (int nr);
int lx_netz_senden (int nr, const void *p, unsigned n);
int lx_netz_lesen (int nr, void *p, unsigned n);		// 0 = nichts da
void lx_warten (unsigned us);					// bis ein Paket kommt, höchstens so lange

int lx_wlan_start (const char *land);
int lx_wlan_heim (const char *einstellungen);
int lx_wlan_offen (const char *name, int kanal);
int lx_wlan_verbunden (void);
int lx_wlan_empfang (void);					// dBm, 0 = nicht verbunden
void lx_wlan_suchen (void (*dazu) (const char *name, unsigned n, int dbm, int art, void *p), void *p, void (*pause) (unsigned ms));	// art wie TArt in wlansuche.h
#ifdef __cplusplus
}
#endif
