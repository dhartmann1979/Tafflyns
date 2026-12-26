#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
"""Baut TafflynOS für den Raspberry Pi Zero 2 W und macht daraus ein Abbild für die SD-Karte.
  python3 pi/bauen.py            -> build-pi/TafflynOS-v<Version>.img.xz
Braucht git, make, einen Compiler für AArch64 (g++-aarch64-linux-gnu), mtools und Netz zu GitHub. Siehe LIESMICH.md."""
import lzma, os, pathlib, re, shutil, struct, subprocess, urllib.request
HIER = pathlib.Path(__file__).resolve().parent
BAU = HIER.parent / "build-pi"
CIRCLE = BAU / "circle"
CIRCLE_STAND = "20bc3101116de089a9a6deb6d5d909725cbf26be"
START = "https://raw.githubusercontent.com/raspberrypi/firmware/0641c5bf25d185d5bf25d8dcafd1da6dc8fdbf68/boot/"
FUNK = "https://raw.githubusercontent.com/RPi-Distro/firmware-nonfree/c9d3ae6584ab79d19a4f94ccf701e888f9f87a53/debian/config/brcm80211/"
MB = 1024 * 1024


def los(*b, **k):
    subprocess.run([str(x) for x in b], check=True, **k)


def circle():
    if not (CIRCLE / "Rules.mk").exists():
        los("git", "init", "-q", CIRCLE)
        los("git", "fetch", "-q", "--depth", "1", "https://github.com/rsta2/circle", CIRCLE_STAND, cwd=CIRCLE)
        los("git", "checkout", "-q", "FETCH_HEAD", cwd=CIRCLE)
        los("git", "submodule", "update", "-q", "--init", "--depth", "1", "addon/wlan/hostap", cwd=CIRCLE)
    los("./configure", "-r", "3", "-p", os.environ.get("PREFIX64", "aarch64-linux-gnu-"), "-f", cwd=CIRCLE, stdout=subprocess.DEVNULL)
    for d in "lib lib/net lib/sched lib/usb lib/input lib/fs addon/fatfs addon/SDCard addon/wlan addon/wlan/hostap/wpa_supplicant".split():
        extra = ["-f", "Makefile.circle"] if d.endswith("wpa_supplicant") else []
        los("make", "-s", f"-j{os.cpu_count()}", "-C", CIRCLE / d, *extra, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def hole(url, ziel):
    if ziel.exists():
        return
    ziel.parent.mkdir(parents=True, exist_ok=True)
    with urllib.request.urlopen(url, timeout=60) as r:
        ziel.write_bytes(r.read())


def main():
    version = re.search(r'TAFFLYN_VERSION "([^"]+)"', (HIER / "kernel.h").read_text()).group(1)
    BAU.mkdir(exist_ok=True)
    circle()
    los("make", "-s", "clean", f"CIRCLEHOME={CIRCLE}", cwd=HIER, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    (HIER / "seite.h").unlink(missing_ok=True)
    los("make", "-s", f"CIRCLEHOME={CIRCLE}", cwd=HIER, stdout=subprocess.DEVNULL)
    karte = BAU / "karte"
    shutil.rmtree(karte, ignore_errors=True)
    karte.mkdir()
    lade = BAU / "laden"
    for f in "LICENCE.broadcom bootcode.bin start.elf fixup.dat bcm2710-rpi-zero-2-w.dtb".split():
        hole(START + f, lade / f)
        shutil.copy(lade / f, karte)
    for c in ("43430", "43436", "43436s"):  # je nach Baujahr steckt ein anderer Funkchip im Zero 2 W
        for e in ("bin", "txt", "clm_blob"):
            if (c, e) == ("43436s", "clm_blob"):
                continue
            von = f"cypress/cyfmac43430-sdio.{e}" if c == "43430" and e != "txt" else f"brcm/brcmfmac{c}-sdio.{e}"
            hole(FUNK + von, lade / "firmware" / f"brcmfmac{c}-sdio.{e}")
    shutil.copytree(lade / "firmware", karte / "firmware")
    shutil.copy(HIER / "kernel8.img", karte)
    shutil.copy(HIER / "karte" / "config.txt", karte)
    shutil.copy(HIER / "karte" / "LIESMICH.txt", karte)
    if (HIER / "karte" / "wesen").is_dir():  # die Figuren: eigenes Werk, nicht Teil des Programms, fehlen im öffentlichen Quelltext
        shutil.copytree(HIER / "karte" / "wesen", karte / "wesen")
    (karte / "Lizenzen.txt").write_bytes((HIER / "karte" / "Lizenzen.txt").read_bytes())
    shutil.copy(CIRCLE / "LICENSE", karte / "GPL-3.0.txt")
    bild, teil = BAU / f"TafflynOS-v{version}.img", BAU / "teil.img"
    n = 95 * MB  # eine Partition FAT32 ab 1 MB
    teil.write_bytes(b"")
    os.truncate(teil, n)
    los("mformat", "-i", teil, "-F", "-c", "1", "-H", str(MB // 512), "-v", "TAFFLYNOS", "::")
    for f in sorted(karte.iterdir()):
        los("mcopy", "-s", "-i", teil, f, "::")
    mbr = bytearray(MB)
    mbr[446:462] = struct.pack("<B3sB3sII", 0x80, b"\xfe\xff\xff", 0x0C, b"\xfe\xff\xff", MB // 512, n // 512)
    mbr[510:512] = b"\x55\xaa"
    with open(bild, "wb") as f:
        f.write(mbr)
        f.write(teil.read_bytes())
    teil.unlink()
    with lzma.open(f"{bild}.xz", "wb", preset=9) as f:
        f.write(bild.read_bytes())
    print(f"{bild.name}.xz: {os.path.getsize(f'{bild}.xz') / MB:.1f} MB")


if __name__ == "__main__":
    main()
