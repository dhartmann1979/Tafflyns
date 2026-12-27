// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Bilder zu Radiosendern: Logo und Webseite aus dem freien Verzeichnis, eine Studio-Webcam von der Webseite des Senders, wenn dort eine zu finden ist.
// Die Basis merkt sich nur Adressen, laden tut sie der Browser
#pragma once
#include <stddef.h>
#include <stdint.h>

class Http;
namespace senderbild {
enum class Art : uint8_t { Keine, Bild, Video, Youtube };
constexpr size_t kLang = 256;
// Eine Adresse, die in eine Seite darf: http(s), keine Sonderzeichen, nicht ins Heimnetz
bool taugt(const char* url);
// Aus dem Verzeichnis: Logo und Webseite zu einer Senderadresse. false = nicht erreichbar, später noch einmal
bool nachschlagen(Http& h, const char* sender, char* p, size_t max, char* logo, char* seite);
// Sucht im Text einer Webseite nach einer Webcam. nurKamera: nur, was „cam“ in der Adresse hat. weiter: Verweis, hinter dem eine stecken könnte
Art finde(const char* html, const char* basis, bool nurKamera, char* kam, char* weiter);
// Beides zusammen: Webseite holen, suchen, einem Verweis folgen. false = nicht erreichbar
bool webcam(Http& h, const char* seite, char* p, size_t max, char* kam, Art* art);
Art art(const char* kam);  // an der Adresse zu erkennen
}  // namespace senderbild
