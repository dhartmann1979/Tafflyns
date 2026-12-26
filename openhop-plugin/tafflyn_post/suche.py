# Copyright (c) 2026 Daniel (GitHub: dhartmann1979). Alle Rechte vorbehalten. Siehe LICENSE.
"""Findet Tafflyn-Basen im Heimnetz und löst ihre Namen auf, auch wenn das System „.local“ nicht kennt (Docker, LXC)."""
import asyncio
import fcntl
import ipaddress
import os
import re
import socket
import struct

from .basis import PORT, BasisFehler, wer

GLEICHZEITIG = 64
GEDULD = 1.5          # Sekunden je Adresse
NETZ_KLEINST = 24     # größere Netze werden nur rund um die eigene Adresse durchsucht
RUF_PORT = 4283       # hier ruft eine Basis, während sie Module sucht
MDNS = ("224.0.0.251", 5353)
NICHT = re.compile(r"lo$|docker|br-|veth|virbr|tun|tap|wg|tailscale|zt")


def netze():
    """Eigene Heimnetze: Schnittstellen mit privater IPv4-Adresse"""
    gefunden = []
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
        for _, name in socket.if_nameindex():
            if NICHT.match(name):
                continue
            try:
                frage = struct.pack("256s", name.encode()[:15])
                ip = socket.inet_ntoa(fcntl.ioctl(s, 0x8915, frage)[20:24])       # SIOCGIFADDR
                maske = socket.inet_ntoa(fcntl.ioctl(s, 0x891B, frage)[20:24])    # SIOCGIFNETMASK
            except OSError:
                continue
            n = ipaddress.ip_network(f"{ip}/{maske}", strict=False)
            if n.is_private and not n.is_loopback and not n.is_link_local:
                gefunden.append(ipaddress.ip_network(f"{ip}/{max(n.prefixlen, NETZ_KLEINST)}", strict=False))
    return list(dict.fromkeys(gefunden))


def im_container():
    return os.path.exists("/.dockerenv") or os.path.exists("/run/.containerenv")


async def suchen(wo=None, port=PORT):
    """Alle Basen in den Netzen: [{"adresse", "name", "stand", "zahl"}]. zahl: Sie kann mit einer Zahl gekoppelt werden"""
    wache = asyncio.Semaphore(GLEICHZEITIG)

    async def eine(ip):
        async with wache:
            try:
                return {"adresse": ip} | await asyncio.wait_for(wer(ip, port), GEDULD * 2)
            except (OSError, EOFError, asyncio.TimeoutError, BasisFehler):
                return None

    ips = [str(ip) for n in (netze() if wo is None else wo) for ip in n.hosts()]
    return [b for b in await asyncio.gather(*map(eine, ips)) if b]


def _frage(name):
    f = b"\0\0\0\0\0\1\0\0\0\0\0\0"
    for teil in name.rstrip(".").encode().split(b"."):
        f += bytes([len(teil)]) + teil
    return f + b"\0\0\1\0\1"


def _antwort(d, name):
    """Sucht die IPv4-Adresse zu einem Namen in einer DNS-Antwort"""
    def lies(i):
        teile, ende = [], None
        for _ in range(64):
            n = d[i]
            if n >= 0xC0:
                ende = ende or i + 2
                i = (n & 0x3F) << 8 | d[i + 1]
            elif n == 0:
                return b".".join(teile).lower(), ende or i + 1
            else:
                teile.append(d[i + 1:i + 1 + n])
                i += n + 1
        raise ValueError
    try:
        fragen, antworten = struct.unpack_from(">HH", d, 4)
        i = 12
        for _ in range(fragen):
            i = lies(i)[1] + 4
        for _ in range(antworten):
            n, i = lies(i)
            art, _, _, laenge = struct.unpack_from(">HHIH", d, i)
            i += 10
            if art == 1 and laenge == 4 and n == name.lower().encode():
                return socket.inet_ntoa(d[i:i + 4])
            i += laenge
    except (IndexError, ValueError, OSError, struct.error):
        pass
    return None


async def mdns(name, sekunden=2):
    """Fragt selbst im Heimnetz nach „….local“. None = niemand heißt so"""
    schleife = asyncio.get_running_loop()
    gefunden = schleife.create_future()

    class Ohr(asyncio.DatagramProtocol):
        def datagram_received(self, d, von):
            ip = _antwort(d, name)
            if ip and not gefunden.done():
                gefunden.set_result(ip)

    try:
        leitung, _ = await schleife.create_datagram_endpoint(Ohr, local_addr=("0.0.0.0", 0))
    except OSError:
        return None
    try:
        for _ in range(2):
            leitung.sendto(_frage(name), MDNS)
            try:
                return await asyncio.wait_for(asyncio.shield(gefunden), sekunden / 2)
            except asyncio.TimeoutError:
                pass
        return None
    except OSError:
        return None
    finally:
        leitung.close()


async def adresse(host):
    """Name oder IP -> IPv4-Adresse, None = unbekannt"""
    try:
        a = await asyncio.wait_for(asyncio.get_running_loop().getaddrinfo(host, None, family=socket.AF_INET), 4)
        return a[0][4][0]
    except (OSError, UnicodeError, asyncio.TimeoutError, IndexError):
        return await mdns(host) if host.lower().endswith(".local") else None


async def auf_rufe_hoeren(bei_ruf, port=RUF_PORT):
    """Meldet die Adresse jeder Basis, die gerade Module sucht. Ist der Port belegt, geht nur die Suche von hier aus"""
    class Ohr(asyncio.DatagramProtocol):
        def datagram_received(self, d, von):
            if d.strip() == b"ALFS1":
                bei_ruf(von[0])
    try:
        return (await asyncio.get_running_loop().create_datagram_endpoint(Ohr, local_addr=("0.0.0.0", port)))[0]
    except OSError:
        return None
