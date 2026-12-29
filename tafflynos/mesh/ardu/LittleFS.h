// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#pragma once
#include "FS.h"
struct Speicher : fs::FS { bool begin(bool = false) { return true; } bool format() { return false; } };  // die Karte löscht hier niemand
extern Speicher LittleFS;
