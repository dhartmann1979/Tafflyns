// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Chronik von Tafflyns Welt für das Museum: wer einzog, schlüpfte, den Beruf wechselte oder ging (tafflyn/chronik.hpp)
#pragma once
#include <circle/string.h>

namespace chronik
{
void Runde (void);			// einmal in der Minute aus der Aufgabe von CEinzug
void Json (CString *pZiel);		// für /chronik-stand, das Älteste zuerst
}
