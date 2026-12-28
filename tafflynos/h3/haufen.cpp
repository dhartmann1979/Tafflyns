// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Speicher verteilt derselbe Verwalter wie auf dem Raspberry Pi (heapallocator.cpp aus Circle)
#include "../linux/system.h"
#include <circle/heapallocator.h>
#include <circle/new.h>
#include <circle/util.h>

static char s_Platz[sizeof (CHeapAllocator)] __attribute__ ((aligned (16)));	// wird vor allen anderen Objekten gebraucht
static CHeapAllocator *s_p;
extern "C" {
unsigned long lx_ram (void);
void h3_haufen (char *p, size_t n)
{
	p = (char *) (((uintptr) p + 63) & ~(uintptr) 63);
	s_p = new (s_Platz) CHeapAllocator ("haufen");
	s_p->Setup ((uintptr) p, n - 64, 0);
}
void *lx_neu (unsigned long n) { return s_p->Allocate (n ? n : 1); }
void *lx_groesser (void *p, unsigned long n) { return s_p->ReAllocate (p, n ? n : 1); }
void lx_frei (void *p) { s_p->Free (p); }
void *malloc (size_t n) { return lx_neu (n); }
void *realloc (void *p, size_t n) { return lx_groesser (p, n); }
void free (void *p) { lx_frei (p); }
void *calloc (size_t a, size_t b) { void *p = lx_neu (a * b); if (p) memset (p, 0, a * b); return p; }
unsigned long lx_speicher (int bFrei) { return bFrei ? s_p->GetFreeSpace () / 1024 : lx_ram (); }
// Aufgeräumt wird nie, TafflynOS hört nur mit einem Neustart auf
void *__dso_handle = 0;
int __aeabi_atexit (void *, void (*) (void *), void *) { return 0; }
void _init (void) {}
void _fini (void) {}
}
void DebugHexDump (const void *, unsigned, const char *, unsigned) {}
