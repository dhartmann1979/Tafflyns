// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Was Hauptbasis und Postweg (Poststelle oder openHop-Plugin) einander sagen (docs/40-post.md, „Postweg als Modul“).
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "tafflyn/meshcore.hpp"

struct cJSON;

namespace tafflyn {

constexpr size_t kPostPaket = 117;                         // Inhalt eines Päckchens: als „TP1:“ und Base64 genau ein MeshCore-Text
constexpr size_t kPostKopf = 10;                           // Briefnummer (8), Teil ab 1, Anzahl
constexpr size_t kFreundeMax = 16;

enum class PostStand : uint8_t { Wartet, Gesendet, Angekommen, Gescheitert, Count };

struct PostNachricht {
  enum class Typ : uint8_t {
    Ab,       // Basis -> Postweg: nr, teil, knoten = an wen, d
    Stand,    // Postweg -> Basis: nr, teil, stand, grund
    Da,       // Postweg -> Basis: lnr, knoten = von wem, d. Höchstens vier ohne Quittung
    Ok,       // Basis -> Postweg: lnr ist sicher gespeichert
    Freunde,  // Basis -> Postweg: wem er zuhören soll, dazu die Uhrzeit. Das openHop-Plugin übergeht sie
    Fremd,    // Postweg -> Basis: lnr, knoten = von wem, name, text. Von einem anderen MeshCore-Nutzer, nur wenn „fremde“ an ist
    Antwort,  // Basis -> Postweg: nr, knoten = an wen, text. Dazu kommt Stand mit teil 1
    Count
  } typ = Typ::Ab;
  std::string nr, grund;
  uint8_t teil = 0;
  PostStand stand = PostStand::Wartet;
  uint32_t lnr = 0, zeit = 0;
  MeshKnoten knoten{};
  std::vector<uint8_t> d;
  std::vector<MeshKnoten> freunde;
  bool fremde = false;                                     // Freunde: auch anderen zuhören und sich im Netz vorstellen
  std::vector<MeshKnoten> bekannte;                        // Freunde: ihnen auch dann, wenn sie sich gerade nicht vorstellen
  std::string name, text;
  bool karte = false;                                      // Freunde: Die Basis nimmt „post_knoten“ für die Karte am Postamt
};

std::string base64(const std::vector<uint8_t>& d);
bool ausBase64(const std::string& s, std::vector<uint8_t>& d);  // streng: volle Vierergruppen, sonst false

// Nur auf dem Gerät (cJSON): eine Zeile des Modul-Protokolls
std::string postZeile(const PostNachricht& m);
bool postLesen(const cJSON* o, PostNachricht& m);
std::string knotenText(const MeshKnoten& k);               // 64 Hex-Zeichen
bool knotenLesen(const char* s, MeshKnoten& k);

}  // namespace tafflyn
