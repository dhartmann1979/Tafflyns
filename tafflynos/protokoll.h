// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Schreibt die Meldungen des Starts auf die SD-Karte (protokoll.txt), damit man ohne Kabel sieht, woran es hängt.
// Darin stehen Namen von WLANs und das Ende von Geräteadressen, nie Passwörter. Nach 15 Minuten ist Schluss, das schont die Karte.
#pragma once
#include <circle/logger.h>
#include <circle/sched/task.h>

class CProtokoll : public CTask
{
public:
	CProtokoll (void);
	void Run (void) override;
	static void Schreiben (void);		// was noch im Speicher steht, sofort auf die Karte
};
