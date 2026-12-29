// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "modulschalter.h"
#include "matrixdienst.h"
#include "zustand.h"
#include "module/ansichtplan.h"
#include <circle/logger.h>
#include <circle/util.h>
#include <fatfs/ff.h>

#define DATEI "SD:/module/schalter.txt"
#define REIHE "SD:/module/reihe.txt"
#define ANSICHTEN "SD:/module/ansichten.txt"
namespace modul
{
static const char Von[] = "schalter";
static const struct { const char *pName; int nBraucht; } L[Zahl] = {
	{"wetter", -1}, {"sprache", -1}, {"ki", Sprache}, {"google", Sprache}, {"haus", Sprache}, {"radio", -1}, {"ansage", Sprache}, {"mikro", Sprache}, {"ruf", Sprache},
	{"mesh", -1}, {"observer", Mesh}, {"luecke", Mesh}, {"musik", -1}, {"aprs", Mesh}, {"himmel", -1}, {"zeitung", -1}, {"kino", -1}, {"flug", Wetter}, {"nachschlagen", -1}};
static boolean s_bAn[Zahl], s_bGeladen;
static u8 s_Reihe[Zahl];
static unsigned s_nReihe;
static char s_Ansicht[ansicht::Seiten][ansicht::Laenge];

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
// Namen mit Komma. FALSE bei Unbekanntem oder Doppeltem, übernommen wird dann nur, was davor steht
static boolean Reihen (const char *p, u8 *pReihe, unsigned *pZahl)
{
	*pZahl = 0;
	while (*p && *p != '\n')
	{
		const char *e = p;
		while (*e && *e != ',' && *e != '\n') e++;
		const unsigned l = e - p;
		unsigned i = 0;
		while (i < Zahl && (strlen (L[i].pName) != l || strncmp (L[i].pName, p, l))) i++;
		if (i == Zahl) return FALSE;
		for (unsigned k = 0; k < *pZahl; k++) if (pReihe[k] == i) return FALSE;
		pReihe[(*pZahl)++] = i;
		p = *e == ',' ? e + 1 : e;
	}
	return TRUE;
}
static void Laden (void)
{
	if (s_bGeladen) return;
	s_bGeladen = TRUE;
	char r[256];
	r[DateiLesen (REIHE, r, sizeof r - 1)] = 0;
	Reihen (r, s_Reihe, &s_nReihe);
	static char a[ansicht::Seiten * (ansicht::Laenge + 12)];	// „himmel=flug,-wetter“ je Zeile
	a[DateiLesen (ANSICHTEN, a, sizeof a - 1)] = 0;
	for (const char *z = a, *e; (e = strchr (z, '\n')); z = e + 1)
	{
		const char *g = strchr (z, '=');
		if (!g || g > e || e - g > ansicht::Laenge) continue;
		const int i = ansicht::Seite (z, g - z);
		if (i < 0) continue;
		memcpy (s_Ansicht[i], g + 1, e - g - 1);
		s_Ansicht[i][e - g - 1] = 0;
		if (!ansicht::Gut (i, s_Ansicht[i])) s_Ansicht[i][0] = 0;
	}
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
const char *Ordnen (const char *pReihe)
{
	Laden ();
	u8 r[Zahl];
	unsigned n;
	if (!Reihen (pReihe, r, &n)) return "Diese Reihenfolge verstehe ich nicht. Lade die Seite neu.";
	CString T;
	T.Format ("%s\n", pReihe);
	if (!DateiSchreiben (REIHE, (const char *) T, T.GetLength ())) return "Die SD-Karte nimmt nichts an.";
	memcpy (s_Reihe, r, sizeof r);
	s_nReihe = n;
	return "";
}
const char *Ansicht (const char *pSeite, const char *pTeile)
{
	Laden ();
	const int n = ansicht::Seite (pSeite, strlen (pSeite));
	if (!ansicht::Gut (n, pTeile)) return "Diese Anordnung verstehe ich nicht. Lade die Seite neu.";
	CString T, Z;
	for (int i = 0; i < ansicht::Seiten; i++) Z.Format ("%s=%s\n", ansicht::S[i].pName, i == n ? pTeile : s_Ansicht[i]), T.Append (Z);
	if (!DateiSchreiben (ANSICHTEN, (const char *) T, T.GetLength ())) return "Die SD-Karte nimmt nichts an.";
	strcpy (s_Ansicht[n], pTeile);
	return "";
}
void Reihe (CString *pZiel)
{
	Laden ();
	pZiel->Append ("[");
	for (unsigned i = 0; i < s_nReihe; i++) pZiel->Append (i ? ",\"" : "\""), pZiel->Append (L[s_Reihe[i]].pName), pZiel->Append ("\"");
	pZiel->Append ("]");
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
	pZiel->Append (";\nconst ANSICHT=");
	for (int i = 0; i < ansicht::Seiten; i++)	// geprüft, darum ohne Umschreiben: nur Buchstaben, Ziffern, Komma, Minus
	{
		CString T;
		T.Format ("%s\"%s\":\"%s\"", i ? "," : "{", ansicht::S[i].pName, s_Ansicht[i]);
		pZiel->Append (T);
	}
	pZiel->Append ("};\n");
	if (matrixdienst::Da ()) pZiel->Append ("MODUL.matrix=true;\n");	// kein Schalter: Das Menü gibt es nur mit gekoppelter Uhr
}
}
