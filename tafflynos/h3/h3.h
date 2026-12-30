// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Register des Allwinner H3 (Banana Pi M2 Zero) und H616 (Orange Pi Zero 2, mit -DH616) und die Treiber untereinander
#pragma once
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
#define R32(a) (*(volatile uint32_t *) (uintptr_t) (a))
#ifdef H616
#define CCU 0x03001000u		// Takte und Rücksetzleitungen
#define PIO 0x0300b000u		// Anschlüsse PA bis PI
#define ZEITGEBER 0x03009000u
#define GICD 0x03021000u
#define GICC 0x03022000u
#define SYSCON 0x03000000u
#define SID 0x03006200u
#define UART 0x05000000u
#define SDMMC 0x04020000u
#define EMAC 0x05020000u
enum { IrqTakt = 27, IrqUhr = 30, IrqKabel = 37, IrqNetz = 46, IrqFunk = 68 };	// IrqTakt: die zweite Uhr des Prozessors
#else
#define CCU 0x01c20000u		// Takte und Rücksetzleitungen
#define PIO 0x01c20800u		// Anschlüsse PA bis PG
#define R_PIO 0x01f02c00u	// Anschluss PL
#define ZEITGEBER 0x01c20c00u
#define GICD 0x01c81000u
#define GICC 0x01c82000u
#define SID 0x01c14200u
#define UART 0x01c28000u
#define SDMMC 0x01c0f000u
#define EMAC 0x01c30000u
enum { IrqUhr = 30, IrqKabel = 35, IrqZeitgeber = 50, IrqFunk = 93, IrqNetz = 114 };
#endif
static inline void riegel (void) { __asm volatile ("dsb" ::: "memory"); }
static inline void setze (uint32_t a, uint32_t weg, uint32_t dazu) { R32 (a) = (R32 (a) & ~weg) | dazu; }

void h3_warte (unsigned us);					// beschäftigt, für Treiber
void h3_stift (uint32_t basis, int port, int nr, int art, int zug);	// zug: 0 nichts, 1 hoch, 2 runter
void h3_stift_setze (uint32_t basis, int port, int nr, int an);
void h3_melde (const char *text, ...);
void h3_rauschen (uint32_t x);					// mischt etwas Unvorhersehbares in den Zufall
extern char *h3_ungepuffert;					// 1 MB, den Geräte ohne Umweg lesen und schreiben

// SD-Leitungen: 0 = Karte, 1 = Funkchip
enum { SdAntwort = 1 << 6, SdLang = 1 << 7, SdPruef = 1 << 8, SdDaten = 1 << 9, SdSchreiben = 1 << 10, SdStopp = 1 << 12, SdWarte = 1 << 13, SdAnfang = 1 << 15 };
void sd_beginne (int n);
int sd_takt (int n, unsigned hz);				// 1 = gut
void sd_breite (int n, int vier);
int sd_befehl (int n, unsigned nr, uint32_t arg, uint32_t art, uint32_t antwort[4]);	// ohne Daten
int sd_daten (int n, unsigned nr, uint32_t arg, uint32_t art, uint32_t antwort[4], unsigned block, unsigned anzahl);	// startet, dann sd_schiebe
int sd_schiebe (int n, int schreiben, void *p, unsigned bytes);	// p darf krumm liegen
int sd_belegt (int n, unsigned ms);				// 1 = wieder frei
uint32_t sd_meldung (int n, uint32_t weg);			// Karte hat etwas zu sagen: Bit 16
void sd_wecker (int n, int an);

int netz_beginne (unsigned char mac[6]);
int netz_verbunden (void);
int netz_senden (const void *p, unsigned n);
int netz_lesen (void *p, unsigned n);

void h3_waerme (void);						// der Fühler im Chip, je Chip anders
void h3_takt_beginne (void);
void h3_aus (void);						// Strom weg, kehrt nur zurück, wenn es nicht geht

// Serielle Leitung zur Funkbrücke (kabelleitung.cpp): UART3 am H3, UART5 am H616
void h3_kabel_an (void);
void h3_kabel_aus (void);
void h3_kabel_tempo (unsigned baud);
unsigned h3_kabel_lesen (uint8_t *p, unsigned max);
unsigned h3_kabel_senden (const uint8_t *p, unsigned n);	// so viel ging in den Puffer
int h3_kabel_sendet (void);

extern volatile int h3_funk_wach;				// Funkchip hat sich gemeldet
#ifdef __cplusplus
}
#endif
