// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Wohin Briefe gehen und wie groß sie höchstens sind (docs/40-post.md). Ohne alles andere, denn TafflynOS nimmt es auch
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace tafflyn {

constexpr size_t kFernFreunde = 5, kFernText = 300, kFernBeilage = 96;  // Brief eines Tafflyns: so viele Empfänger zur Wahl, Byte

// Ein Tafflyn in einem befreundeten Haushalt. Die Basis nennt sie, sobald sie ein Postamt hat
struct Ferner { uint32_t id = 0; std::string name; };

// Wohin man einem Haushalt schreibt: Schlüssel seiner Basis (32) und Knoten ihrer Poststelle im MeshCore-Netz (32). Nichts
// davon ist geheim. Tafflyns tauschen sie bei einem Besuch aus
using Postadresse = std::array<uint8_t, 64>;
struct Adresse {
  uint32_t id = 0;                                         // von diesem Tafflyn
  std::string name;
  Postadresse d{};
  uint32_t nr() const;                                     // nie 0
};

}  // namespace tafflyn
