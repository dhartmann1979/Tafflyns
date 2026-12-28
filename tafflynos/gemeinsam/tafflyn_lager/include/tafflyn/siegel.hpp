// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Verschlüsseln mit Echtheitsprüfung (AES-256-GCM) und Schlüssel als Code zum Abschreiben.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace tafflyn {

using Siegelschluessel = std::array<uint8_t, 32>;
using Siegelnonce = std::array<uint8_t, 12>;
constexpr size_t kSiegel = 16;  // so viel länger wird der Text

// Dieselbe Nonce darf mit demselben Schlüssel nie für zwei verschiedene Texte dienen. `dazu` wird mitgeschützt, aber nicht
// verschlüsselt. Leer = Fehler (öffnen: verändert oder falscher Schlüssel)
std::vector<uint8_t> versiegle(const Siegelschluessel& k, const Siegelnonce& nonce, const std::vector<uint8_t>& dazu, const uint8_t* klar, size_t n);
bool oeffne(const Siegelschluessel& k, const Siegelnonce& nonce, const std::vector<uint8_t>& dazu, const uint8_t* d, size_t n, std::vector<uint8_t>& klar);

// „TL1-ABCD-EFGH-…“: Base32 samt Prüfsumme. Beim Lesen sind Striche, Leerzeichen und Kleinschreibung egal
std::string codeAus(const char* art, const std::vector<uint8_t>& d);
std::string codeText(const char* art, const std::vector<uint8_t>& d);  // dasselbe ohne Prüfsumme
bool codeLesen(const char* art, const std::string& code, std::vector<uint8_t>& d);

}  // namespace tafflyn
