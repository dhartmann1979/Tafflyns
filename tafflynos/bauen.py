#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
"""Baut TafflynOS für Raspberry Pi Zero W, Zero 2 W, 3, 4 und 5 und macht daraus ein Abbild für die SD-Karte, das auf allen startet.
  python3 pi/bauen.py                 -> build-pi/TafflynOS-v<Version>.img.xz
  python3 pi/bauen.py --ohne-wesen    ohne die Figuren, zum Veröffentlichen
Braucht git, make, patch, Compiler für AArch64 (g++-aarch64-linux-gnu) und für den Zero W (gcc-arm-none-eabi, libstdc++-arm-none-eabi-newlib), mtools und Netz zu GitHub. Siehe LIESMICH.md."""
import hashlib, io, lzma, os, pathlib, re, shutil, struct, subprocess, sys, tarfile, time, urllib.request
HIER = pathlib.Path(__file__).resolve().parent
BAU = HIER.parent / "build-pi"
# Circle und unser Programm werden je Modell eigens übersetzt. Der Pi sucht sich in config.txt den passenden Kernel aus
MODELLE = {"1": "kernel.img", "3": "kernel8.img", "4": "kernel8-rpi4.img", "5": "kernel_2712.img"}  # 1: Zero W (32 Bit), 3: auch Zero 2 W
CIRCLE = {m: BAU / f"circle{'' if m == '3' else f'-rpi{m}'}" for m in MODELLE}
CIRCLE_STAND = "20bc3101116de089a9a6deb6d5d909725cbf26be"
START = "https://raw.githubusercontent.com/raspberrypi/firmware/0641c5bf25d185d5bf25d8dcafd1da6dc8fdbf68/boot/"
BLAU = "https://raw.githubusercontent.com/RPi-Distro/bluez-firmware/924fde7d1f0613d796e4512ac44ac33e4b91c4e3/"
FUNK = "https://raw.githubusercontent.com/RPi-Distro/firmware-nonfree/c9d3ae6584ab79d19a4f94ccf701e888f9f87a53/debian/config/brcm80211/"
MB = 1024 * 1024
VORSATZ = {m: os.environ.get("PREFIX", "arm-none-eabi-") if m == "1" else os.environ.get("PREFIX64", "aarch64-linux-gnu-") for m in MODELLE}


def los(*b, **k):
    subprocess.run([str(x) for x in b], check=True, **k)


def circle(modell):
    c = CIRCLE[modell]
    if not (c / "Rules.mk").exists():
        los("git", "init", "-q", c)
        los("git", "fetch", "-q", "--depth", "1", "https://github.com/rsta2/circle", CIRCLE_STAND, cwd=c)
        los("git", "checkout", "-q", "FETCH_HEAD", cwd=c)
        los("git", "submodule", "update", "-q", "--init", "--depth", "1", "addon/wlan/hostap", cwd=c)
    if hashlib.sha256((HIER / "circle.patch").read_bytes()).hexdigest() != (c / "patch.txt").read_text() if (c / "patch.txt").exists() else True:
        los("git", "checkout", "-q", "--", *sorted(set(re.findall(r"^--- a/(\S+)", (HIER / "circle.patch").read_text(), re.M))), cwd=c)
        los("patch", "-s", "-p1", "-i", HIER / "circle.patch", cwd=c)
        (c / "patch.txt").write_text(hashlib.sha256((HIER / "circle.patch").read_bytes()).hexdigest())
    los("./configure", "-r", modell, "-p", VORSATZ[modell], "-f", cwd=c, stdout=subprocess.DEVNULL)
    with open(c / "Config.mk", "a") as f:  # was niemand aufruft, bleibt draußen
        f.write("GC_SECTIONS = 1\n")
    for d in "lib lib/net lib/sched lib/usb lib/input lib/sound lib/fs addon/fatfs addon/SDCard addon/wlan addon/wlan/hostap/wpa_supplicant".split():
        extra = ["-f", "Makefile.circle"] if d.endswith("wpa_supplicant") else []
        los("make", "-s", f"-j{os.environ.get('KERNE', os.cpu_count())}", "-C", c / d, *extra, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def kernel(modell):
    c = f"CIRCLEHOME={CIRCLE[modell]}"
    los("make", "-s", "clean", c, cwd=HIER, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    for f in "seite funkland sprachseite modulseite monitorseite systemseite weltseite musikseite kinoseite stammbaumseite tafflynsseite badgeseite updateseite neuesseite postseite anmelden funkkarte matrixuhr ansichtenseite".split():
        (HIER / f"{f}.h").unlink(missing_ok=True)
    los("make", "-s", f"-j{os.environ.get('KERNE', os.cpu_count())}", c, cwd=HIER, stdout=subprocess.DEVNULL)
    # Circle hält für das Programm 8 MB frei (circle.patch) und merkt nicht, wenn es größer wird
    symbole = subprocess.run([VORSATZ[modell] + "nm", HIER / MODELLE[modell].replace(".img", ".elf")], check=True, capture_output=True, text=True).stdout
    ende = int(re.search(r"^([0-9a-f]+) \w _end$", symbole, re.M)[1], 16) - (0x8000 if modell == "1" else 0x80000)
    if ende > 8 * MB:
        raise SystemExit(f"{MODELLE[modell]} belegt {ende} Bytes, mehr als die 8 MB von Circle (KERNEL_MAX_SIZE)")
    shutil.copy(HIER / MODELLE[modell], BAU)
    print(f"{MODELLE[modell]}: {ende / MB:.2f} von 8 MB")


def quelltexte(nur=None):
    """Was TafflynMesh braucht, jeweils ein fester Stand"""
    for ordner, repo, stand in (("MeshCore", "meshcore-dev/MeshCore", "a2921870ce519bc05db29e1a8aa6d717ba19624c"),
                                ("arduinolibs", "rweather/arduinolibs", "37a76b8f7516568e1c575b6dc9268da1ccaac6b6"),
                                ("bearssl", "earlephilhower/bearssl-esp8266", "5b7f3d5b6915324b584da0769c2ca72d896344ee")):
        z = BAU / ordner
        if not z.exists() and (nur is None or ordner in nur):
            los("git", "init", "-q", z)
            los("git", "fetch", "-q", "--depth", "1", f"https://github.com/{repo}", stand, cwd=z)
            los("git", "checkout", "-q", "FETCH_HEAD", cwd=z)


def sqlite():
    """SQLite als eine Datei. sqlite.org liefert sie nur gezippt und nicht für immer unter derselben Adresse, npm schon"""
    z = BAU / "sqlite"
    if (z / "sqlite3.c").exists():
        return
    with urllib.request.urlopen("https://registry.npmjs.org/better-sqlite3/-/better-sqlite3-13.2.0.tgz", timeout=120) as r:
        paket = tarfile.open(fileobj=io.BytesIO(r.read()))
    texte = {n: paket.extractfile(f"package/deps/sqlite3/{n}").read() for n in ("sqlite3.h", "sqlite3.c")}
    for n, soll in (("sqlite3.h", "d6c84557261893439b341d2e6c35187ae3ea24fbfd843ad94616f72d89242b8c"), ("sqlite3.c", "75a4760a7b9727a4c4c877aec92eacf39e52a8f2921ce00bd33be6d3a8e8e254")):
        if hashlib.sha256(texte[n]).hexdigest() != soll:
            raise SystemExit(f"{n}: Prüfsumme stimmt nicht")
        z.mkdir(exist_ok=True)
        (z / n).write_bytes(texte[n])


SUMMEN = dict(reversed(z.split()) for z in (HIER / "karte" / "pruefsummen.txt").read_text().splitlines() if not z.startswith("#"))


def hole(url, ziel):
    if not ziel.exists():
        ziel.parent.mkdir(parents=True, exist_ok=True)
        for pause in (5, 15, 45, 0):  # ein kurzer Aussetzer des Servers soll nicht den ganzen Bau kosten
            try:
                with urllib.request.urlopen(url, timeout=60) as r:
                    ziel.write_bytes(r.read())
                break
            except OSError:
                if not pause:
                    raise
                time.sleep(pause)
    if hashlib.sha256(ziel.read_bytes()).hexdigest() != SUMMEN[ziel.relative_to(BAU / "laden").as_posix()]:
        ziel.unlink()
        raise SystemExit(f"{ziel.name}: Prüfsumme stimmt nicht, gelöscht")


def funk_lizenz(ziel):
    """Die beiden Lizenztexte der Funk-Firmware stehen in einer langen Liste für alle Hersteller"""
    alles = ziel.read_text()
    texte = [re.search(rf"^License: {n}\n((?:[ \t].*\n)+)", alles, re.M)[0] for n in ("binary-redist-Cypress", "Synaptics")]
    return "brcmfmac43430*, brcmfmac43455*: Cypress. brcmfmac43436*, brcmfmac43456*: Synaptics\n\n" + "\n".join(texte)


def blau_lizenz(ziel):
    return "BCM43430*.hcd, BCM4345*.hcd: Cypress\n\n" + re.search(r"^License: CYPRESS[^\n]*\n((?:[ \t].*\n)+)", ziel.read_text(), re.M)[0]


def config_pruefen():
    """Beim Update tauscht TafflynOS darin kernel….img gegen kernel….neu, in einem einzigen Block der SD-Karte (aktualisieren.cpp)"""
    t = (HIER / "karte" / "config.txt").read_text()
    if len(t.encode()) > 512 or any(f"\nkernel={k}\n" not in t for k in MODELLE.values()):
        raise SystemExit("karte/config.txt passt nicht mehr zum Update")


def version():
    return re.search(r'TAFFLYN_VERSION "([^"]+)"', (HIER / "kernel.h").read_text()).group(1)


def vorbereiten():
    if shutil.which("node"):
        los("node", HIER / "seiten.js")
    BAU.mkdir(exist_ok=True)
    quelltexte()
    sqlite()


def main():
    config_pruefen()
    vorbereiten()
    for m in MODELLE:
        circle(m)
        kernel(m)
    karte = BAU / "karte"
    shutil.rmtree(karte, ignore_errors=True)
    karte.mkdir()
    lade = BAU / "laden"
    for f in """LICENCE.broadcom COPYING.linux bootcode.bin start.elf fixup.dat start4.elf fixup4.dat bcm2708-rpi-zero-w.dtb bcm2710-rpi-zero-2-w.dtb bcm2711-rpi-4-b.dtb
                bcm2712-rpi-5-b.dtb bcm2712d0-rpi-5-b.dtb overlays/bcm2712d0.dtbo""".split():
        hole(START + f, lade / f)
        (karte / f).parent.mkdir(exist_ok=True)
        shutil.copy(lade / f, karte / f)
    # Funkchips: 43430 im Zero W, 3B und Zero 2 W, beim letzten je nach Baujahr auch 43436 und 43436s; 43455 im 3B+, 3A+, 4 und 5; 43456 in manchen 4
    (karte / "firmware").mkdir()
    for c in ("43430", "43436", "43436s", "43455", "43456"):
        for e in ("bin", "txt", "clm_blob"):
            if (c, e) == ("43436s", "clm_blob"):
                continue
            von = f"brcm/brcmfmac{c}-sdio.{e}"
            if c in ("43430", "43455") and e != "txt":
                von = f"cypress/cyfmac{c}-sdio{'-minimal' if (c, e) == ('43455', 'bin') else ''}.{e}"
            f = lade / "firmware" / f"brcmfmac{c}-sdio.{e}"
            hole(FUNK + von, f)
            shutil.copy(f, karte / "firmware")
            if c == "43455":  # derselbe Inhalt, am Pi 5 fragt Circle nach diesem Namen
                shutil.copy(f, karte / "firmware" / f"brcmfmac{c}-sdio.raspberrypi,5-model-b.{e}")
    # Bluetooth im selben Chip (bluetoothchip.cpp). Ältere Karten holen sich das selbst (aktualisieren.cpp)
    for c in ("BCM43430A1", "SYN43430A1", "BCM43430B0", "BCM4345C0", "BCM4345C5"):
        f = lade / "firmware" / f"{c}.hcd"
        hole(BLAU + f"debian/firmware/{'synaptics' if c[0] == 'S' else 'broadcom'}/{f.name}", f)
        shutil.copy(f, karte / "firmware")
    hole(BLAU + "debian/firmware/synaptics/LICENSE.synaptics", lade / "LICENSE.synaptics")
    shutil.copy(lade / "LICENSE.synaptics", karte / "firmware" / "LIZENZ-Synaptics.txt")  # zu SYN43430A1.hcd
    hole(BLAU + "debian/copyright", lade / "copyright-bluetooth")
    hole(FUNK.split("debian/")[0] + "debian/copyright", lade / "copyright")
    (karte / "firmware" / "LIZENZ.txt").write_text(funk_lizenz(lade / "copyright") + "\n" + blau_lizenz(lade / "copyright-bluetooth"))
    for f in MODELLE.values():
        shutil.copy(BAU / f, karte)
    shutil.copy(HIER / "karte" / "config.txt", karte)
    shutil.copy(HIER / "karte" / "LIESMICH.txt", karte)
    beilagen(karte)
    (karte / "Lizenzen.txt").write_bytes((HIER / "karte" / "Lizenzen.txt").read_bytes())
    abbild(karte, f"TafflynOS-v{version()}")


def beilagen(karte):
    """Was auf jeder Karte liegt, gleich für welchen Rechner"""
    if (HIER / "karte" / "wesen").is_dir() and "--ohne-wesen" not in sys.argv:  # die Figuren: eigenes Werk, nicht Teil des Programms, fehlen im öffentlichen Quelltext
        shutil.copytree(HIER / "karte" / "wesen", karte / "wesen")
    if (HIER / "karte" / "welt" / "welt.html").exists():  # Tafflyns Welt, eigenes Recht (LIZENZ.txt daneben)
        (karte / "wesen").mkdir(exist_ok=True)
        for n in ("welt.html", "himmel.js", "figuren.wasm", "kapsel.js"):
            shutil.copy(HIER / "karte" / "welt" / n, karte / "wesen")
        for n in ("lernen.js", "lernen.css", "lernen.wasm"):  # die Seite „Tafflyns“
            shutil.copy(HIER / "karte" / "lernen" / n, karte / "wesen")
        shutil.copy(HIER / "karte" / "lernen" / "LIZENZ.txt", karte / "wesen" / "LIZENZ-lernen.txt")
        shutil.copy(HIER / "karte" / "welt" / "LIZENZ.txt", karte / "wesen")
    shutil.copy(CIRCLE["3"] / "LICENSE", karte / "GPL-3.0.txt")


def abbild(karte, name, starter=b""):
    """Aus einem Ordner die ganze SD-Karte. starter: Startprogramm ab 8 KB, das brauchen nur die Chips von Allwinner"""
    if len(starter) > MB - 8192:
        raise SystemExit(f"{name}: Das Startprogramm ist zu groß")
    bild, teil = BAU / f"{name}.img", BAU / "teil.img"
    n = 95 * MB  # eine Partition FAT32 ab 1 MB
    teil.write_bytes(b"")
    os.truncate(teil, n)
    los("mformat", "-i", teil, "-F", "-c", "1", "-H", str(MB // 512), "-v", "TAFFLYNOS", "::")
    for f in sorted(karte.iterdir()):
        los("mcopy", "-s", "-i", teil, f, "::")
    mbr = bytearray(MB)
    mbr[446:462] = struct.pack("<B3sB3sII", 0x80, b"\xfe\xff\xff", 0x0C, b"\xfe\xff\xff", MB // 512, n // 512)
    mbr[510:512] = b"\x55\xaa"
    mbr[8192:8192 + len(starter)] = starter
    with open(bild, "wb") as f:
        f.write(mbr)
        f.write(teil.read_bytes())
    teil.unlink()
    with lzma.open(f"{bild}.xz", "wb", preset=9) as f:
        f.write(bild.read_bytes())
    print(f"{bild.name}.xz: {os.path.getsize(f'{bild}.xz') / MB:.1f} MB")


if __name__ == "__main__":
    main()
