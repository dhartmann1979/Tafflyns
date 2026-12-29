// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Artikel der Wikipedia, die eine Basis für die Tafflyns nachschlägt (docs/33-nachschlagen.md). Für die Basen auf dem ESP32 und für TafflynOS
#pragma once

namespace tafflyn::artikel {

// Von Hand ausgesucht: Ein zufälliger Artikel wäre oft langweilig und manchmal nichts für Kinder
inline constexpr const char* kWissen[] = {"Westliche Honigbiene", "Igel", "Regenbogen", "Mond", "Polarlicht", "Vulkan", "Delfine", "Eichhörnchen", "Leuchtkäfer",
                               "Kolibris", "Faultiere", "Gezeiten", "Blitz", "Kraken", "Pinguine", "Bernstein", "Kompass", "Leuchtturm", "Fahrrad",
                               "Papier", "Schokolade", "Kartoffel", "Ameisen", "Dinosaurier", "Milchstraße", "Saturn (Planet)", "Buchdruck",
                               "Heißluftballon", "Schnee", "Wale", "Schmetterlinge", "Sonnenblume"};
inline constexpr const char* kMusik[] = {"Klavier", "Violine", "Trommel", "Gitarre", "Blockflöte", "Harfe", "Trompete", "Orchester", "Wolfgang Amadeus Mozart",
                              "Ludwig van Beethoven", "Johann Sebastian Bach", "Triangel", "Xylophon", "Saxophon", "Akkordeon", "Ukulele"};
inline constexpr int kJe = 6;
inline constexpr int kArten = 5;  // wie kHobbys
inline constexpr const char* kHobby[kArten][kJe] = {
    {"Stricken", "Häkeln", "Wolle", "Schal", "Merinoschaf", "Spinnrad"},
    {"Malerei", "Aquarell", "Farbkreis", "Pinsel", "Claude Monet", "Vincent van Gogh"},
    {"Modellbau", "Modelleisenbahn", "Flaschenschiff", "Windmühle", "Segelschiff", "Fachwerkhaus"},
    {"Origami", "Perle", "Laterne", "Mosaik", "Scherenschnitt", "Drachen"},
    {"Gesang", "Chor (Musik)", "Kanon (Musik)", "Volkslied", "Wiegenlied", "Jodeln"}};
inline constexpr const char* kTage[] = {"Sonntag", "Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag"};

}  // namespace tafflyn::artikel
