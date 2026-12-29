// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "modulschalter.h"
#include "matrixdienst.h"
#include "zustand.h"
#include <circle/logger.h>
#include <circle/util.h>
#include <fatfs/ff.h>

#define DATEI "SD:/module/schalter.txt"
namespace modul
{
static const char Von[] = "schalter";
static const struct { const char *pName; int nBraucht; } L[Zahl] = {
	{"wetter", -1}, {"sprache", -1}, {"ki", Sprache}, {"google", Sprache}, {"haus", Sprache}, {"radio", -1}, {"ansage", Sprache}, {"mikro", Sprache}, {"ruf", Sprache},
	{"mesh", -1}, {"observer", Mesh}, {"luecke", Mesh}, {"musik", -1}, {"aprs", Mesh}, {"himmel", -1}, {"zeitung", -1}, {"kino", -1}, {"flug", Wetter}};
static boolean s_bAn[Zahl], s_bGeladen;

// Zweites Feld der Zeile, die mit pTeil beginnt, ist nicht leer. Felder mit Tabulator getrennt
static boolean Steht (const char *pText, const char *pTeil)
{
	const unsigned l = strlen (pTeil);
	for (const char *z = pText; z && *z; z = strchr (z, '\n') ? strchr (z, '\n') + 1 : 0)
		if (!strncmp (z, pTeil, l) && z[l] == '\t') return z[l+1] != '\t' && z[l+1] != '\n' && z[l+1];
	return FALSE;
}
// Noch nie geschaltet: an ist, was schon eingerichtet war. Auf einer neuen Karte ist also alles aus
static void Vorgabe (boolean *pAn)
{
	static char t[6000];
	memset (pAn, 0, Zahl * sizeof *pAn);
	pAn[Wetter] = DateiLesen ("SD:/module/wetter.txt", t, 300) > 2;
	const boolean bSender = DateiLesen ("SD:/module/sender.txt", t, 4200) > 2;
	t[DateiLesen ("SD:/sprache/wahl.txt", t, sizeof t - 1)] = 0;
	pAn[Haus] = Steht (t, "haus");
	pAn[Ki] = Steht (t, "denken");
	pAn[Google] = Steht (t, "google-zugang") || Steht (t, "google");
	pAn[Mikro] = Steht (t, "mikro");
	const boolean bSonos = Steht (t, "sonos"), bHoeren = Steht (t, "hoeren");
	pAn[Ansage] = bSonos && Steht (t, "sprechen");
	pAn[Radio] = bSender;
	pAn[Ruf] = bHoeren;
	pAn[Sprache] = pAn[Haus] || pAn[Ki] || pAn[Google] || pAn[Mikro] || pAn[Ansage] || pAn[Ruf];
	t[DateiLesen ("SD:/mesh/mqtt.txt", t, 1600)] = 0;
	for (const char *z = t; z && *z; z = strchr (z, '\n') ? strchr (z, '\n') + 1 : 0) pAn[*z == 'M' ? Luecke : Observer] = TRUE;
	pAn[Mesh] = pAn[Observer] || pAn[Luecke] || DateiLesen ("SD:/mesh/modem.txt", t, 100) > 2;
}
// „name=1“ je Zeile, die letzte heißt „ende“.
static boolean Lies (const char *pPfad)
{
	char t[600];
	t[DateiLesen (pPfad, t, sizeof t - 1)] = 0;
	const unsigned n = strlen (t);
	if (n < 5 || strcmp (t + n - 5, "ende\n")) return FALSE;
	for (unsigned i = 0; i < Zahl; i++)
		for (const char *z = t; z && *z; z = strchr (z, '\n') ? strchr (z, '\n') + 1 : 0)
		{
			const unsigned l = strlen (L[i].pName);
			if (!strncmp (z, L[i].pName, l) && z[l] == '=') s_bAn[i] = z[l+1] == '1';
		}
	return TRUE;
}
static boolean Sichern (const boolean *pAn)
{
	CString T, Z;
	for (unsigned i = 0; i < Zahl; i++) Z.Format ("%s=%u\n", L[i].pName, pAn[i] ? 1 : 0), T.Append (Z);
	T.Append ("ende\n");
	return DateiSchreiben (DATEI, (const char *) T, T.GetLength ());
}
static void Laden (void)
{
	if (s_bGeladen) return;
	s_bGeladen = TRUE;
	Vorgabe (s_bAn);	// gilt auch für Module, die es beim letzten Schalten noch nicht gab
	if (Lies (DATEI)) return;
	Sichern (s_bAn);	// sonst schaltete sich nach dem nächsten Start von selbst ein, was dazwischen eingetragen wird
}

boolean Gewaehlt (TModul m) { Laden (); return s_bAn[m]; }
boolean An (TModul m) { Laden (); return s_bAn[m] && (L[m].nBraucht < 0 || s_bAn[L[m].nBraucht]); }

const char *Setzen (const char *pName, boolean bAn)
{
	Laden ();
	unsigned i = 0;
	while (i < Zahl && strcmp (L[i].pName, pName)) i++;
	if (i == Zahl) return "Dieses Modul kenne ich nicht.";
	boolean b[Zahl];
	memcpy (b, s_bAn, sizeof b);
	b[i] = bAn;
	if (bAn && L[i].nBraucht >= 0) b[L[i].nBraucht] = TRUE;
	if (!Sichern (b)) return "Die SD-Karte nimmt nichts an.";
	memcpy (s_bAn, b, sizeof b);
	CLogger::Get ()->Write (Von, LogNotice, "%s ist jetzt %s", pName, bAn ? "an" : "aus");
	return "";
}
void Json (CString *pZiel, boolean (*pFertig) (TModul m))
{
	Laden ();
	for (unsigned i = 0; i < Zahl; i++)
	{
		CString T;
		T.Format ("%s\"%s\":%s", i ? "," : "{", L[i].pName, !pFertig ? (An ((TModul) i) ? "true" : "false") : !s_bAn[i] ? "0" : pFertig ((TModul) i) ? "1" : "2");
		pZiel->Append (T);
	}
	pZiel->Append ("}");
}
void Kopf (CString *pZiel)
{
	pZiel->Append ("const MODUL=");
	Json (pZiel);
	pZiel->Append (";\n");
	if (matrixdienst::Da ()) pZiel->Append ("MODUL.matrix=true;\n");	// kein Schalter: Das Menü gibt es nur mit gekoppelter Uhr
}
}
