// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "anmeldung.h"
#include "bruecke.h"
#include "kernel.h"
#include "zustand.h"
#include <bearssl.h>
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <circle/util.h>

#define DATEI SD "/anmeldung.bin"
namespace anmeldung
{
struct TGeraet { u8 Pruef[32]; char Name[25]; };
static struct { u32 Art; u8 Salz[16], Pruef[32]; u32 nGeraete; TGeraet G[16]; } D;
static const u32 kArt = 0x31474E41;	// „ANG1“
static unsigned s_nFalsch, s_nGesperrtBis;

static void Ableiten (const char *pWort, const u8 *pSalz, u8 *pZiel)	// PBKDF2 mit HMAC-SHA256
{
	br_hmac_key_context K;
	br_hmac_context H;
	br_hmac_key_init (&K, &br_sha256_vtable, pWort, strlen (pWort));
	u8 u[32];
	static const u8 Eins[4] = {0, 0, 0, 1};
	br_hmac_init (&H, &K, 0);
	br_hmac_update (&H, pSalz, 16);
	br_hmac_update (&H, Eins, 4);
	br_hmac_out (&H, u);
	memcpy (pZiel, u, 32);
	for (unsigned i = 1; i < 30000; i++)
	{
		br_hmac_init (&H, &K, 0);
		br_hmac_update (&H, u, 32);
		br_hmac_out (&H, u);
		for (unsigned k = 0; k < 32; k++) pZiel[k] ^= u[k];
		if (i % 500 == 0) CScheduler::Get ()->Yield ();
	}
}
static boolean Gleich (const u8 *a, const u8 *b) { u8 d = 0; for (unsigned i = 0; i < 32; i++) d |= a[i] ^ b[i]; return !d; }
static void Pruefsumme (const char *pZugang, u8 *pZiel)
{
	br_sha256_context C;
	br_sha256_init (&C);
	br_sha256_update (&C, pZugang, 32);
	br_sha256_out (&C, pZiel);
}
static boolean Sichern (void) { return DateiSchreiben (DATEI, &D, sizeof D); }

void Laden (void) { if (DateiLesen (DATEI, &D, sizeof D) != sizeof D || D.Art != kArt || D.nGeraete > 16) memset (&D, 0, sizeof D); }
boolean Gesetzt (void) { return D.Art == kArt; }

const char *Setzen (const char *pPasswort)
{
	if (Gesetzt ()) return "Es gibt schon ein Passwort.";
	if (strlen (pPasswort) < 8) return "Nimm mindestens 8 Zeichen.";
	ZufallsBytes (D.Salz, sizeof D.Salz);
	Ableiten (pPasswort, D.Salz, D.Pruef);
	D.Art = kArt;
	if (Sichern ()) return "";
	D.Art = 0;
	return "Die SD-Karte nimmt nichts an.";
}

const char *Anmelden (const char *pPasswort, const char *pGeraet, char *pZugang)
{
	const unsigned t = CTimer::Get ()->GetUptime ();
	if (!Gesetzt ()) return "Es gibt noch kein Passwort.";
	if (t < s_nGesperrtBis) return "Zu viele Versuche. Warte eine Minute.";
	if (++s_nFalsch >= 5) s_nFalsch = 0, s_nGesperrtBis = t + 60;	// vor dem Rechnen zählen: Gleichzeitige Versuche helfen nicht
	u8 p[32];
	Ableiten (pPasswort, D.Salz, p);
	if (!Gleich (p, D.Pruef)) return "Das Passwort stimmt nicht.";
	s_nFalsch = 0;
	s_nGesperrtBis = 0;
	u8 z[16];
	ZufallsBytes (z, sizeof z);
	for (unsigned i = 0; i < 16; i++) pZugang[2*i] = "0123456789abcdef"[z[i] >> 4], pZugang[2*i+1] = "0123456789abcdef"[z[i] & 15];
	pZugang[32] = 0;
	if (D.nGeraete == 16) Entfernen (0);				// der älteste Zugang weicht
	TGeraet &G = D.G[D.nGeraete++];
	Pruefsumme (pZugang, G.Pruef);
	strncpy (G.Name, *pGeraet ? pGeraet : "Browser", sizeof G.Name - 1);
	G.Name[sizeof G.Name - 1] = 0;
	return Sichern () ? "" : "Die SD-Karte nimmt nichts an.";
}

const char *Aendern (const char *pAlt, const char *pNeu, const char *pZugang)
{
	const unsigned t = CTimer::Get ()->GetUptime ();
	if (strlen (pNeu) < 8) return "Nimm mindestens 8 Zeichen.";
	if (t < s_nGesperrtBis) return "Zu viele Versuche. Warte eine Minute.";
	if (++s_nFalsch >= 5) s_nFalsch = 0, s_nGesperrtBis = t + 60;
	u8 p[32], Salz[16];
	Ableiten (pAlt, D.Salz, p);
	if (!Gleich (p, D.Pruef)) return "Das bisherige Passwort stimmt nicht.";
	s_nFalsch = 0, s_nGesperrtBis = 0;
	ZufallsBytes (Salz, sizeof Salz);
	Ableiten (pNeu, Salz, p);
	memcpy (D.Salz, Salz, sizeof Salz), memcpy (D.Pruef, p, 32);
	Pruefsumme (pZugang, p);
	for (unsigned i = D.nGeraete; i--;) if (!Gleich (p, D.G[i].Pruef)) Entfernen (i);
	return Sichern () ? "" : "Die SD-Karte nimmt nichts an.";
}

boolean Gilt (const char *pZugang)
{
	if (strlen (pZugang) != 32) return FALSE;
	u8 p[32];
	Pruefsumme (pZugang, p);
	boolean b = FALSE;
	for (unsigned i = 0; i < D.nGeraete; i++) b |= Gleich (p, D.G[i].Pruef);
	return b;
}

void Json (CString *pZiel, const char *pZugang)
{
	u8 p[32];
	Pruefsumme (pZugang, p);
	pZiel->Append ("[");
	for (unsigned i = 0; i < D.nGeraete; i++)
	{
		pZiel->Append (i ? ",{\"name\":" : "{\"name\":");
		JsonText (pZiel, D.G[i].Name);
		pZiel->Append (Gleich (p, D.G[i].Pruef) ? ",\"dieses\":true}" : "}");
	}
	pZiel->Append ("]");
}

boolean Entfernen (unsigned nNr)
{
	if (nNr >= D.nGeraete) return FALSE;
	memmove (&D.G[nNr], &D.G[nNr + 1], (D.nGeraete - nNr - 1) * sizeof D.G[0]);
	memset (&D.G[--D.nGeraete], 0, sizeof D.G[0]);
	return Sichern ();
}
}
