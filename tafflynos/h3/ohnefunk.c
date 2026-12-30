// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Banana Pi mit eigenem Unterbau, solange es noch keinen eigenen Treiber für seinen Funkchip gibt: ohne WLAN, mit Netzwerkkabel
#include "../linux/system.h"
int lx_wlan_start (const char *land) { (void) land; return 0; }
int lx_wlan_heim (const char *t) { (void) t; return 0; }
int lx_wlan_offen (const char *name, int kanal) { (void) name, (void) kanal; return 0; }
int lx_wlan_verbunden (void) { return 0; }
int lx_wlan_empfang (void) { return 0; }
void lx_wlan_suchen (void (*dazu) (const char *, unsigned, int, int, void *), void *p, void (*pause) (unsigned)) { (void) dazu, (void) p, (void) pause; }
