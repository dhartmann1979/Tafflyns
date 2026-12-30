// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "updateliste.h"
#include "aktualisieren.h"
#include "badgedienst.h"
#include "bruecke.h"
#include "kernel.h"
#include "matrixdienst.h"
#include "meshdienst.h"
#include "minibasis.h"
#include "monitor.h"
#include "zustand.h"
#include <circle/machineinfo.h>
#include <circle/timer.h>
#include <circle/util.h>

namespace updateliste
{
static unsigned s_nGefragt;
static void (*s_pWer) (const TEintrag &E);

void Fassung (CString *pZiel, u32 v) { if (v) pZiel->Format ("%u.%u.%u", (unsigned) (v >> 16), (unsigned) (v >> 8 & 255), (unsigned) (v & 255)); else *pZiel = ""; }
u32 Zahl (const char *p)
{
	u32 v = 0;
	for (unsigned i = 0; i < 3; i++)
	{
		unsigned z = 0;
		if (*p < '0' || *p > '9') return 0;
		for (; *p >= '0' && *p <= '9' && z < 256; p++) z = z * 10 + *p - '0';
		if (z > 255 || (i < 2 && *p++ != '.')) return 0;
		v = v << 8 | z;
	}
	return v;
}
boolean Offen (void) { return s_nGefragt && CTimer::Get ()->GetUptime () - s_nGefragt < 30; }

void Dazu (CString *pZiel, const TEintrag &E)
{
	if (s_pWer) return s_pWer (E);
	const unsigned l = pZiel->GetLength ();
	CString T;
	T.Format ("%s{\"art\":\"%s\",\"weg\":\"%s\",\"lage\":%u,\"prozent\":%d,\"da\":%s,\"vor\":%d,\"knopf\":%s", l && ((const char *) *pZiel)[l - 1] == '}' ? "," : "", E.pArt, E.pWeg, (unsigned) E.Lage, E.nProzent,
		  E.bDa ? "true" : "false", E.nVor, E.bKnopf ? "true" : "false");
	pZiel->Append (T);
	const struct { const char *p; const CString &t; } W[] = {{"id", E.ID}, {"name", E.Name}, {"geraet", E.Geraet}, {"fassung", E.Fassung}, {"neu", E.Neu}, {"text", E.Text}};
	for (const auto &w : W) T.Format (",\"%s\":", w.p), pZiel->Append (T), JsonText (pZiel, w.t);
	const struct { const char *p; int n; } Z[] = {{"akku", E.nAkku}, {"last", E.nLast}, {"grad", E.nGrad}, {"frei", E.nFrei}, {"rssi", E.nRSSI}, {"seit", E.nSeit}};
	for (const auto &z : Z) if (z.n != Ohne) T.Format (",\"%s\":%d", z.p, z.n), pZiel->Append (T);
	pZiel->Append (E.bLaedtAkku ? ",\"laedt\":true}" : "}");
}

static void Basis (CString *pZiel)
{
	TEintrag E ("basis", "internet");
	E.Name = "TafflynOS", E.Geraet = CMachineInfo::Get ()->GetMachineName (), E.Fassung = TAFFLYN_VERSION;
	if (const CAktualisierung *p = CAktualisierung::Get ())
	{
		p->Neueste (&E.Neu);
		E.Lage = p->StartetNeu () ? StartetNeu : p->AmLaden () ? Laedt : p->Gescheitert () ? Fehler : E.Neu.GetLength () ? Bereit : Aktuell;
		E.nProzent = p->Prozent ();
		if (E.Lage == Fehler) E.Text = "Das letzte Update hat nicht geklappt. Die Basis versucht es von selbst noch einmal.";
		E.bKnopf = E.Lage == Bereit || E.Lage == Fehler;
	}
	if (CMonitor::Get ()) CMonitor::Get ()->Jetzt (&E.nLast, &E.nGrad, &E.nFrei, &E.nRSSI);
	if (!E.nRSSI) E.nRSSI = Ohne;		// am Kabel
	E.nSeit = CTimer::Get ()->GetUptime ();
	Dazu (pZiel, E);
}
static void Reihum (CString *pZiel)
{
	Basis (pZiel);
	if (CBruecke::Get ()) CBruecke::Get ()->UpdateJson (pZiel);
	if (CMiniBasis::Get ()) CMiniBasis::Get ()->UpdateJson (pZiel);
	if (CMeshDienst::Get ()) CMeshDienst::Get ()->UpdateJson (pZiel);
	matrixdienst::UpdateJson (pZiel);
	badgedienst::UpdateJson (pZiel);
}
void Alle (void (*pWer) (const TEintrag &E))
{
	CString Leer;
	s_pWer = pWer;
	Reihum (&Leer);
	s_pWer = 0;
}
void Json (CString *pZiel)
{
	const unsigned t = CTimer::Get ()->GetUptime ();
	s_nGefragt = t ? t : 1;
	pZiel->Append ("{\"geraete\":[");
	Reihum (pZiel);
	pZiel->Append ("]}");
}

const char *Befehl (const char *pArt, const char *pID)
{
	static const char Weg[] = "Dieses Gerät ist gerade nicht zu erreichen.";
	const auto Ist = [pArt] (const char *p) { return !strcmp (pArt, p); };
	if (Ist ("basis")) { if (!CAktualisierung::Get ()) return Weg; CAktualisierung::Get ()->Nachsehen (); return ""; }
	if (Ist ("bruecke")) { if (!CBruecke::Get () || !CBruecke::Get ()->Offen ()) return Weg; CBruecke::Get ()->Nachsehen (); return ""; }
	if (Ist ("tafflyn"))
	{
		const u32 nID = strtoul (pID, 0, 10);
		return CBruecke::Get () && CBruecke::Get ()->Hoert (nID) && CBruecke::Get ()->Fern (nID, 6, "update", 6) ? "" : Weg;
	}
	if (Ist ("mini")) return CMiniBasis::Get () ? CMiniBasis::Get ()->Nachsehen (pID) : Weg;
	if (Ist ("modem")) return CMeshDienst::Get () ? CMeshDienst::Get ()->ModemErneuern ("", "") : Weg;
	if (Ist ("badge")) return badgedienst::SpielAuf (pID);
	return "Dieses Gerät holt sich das Update von selbst.";
}
}
