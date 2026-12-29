// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "zuhoeren.h"
#include "bruecke.h"
#include "zustand.h"
#include "tafflyn/gespraech.hpp"
#include <circle/timer.h>

namespace zuhoeren
{
static tafflyn::gespraech::Lauscher s_L;

void Hoere (const u8 *p, unsigned n)
{
	s_L.gruppe (CBruecke::Get () ? CBruecke::Get ()->Gruppe () : "");
	s_L.hoere (p, n, CTimer::Get ()->GetUptime ());
}

void Json (CString *pZiel)
{
	const unsigned t = CTimer::Get ()->GetUptime ();
	pZiel->Append ("{\"zeilen\":[");
	for (int i = 0; i < s_L.zahl (); i++)
	{
		const tafflyn::gespraech::Zeile &z = s_L.zeile (i);
		CString s;
		s.Format ("%s{\"nr\":%u,\"von\":%u,\"an\":%u,\"vor\":%u,\"vonname\":", i ? "," : "", (unsigned) z.nr, (unsigned) z.von, (unsigned) z.an, t - (unsigned) z.um);
		pZiel->Append (s);
		JsonText (pZiel, z.vonName[0] ? z.vonName : "Ein Tafflyn");
		pZiel->Append (",\"anname\":");
		JsonText (pZiel, z.anName[0] || !z.an ? z.anName : "Ein Tafflyn");
		pZiel->Append (",\"text\":");
		JsonText (pZiel, z.text);
		pZiel->Append ("}");
	}
	pZiel->Append ("]}");
}
}
