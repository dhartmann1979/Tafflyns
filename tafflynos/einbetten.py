#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
"""Legt eine Seite gepackt in den Kernel, ruft das Makefile auf: einbetten.py <Name> <Ziel.h> <Dateien...>, gebraucht von web.cpp (TSeite).
{{Datei}} allein in einer Zeile wird durch die Datei ersetzt. {MARKE} fällt weg, nur ihre Stelle bleibt vermerkt: Gebraucht wird sie allein beim Einrichten"""
import pathlib, re, sys, zlib
name, ziel, *dateien = sys.argv[1:]
t = b"".join(pathlib.Path(d).read_bytes() for d in dateien)
t = re.sub(rb"^\{\{([a-z.]+)\}\}\n", lambda m: pathlib.Path(m[1].decode()).read_bytes(), t, flags=re.M)
teile = t.split(b"{MARKE}")
if len(teile) > 2:
    sys.exit(f"{dateien[0]}: {{MARKE}} steht mehr als einmal darin")
t = b"".join(teile)
p = zlib.compressobj(9, zlib.DEFLATED, -15, 9)
z = p.compress(t) + p.flush()
zeilen = "\n".join("\t" + "".join(f"{b}," for b in z[i:i + 64]) for i in range(0, len(z), 64))
pathlib.Path(ziel).write_text(f"static const u8 {name}Gepackt[] = {{\n{zeilen}\n}};\n"
                              f"static const TSeite {name} = {{{name}Gepackt, {len(z)}, {len(t)}, {len(teile[0]) if len(teile) > 1 else -1}, 0x{zlib.crc32(t):08x}u}};\n")
