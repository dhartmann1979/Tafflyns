// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "uhrdienst.h"
#include "bruecke.h"
#include "kernel.h"
#include "moduldienst.h"
#include "zustand.h"
#include "tafflyn/crypto.hpp"
#include "tafflyn/himmel.hpp"
#include "tafflyn/x25519.hpp"
#include <circle/timer.h>
#include <circle/util.h>
#include <fatfs/ff.h>

using namespace tafflyn;

#define DATEI SD "/uhr/zugang.bin"	// steht in der Datenbank
#define BILDER SD "/wesen/uhr"
#define PNG "iVBORw0KGgo"		// so beginnt jedes PNG in Base64

namespace uhr
{
enum { kUhren = 4, kWartet = 120, kWesen = 24, kBildMax = 84000, kAuftraege = 6, kHaltungen = 7 };	// Haltungen: Reihe wie ARTEN in uhr/src/common/leitung.js, bis 0.5.85 nur die ersten drei
enum { kFrisch = 600, kPause = 60 };	// Sekunden: so lange gelten Werte, frühestens dann neu fragen

struct TUhr { u8 K[4], Key[32]; };
static struct { u32 Art, n; TUhr U[kUhren]; } D;	// so liegt es in der Datenbank
static const u32 kArt = 0x31524855;			// „UHR1“
static struct { char Frage[33]; u32 z; } s_Lauf[kUhren];	// neu nach jedem Start

static struct { boolean bDa, bFertig; unsigned nSeit; u8 Fest[32], Geheim[32], Pub[32]; char Zahl[5]; TUhr Uhr; } N;	// wer sich gerade anmeldet

static struct TStand { u32 nID; boolean bDa; unsigned nGefragt, nSeit, nNr; u8 w[4]; } s_Stand[kWesen];	// Hunger, Laune, Energie, Hygiene
static struct { unsigned nNr; u32 nID; } s_Auftrag[kAuftraege];
static unsigned s_nAuftrag;
static struct { u32 nID, nKey; } s_Bild[40];		// Bilder auf der Karte und zu welchem Aussehen sie gehören
static unsigned s_nBilder;

static unsigned Jetzt (void) { return CTimer::Get ()->GetUptime (); }
static void Hex (char *pZiel, const u8 *p, unsigned n)
{
	for (unsigned i = 0; i < n; i++) *pZiel++ = "0123456789abcdef"[p[i] >> 4], *pZiel++ = "0123456789abcdef"[p[i] & 15];
	*pZiel = 0;
}
static int Ziffer (char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
static boolean AusHex (const char *p, u8 *pZiel, unsigned n)
{
	if (strlen (p) != 2 * n) return FALSE;
	for (unsigned i = 0; i < n; i++)
	{
		const int a = Ziffer (p[2*i]), b = Ziffer (p[2*i+1]);
		if (a < 0 || b < 0) return FALSE;
		pZiel[i] = a << 4 | b;
	}
	return TRUE;
}
static u32 Kennung (const char *p) { u8 b[4]; return AusHex (p, b, 4) ? (u32) b[0] << 24 | b[1] << 16 | b[2] << 8 | b[3] : 0; }

// Text oder Zahl eines Feldes. In einem Text darin steht vor jedem Anführungszeichen ein Schrägstrich, darum trifft die Suche nur die oberste Ebene.
// FALSE: fehlt oder zu lang
static boolean Feld (const char *pJson, const char *pName, char *pZiel, unsigned nMax)
{
	CString Such;
	Such.Format ("\"%s\":", pName);
	const char *p = strstr (pJson, Such);
	unsigned n = 0;
	*pZiel = 0;
	if (!p) return FALSE;
	p += Such.GetLength ();
	const boolean bText = *p == '"';
	if (bText) p++;
	for (; *p && (bText ? *p != '"' : *p >= '0' && *p <= '9'); p++)
	{
		if (*p == '\\') { p++; if (*p != '"' && *p != '\\' && *p != '/') return *pZiel = 0, FALSE; }	// mehr schreibt die Uhr nicht
		if (n + 1 >= nMax) return *pZiel = 0, FALSE;
		pZiel[n++] = *p;
	}
	pZiel[n] = 0;
	return !bText || *p == '"';
}

// ---------------------------------------------------------------- Bilder
static void Pfad (CString *pZiel, u32 nID) { pZiel->Format (BILDER "/%08X.txt", nID); }
static void BilderSuchen (void)
{
	DIR Ordner;
	FILINFO I;
	s_nBilder = 0;
	f_mkdir (SD "/wesen"), f_mkdir (BILDER);	// gibt es sie schon, passiert nichts
	if (f_opendir (&Ordner, BILDER) != FR_OK) return;
	while (s_nBilder < sizeof s_Bild / sizeof s_Bild[0] && f_readdir (&Ordner, &I) == FR_OK && I.fname[0])
	{
		char Name[9] = "", Kopf[9] = "";
		CString P;
		FIL F;
		UINT l = 0;
		if (strlen (I.fname) != 12) continue;
		memcpy (Name, I.fname, 8);
		const u32 nID = Kennung (Name);
		Pfad (&P, nID);
		if (!nID || f_open (&F, P, FA_READ) != FR_OK) continue;
		if (f_read (&F, Kopf, 8, &l) == FR_OK && l == 8 && Kennung (Kopf)) s_Bild[s_nBilder].nID = nID, s_Bild[s_nBilder++].nKey = Kennung (Kopf);
		f_close (&F);
	}
	f_closedir (&Ordner);
}
static u32 Aussehen (const TUhrWesen &w)	// neues Aussehen, neuer Schlüssel
{
	u32 h = 2166136261u ^ kHaltungen;	// Bilder von früher haben weniger, der Browser zeichnet sie neu
	h = (h ^ w.nForm) * 16777619u;
	for (unsigned i = 0; i < w.nBild; i++) h = (h ^ w.Bild[i]) * 16777619u;
	return h ? h : 1;
}
// Solange der Browser das neue Aussehen nicht gezeichnet hat, bleibt das alte Bild
static u32 BildVon (const TUhrWesen &w)
{
	for (unsigned i = 0; i < s_nBilder; i++) if (s_Bild[i].nID == w.nID) return s_Bild[i].nKey;
	return Aussehen (w);
}
const char *Bilder (const char *pID, const char *pSchluessel, const char *p, unsigned n)
{
	static const char Falsch[] = "Diese Bilder passen nicht.";
	const u32 nID = Kennung (pID), nKey = Kennung (pSchluessel);
	if (!nID || !nKey || n > 3 * kBildMax) return Falsch;
	unsigned nZeilen = 0, nAb = 0;
	for (unsigned i = 0; i <= n; i++)
	{
		if (i < n && p[i] != '\n')
		{
			const char c = p[i];
			if (!(c >= 'A' && c <= 'Z') && !(c >= 'a' && c <= 'z') && !(c >= '0' && c <= '9') && c != '+' && c != '/' && c != '=') return Falsch;
			continue;
		}
		if (i - nAb < 100 || i - nAb >= kBildMax || memcmp (p + nAb, PNG, sizeof PNG - 1)) return Falsch;
		nZeilen++, nAb = i + 1;
	}
	if (nZeilen != kHaltungen) return Falsch;
	unsigned k = 0;
	while (k < s_nBilder && s_Bild[k].nID != nID) k++;
	if (k == sizeof s_Bild / sizeof s_Bild[0])		// das älteste weicht
	{
		CString Alt;
		Pfad (&Alt, s_Bild[0].nID);
		f_unlink (Alt);
		memmove (s_Bild, s_Bild + 1, --s_nBilder * sizeof s_Bild[0]);
		k = s_nBilder;
	}
	u8 *q = new u8[n + 9];
	if (!q) return "Gerade ist kein Speicher frei.";
	CString Kopf, P;
	Kopf.Format ("%08X\n", nKey);
	memcpy (q, (const char *) Kopf, 9), memcpy (q + 9, p, n);
	Pfad (&P, nID);
	const boolean bGut = DateiSchreiben (P, q, n + 9);
	delete [] q;
	if (!bGut) return "Die SD-Karte nimmt nichts an.";
	if (k == s_nBilder) s_nBilder++;
	s_Bild[k].nID = nID, s_Bild[k].nKey = nKey;
	return "";
}
static boolean BildLesen (u32 nID, unsigned nHaltung, CString *pZiel)
{
	CString P;
	Pfad (&P, nID);
	char *t = new char[3 * kBildMax + 16];
	if (!t) return FALSE;
	t[DateiLesen (P, t, 3 * kBildMax + 15)] = 0;
	char *p = t;
	for (unsigned i = 0; p && i <= nHaltung; i++) if ((p = strchr (p, '\n'))) p++;
	const boolean bDa = p && *p;
	if (bDa) { if (char *e = strchr (p, '\n')) *e = 0; pZiel->Append (p); }
	delete [] t;
	return bDa;
}

// ---------------------------------------------------------------- Zugang
void Laden (void)
{
	if (DateiLesen (DATEI, &D, sizeof D) != sizeof D || D.Art != kArt || D.n > kUhren) memset (&D, 0, sizeof D), D.Art = kArt;
	BilderSuchen ();
}
static boolean Frisch (void) { return N.bDa && Jetzt () - N.nSeit < kWartet; }
static int Finde (const char *pK)
{
	u8 k[4];
	if (AusHex (pK, k, 4)) for (unsigned i = 0; i < D.n; i++) if (!memcmp (D.U[i].K, k, 4)) return i;
	return -1;
}
static void Mit (u8 *pZiel, const u8 *pG, const char *pWort, const u8 *pPub)
{
	HmacSha256 h (pG, 32);
	h.update (pWort, strlen (pWort)), h.update (N.Pub, 32), h.update (pPub, 32);
	h.final (pZiel);
}
static void Siegel (char *pZiel, unsigned u, char Wer, const char *pD)
{
	CString Kopf;
	Kopf.Format ("%c|%s|%u|", Wer, s_Lauf[u].Frage, s_Lauf[u].z);
	HmacSha256 h (D.U[u].Key, 32);
	u8 m[32];
	h.update ((const char *) Kopf, Kopf.GetLength ()), h.update (pD, strlen (pD));
	h.final (m);
	Hex (pZiel, m, 32);
}
static unsigned Fehler (CString *pZiel, unsigned nStatus, const char *pText)
{
	*pZiel = "{\"fehler\":";
	JsonText (pZiel, pText);
	pZiel->Append ("}");
	return nStatus;
}
// Erster Schritt: Die Uhr legt sich auf ihren Schlüssel fest, bevor sie unseren kennt. So kann niemand probieren, bis die Zahl passt
static unsigned Beginnen (const char *pFest, CString *pZiel)
{
	u8 f[32];
	if (!AusHex (pFest, f, 32)) return Fehler (pZiel, 400, "Das verstehe ich nicht");
	if (D.n >= kUhren) return Fehler (pZiel, 409, "Schon vier Uhren angemeldet");
	if (Frisch () && !gleichKonstant (f, N.Fest, 32)) return Fehler (pZiel, 409, "Gerade meldet sich eine andere Uhr an");
	memset (&N, 0, sizeof N);
	N.bDa = TRUE, N.nSeit = Jetzt ();
	memcpy (N.Fest, f, 32);
	ZufallsBytes (N.Geheim, 32);
	x25519Basis (N.Pub, N.Geheim);
	char h[65];
	Hex (h, N.Pub, 32);
	pZiel->Format ("{\"pub\":\"%s\"}", h);
	return 200;
}
static unsigned Tauschen (const char *pPub, CString *pZiel)
{
	u8 p[32], h[32], g[32], oder = 0;
	boolean bGut = Frisch () && !N.bFertig && AusHex (pPub, p, 32);
	if (bGut)
	{
		Sha256 s;
		s.update (p, 32), s.final (h);
		bGut = gleichKonstant (h, N.Fest, 32);
	}
	if (bGut)
	{
		x25519 (g, N.Geheim, p);
		for (u8 b : g) oder |= b;
		bGut = oder != 0;	// sonst ein unbrauchbarer Punkt: Das Geheimnis wäre bekannt
	}
	if (!bGut) return Fehler (pZiel, 409, "Bitte noch einmal beginnen");
	Mit (N.Uhr.Key, g, "tafflyn-uhr", p);
	Mit (h, g, "kennung", p), memcpy (N.Uhr.K, h, 4);
	Mit (h, g, "zahl", p);
	CString Z;
	Z.Format ("%04u", (((u32) h[0] << 24 | h[1] << 16 | h[2] << 8 | h[3]) & 0x7FFFFFFF) % 10000);
	strcpy (N.Zahl, Z);
	memset (N.Geheim, 0, 32);
	N.bFertig = TRUE;
	char k[9];
	Hex (k, N.Uhr.K, 4);
	pZiel->Format ("{\"k\":\"%s\",\"rechner\":\"tafflyns-pi\"}", k);
	return 200;
}
boolean Bestaetigen (const char *pZahl)
{
	if (!Frisch () || !N.bFertig || strcmp (pZahl, N.Zahl) || D.n >= kUhren) return FALSE;
	memset (&s_Lauf[D.n], 0, sizeof s_Lauf[0]);
	D.U[D.n++] = N.Uhr;
	memset (&N, 0, sizeof N);
	if (DateiSchreiben (DATEI, &D, sizeof D)) return TRUE;
	D.n--;
	return FALSE;
}
void Ablehnen (void) { memset (&N, 0, sizeof N); }
boolean Entfernen (const char *pKennung)
{
	const int i = Finde (pKennung);
	if (i < 0) return FALSE;
	D.n--;
	for (unsigned k = i; k < D.n; k++) D.U[k] = D.U[k+1], s_Lauf[k] = s_Lauf[k+1];
	memset (&D.U[D.n], 0, sizeof D.U[0]), memset (&s_Lauf[D.n], 0, sizeof s_Lauf[0]);
	return DateiSchreiben (DATEI, &D, sizeof D);
}

// ---------------------------------------------------------------- Was sie sieht
static TStand &Stand (u32 nID)
{
	TStand *a = s_Stand;
	for (TStand &s : s_Stand) { if (s.nID == nID) return s; if (s.nGefragt < a->nGefragt) a = &s; }
	memset (a, 0, sizeof *a);
	a->nID = nID;
	return *a;
}
// Im Zustand eines Tafflyns steht "beduerfnisse":[{"name":…,"wert":0.7,…},…] in der Reihenfolge von Need (needs.hpp)
static void WerteLesen (TStand &s, const char *p, unsigned n)
{
	if (!p || !n || !(p = strstr (p, "\"beduerfnisse\":["))) return;
	const char *pEnde = strchr (p, ']');
	u8 w[4];
	for (u8 &x : w)
	{
		p = strstr (p, "\"wert\":");
		if (!p || (pEnde && p > pEnde)) return;
		p += 7;
		unsigned v = *p >= '1' && *p <= '9' ? 100 : 0;	// 0 bis 1, zwei Stellen genügen
		if (!v && p[0] == '0' && p[1] == '.' && p[2] >= '0' && p[2] <= '9') v = (p[2] - '0') * 10 + (p[3] >= '0' && p[3] <= '9' ? p[3] - '0' : 0);
		x = v;
	}
	s.w[0] = w[0], s.w[1] = w[3], s.w[2] = w[1], s.w[3] = w[2];	// Hunger, Energie, Hygiene, Laune
	s.bDa = TRUE, s.nSeit = Jetzt ();
}
static void Fragen (TStand &s)
{
	CBruecke *pB = CBruecke::Get ();
	const unsigned t = Jetzt ();
	if (s.nNr)
	{
		u8 nLage;
		const u8 *p;
		unsigned n;
		if (!pB->FernFertig (s.nNr, &nLage, &p, &n)) return;
		s.nNr = 0;
		if (nLage == 1) WerteLesen (s, (const char *) p, n);
	}
	if ((s.bDa && t - s.nSeit < kFrisch) || (s.nGefragt && t - s.nGefragt < kPause)) return;
	for (const TStand &x : s_Stand) if (x.nNr) return;	// eine Frage zur Zeit, die Leitung zu den Tafflyns ist langsam
	s.nGefragt = t ? t : 1;
	s.nNr = pB->Fern (s.nID, 1 /* NestFern::Zustand */, "", 0);
}
static void Kuerzen (char *p, unsigned nMax)	// nie mitten in einem Umlaut
{
	if (strlen (p) <= nMax) return;
	while (nMax && ((u8) p[nMax] & 0xC0) == 0x80) nMax--;
	p[nMax] = 0;
}
static void WesenText (CString *pZiel, const TUhrWesen &w)
{
	CString T;
	T.Format ("{\"id\":\"%08X\",\"name\":", w.nID);
	pZiel->Append (T);
	JsonText (pZiel, w.Name);
	T.Format (",\"lage\":\"%s\",\"bild\":\"%08X\"", !w.nStufe ? "ei" : w.bSchlaeft ? "schlaf" : "wach", BildVon (w));
	pZiel->Append (T);
	T.Format (",\"haltungen\":%u%s", BildVon (w) == Aussehen (w) ? (unsigned) kHaltungen : 3, w.bDunkel ? ",\"licht\":false" : "");
	pZiel->Append (T);
}
static const char *Satz (const TUhrWesen &w, const TStand &s)
{
	if (w.Gedanke[0]) return w.Gedanke;
	if (w.bSchlaeft || !s.bDa) return "";
	return s.w[0] < 25 ? "Ich hab Hunger." : s.w[2] < 25 ? "Ich bin müde." : s.w[3] < 25 ? "Ich muss mal baden." : "";
}
static void Beantworten (const char *d, CString *pZiel)
{
	static TUhrWesen W[kWesen];
	char t[8], Id[9], z[12];
	CBruecke *pB = CBruecke::Get ();
	const unsigned n = pB ? pB->FuerUhr (W, kWesen) : 0;
	Feld (d, "t", t, sizeof t), Feld (d, "id", Id, sizeof Id);
	if (!strcmp (t, "liste"))
	{
		*pZiel = "{\"name\":\"TafflynOS\",\"liste\":[";
		for (unsigned i = 0; i < n; i++) { if (i) pZiel->Append (","); WesenText (pZiel, W[i]); pZiel->Append ("}"); }
		pZiel->Append ("]}");
		return;
	}
	if (!strcmp (t, "stand"))
	{
		Feld (d, "nr", z, sizeof z);
		const unsigned nNr = atoi (z);
		u8 nLage = 4;
		const u8 *p = 0;
		unsigned l = 0;
		boolean bMeiner = FALSE;	// Antworten auf fremde Fragen gehen die Uhr nichts an
		for (const auto &a : s_Auftrag) if (nNr && a.nNr == nNr) bMeiner = TRUE;
		if (bMeiner && !pB->FernFertig (nNr, &nLage, &p, &l)) { *pZiel = "{\"fertig\":false}"; return; }
		char Text[91 + 3] = "";
		if (p && l && nLage <= 2) l = l < sizeof Text - 1 ? l : sizeof Text - 1, memcpy (Text, p, l), Text[l] = 0;
		Kuerzen (Text, 90);
		pZiel->Format ("{\"fertig\":true,\"ok\":%s,\"text\":", nLage == 1 ? "true" : "false");
		JsonText (pZiel, Text[0] ? Text : nLage == 1 ? "Erledigt." : nLage == 3 ? "Es meldet sich nicht." : "Sieh nach, ob es geklappt hat.");
		pZiel->Append ("}");
		return;
	}
	const u32 nID = Kennung (Id);
	const TUhrWesen *w = 0;
	for (unsigned i = 0; i < n; i++) if (W[i].nID == nID) w = &W[i];
	if (!w) { Fehler (pZiel, 0, "Es ist gerade nicht hier."); return; }
	if (!strcmp (t, "eins"))
	{
		TStand &s = Stand (nID);
		Fragen (s);
		*pZiel = "{\"wesen\":";
		WesenText (pZiel, *w);
		pZiel->Append (",\"satz\":");
		JsonText (pZiel, Satz (*w, s));
		CString T;
		if (s.bDa) T.Format (",\"werte\":[%u,%u,%u,%u]", (unsigned) s.w[0], (unsigned) s.w[1], (unsigned) s.w[2], (unsigned) s.w[3]), pZiel->Append (T);
		pZiel->Append ("}");
		u8 h[Himmel::kBytes];
		if (CModulDienst::Get () && CModulDienst::Get ()->Himmel (h) == sizeof h)
		{
			char x[2 * sizeof h + 1];
			Hex (x, h, sizeof h);
			pZiel->Append (",\"himmel\":\""), pZiel->Append (x), pZiel->Append ("\"");
		}
		pZiel->Append ("}");
		return;
	}
	Feld (d, "was", z, sizeof z);
	const int nWas = atoi (z);
	if (strcmp (t, "pflege") || nWas < 1 || nWas > 11) { Fehler (pZiel, 0, "Das geht hier nicht."); return; }
	CString Auftrag;
	Auftrag.Format ("pflege %d", nWas);
	const unsigned nNr = pB->Fern (nID, 6 /* NestFern::Tun */, (const char *) Auftrag, Auftrag.GetLength ());
	if (!nNr) { Fehler (pZiel, 0, "Gleich noch einmal, bitte."); return; }
	s_Auftrag[s_nAuftrag].nNr = nNr, s_Auftrag[s_nAuftrag].nID = nID;
	s_nAuftrag = (s_nAuftrag + 1) % kAuftraege;
	TStand &s = Stand (nID);
	s.nSeit = Jetzt () - kFrisch, s.nGefragt = 0;	// danach stimmen die Werte nicht mehr, bis dahin bleiben die alten stehen
	pZiel->Format ("{\"nr\":%u}", nNr);
}

unsigned Anfrage (const char *pJson, CString *pZiel, boolean *pbBild)
{
	char x[65], k[9], f[33], z[12], m[65], d[161], Soll[65];
	*pbBild = FALSE;
	if (*pJson != '{') return Fehler (pZiel, 400, "Das verstehe ich nicht");
	if (Feld (pJson, "fest", x, sizeof x)) return Beginnen (x, pZiel);
	if (Feld (pJson, "pub", x, sizeof x)) return Tauschen (x, pZiel);
	Feld (pJson, "k", k, sizeof k), Feld (pJson, "f", f, sizeof f), Feld (pJson, "z", z, sizeof z), Feld (pJson, "m", m, sizeof m), Feld (pJson, "d", d, sizeof d);
	const int u = Finde (k);
	if (u < 0)
	{
		u8 b[4];
		if (Frisch () && N.bFertig && AusHex (k, b, 4) && !memcmp (b, N.Uhr.K, 4)) return *pZiel = "{\"wartet\":true}", 200;
		return Fehler (pZiel, 401, "Diese Uhr kennt die Basis nicht");
	}
	auto &L = s_Lauf[u];
	const u32 nZ = strtoul (z, 0, 10);
	if (!L.Frage[0] || strcmp (f, L.Frage) || nZ <= L.z)	// neu gestartet, die App auf der Uhr war zu, oder jemand wiederholt etwas Mitgehörtes
	{
		if (!L.Frage[0])
		{
			u8 r[16];
			ZufallsBytes (r, sizeof r);
			Hex (L.Frage, r, sizeof r);
			L.z = 0;
		}
		pZiel->Format ("{\"frage\":\"%s\",\"z\":%u}", L.Frage, L.z);
		return 200;
	}
	const u32 nAlt = L.z;
	L.z = nZ;
	Siegel (Soll, u, 'U', d);
	if (strlen (m) != 64 || !gleichKonstant ((const u8 *) m, (const u8 *) Soll, 64))
	{
		L.z = nAlt;
		return Fehler (pZiel, 401, "Diese Uhr kennt die Basis nicht");
	}
	Feld (d, "t", x, 8);
	if (!strcmp (x, "bild"))
	{
		Feld (d, "id", x, 9);
		Feld (d, "haltung", z, sizeof z);
		*pZiel = "";
		if (atoi (z) >= kHaltungen || !Kennung (x) || !BildLesen (Kennung (x), atoi (z), pZiel)) return Fehler (pZiel, 404, "Noch nicht gezeichnet");
		*pbBild = TRUE;
		return 200;
	}
	CString A;
	Beantworten (d, &A);
	*pZiel = "{\"d\":";
	JsonText (pZiel, A);
	Siegel (Soll, u, 'B', A);
	pZiel->Append (",\"m\":\""), pZiel->Append (Soll), pZiel->Append ("\"}");
	return 200;
}

boolean Fragt (void) { return Frisch () && N.bFertig; }
void Json (CString *pZiel)
{
	CString T;
	T.Format ("{\"zahl\":\"%s\",\"uhren\":[", Frisch () && N.bFertig ? N.Zahl : "");
	pZiel->Append (T);
	for (unsigned i = 0; i < D.n; i++)
	{
		char k[9];
		Hex (k, D.U[i].K, 4);
		T.Format ("%s\"%s\"", i ? "," : "", k);
		pZiel->Append (T);
	}
	pZiel->Append ("],\"bilder\":[");
	static TUhrWesen W[kWesen];
	const unsigned n = D.n && CBruecke::Get () ? CBruecke::Get ()->FuerUhr (W, kWesen) : 0;
	boolean bErster = TRUE;
	for (unsigned i = 0; i < n; i++)
	{
		const u32 nKey = Aussehen (W[i]);
		boolean bDa = !W[i].nBild;
		for (unsigned j = 0; j < s_nBilder; j++) if (s_Bild[j].nID == W[i].nID && s_Bild[j].nKey == nKey) bDa = TRUE;
		if (bDa) continue;
		T.Format ("%s{\"id\":\"%08X\",\"key\":\"%08X\",\"aussehen\":\"", bErster ? "" : ",", W[i].nID, nKey);
		pZiel->Append (T);
		BildText (pZiel, W[i].Bild, W[i].nBild);
		pZiel->Append ("\"}");
		bErster = FALSE;
	}
	pZiel->Append ("]}");
}
}
