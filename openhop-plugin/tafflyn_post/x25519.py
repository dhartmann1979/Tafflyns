# Copyright (c) 2026 Daniel (GitHub: dhartmann1979). Alle Rechte vorbehalten. Siehe LICENSE.
"""Schlüsseltausch X25519 (RFC 7748) ohne weitere Pakete. Nur fürs Koppeln: Jeder Schlüssel wird einmal benutzt."""
P = 2 ** 255 - 19


def x25519(skalar, punkt=(9).to_bytes(32, "little")):
    k = int.from_bytes(skalar, "little") & ~7 & ~(1 << 255) | 1 << 254
    u = int.from_bytes(punkt, "little") & (1 << 255) - 1
    x2, z2, x3, z3, tausch = 1, 0, u, 1, 0
    for t in range(254, -1, -1):
        bit = k >> t & 1
        if tausch ^ bit:
            x2, x3, z2, z3 = x3, x2, z3, z2
        tausch = bit
        a, b, c, d = x2 + z2, x2 - z2, x3 + z3, x3 - z3
        aa, bb, da, cb = a * a % P, b * b % P, d * a % P, c * b % P
        e = aa - bb
        x3, z3 = (da + cb) ** 2 % P, u * (da - cb) ** 2 % P
        x2, z2 = aa * bb % P, e * (aa + 121665 * e) % P
    if tausch:
        x2, z2 = x3, z3
    return (x2 * pow(z2, P - 2, P) % P).to_bytes(32, "little")
