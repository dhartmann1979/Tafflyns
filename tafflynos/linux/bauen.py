#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
"""TafflynOS für Banana Pi M2 Zero und Orange Pi Zero 2. Auf beiden (Allwinner H3 und H616) läuft es allein wie auf dem Raspberry Pi, mit den
Treibern aus ../h3. Zum Ausweichen gibt es bananapi-linux und orangepi-linux, dort ist es das einzige Programm auf einem kleinen Linux-Kern. Ein Abbild je Rechner:
  python3 pi/linux/bauen.py [bananapi-m2-zero] [orangepi-zero2]   -> build-pi/TafflynOS-<Name>-v<Version>.img.xz und <rechner>.img fürs Update
  python3 pi/linux/bauen.py --ohne-wesen ...                       ohne die Figuren, zum Veröffentlichen
Der Unterbau (Kern, U-Boot, wpa_supplicant) ändert sich selten und bleibt in build-pi/linux/fertig liegen. Braucht dazu: g++-arm-linux-gnueabihf,
g++-aarch64-linux-gnu, gcc-arm-none-eabi, libstdc++-arm-none-eabi-newlib, bc bison flex libssl-dev libgnutls28-dev swig python3-dev python3-setuptools device-tree-compiler u-boot-tools autoconf
automake libtool pkg-config xz-utils mtools."""
import hashlib, io, lzma, os, pathlib, re, shutil, struct, subprocess, sys
HIER = pathlib.Path(__file__).resolve().parent
PI = HIER.parent
sys.path.insert(0, str(PI))
import bauen as pi  # noqa: E402  Quelltexte, Prüfsummen und das Abbild sind dieselben wie beim Raspberry Pi
BAU = pi.BAU / "linux"
MB = 1 << 20
# TAFFLYN_UNTERBAU=eigen: ohne Circle, mit ../unterbau. Bisher nur für die nativen Fassungen und mit Netzwerkkabel oder dem Funkchip des Orange Pi
EIGEN = ["EIGEN=1"] if os.environ.get("TAFFLYN_UNTERBAU") == "eigen" else []
KERNE = os.environ.get("KERNE", str(os.cpu_count()))
QUELLEN = {  # fester Stand, steht auch in Lizenzen.txt
    "linux": ("gregkh/linux", "720e8bcaa674dfa40b989207d6cdb44b3aaa8db6", "Linux 6.12.99, GPL-2.0"),
    "uboot": ("u-boot/u-boot", "ece349ade2973e220f524ce59e59711cc919263f", "U-Boot 2026.07, GPL-2.0+"),
    "tfa": ("ARM-software/arm-trusted-firmware", "4ec2948fe3f65dba2f19e691e702f7de2949179c", "Trusted Firmware-A 2.12.0, BSD-3-Clause"),
    "libnl": ("thom311/libnl", "655a638d4e1f74be9256a3108ae2abb84827a9ce", "libnl, LGPL-2.1"),
    "hostap": ("rsta2/hostap", "966cab4a3bc958e7ff304a46d91a6172a1bfecaf", "wpa_supplicant 2.11, BSD-3-Clause"),
}
FUNK = "https://raw.githubusercontent.com/endlessm/linux-firmware/15fadb6da305801f74233d07602d174e58c4a611/brcm/"
UWE = "https://raw.githubusercontent.com/armbian/firmware/0fd4fb898218bca0624868aedefa4c1ed87570d3/uwe5622/"
RECHNER = {
    "bananapi-m2-zero": dict(name="BananaPi-M2-Zero", arch="arm", vor="arm-linux-gnueabihf", uboot="bananapi_m2_zero", ab=0x42000000, wlan=False, nativ="H3"),
    "bananapi-linux": dict(name="BananaPi-M2-Zero-Linux", als="bananapi-m2-zero", arch="arm", vor="arm-linux-gnueabihf", kern="zImage", dtb="allwinner/sun8i-h2-plus-bananapi-m2-zero", uboot="bananapi_m2_zero", ab=0x42000000, wlan=True),
    "orangepi-zero2": dict(name="OrangePi-Zero-2", arch="arm64", vor="aarch64-linux-gnu", kern="Image", dtb="allwinner/sun50i-h616-orangepi-zero2", uboot="orangepi_zero2", ab=0x42000000, wlan=False, nativ="H616"),
    "orangepi-linux": dict(name="OrangePi-Zero-2-Linux", als="orangepi-zero2", arch="arm64", vor="aarch64-linux-gnu", kern="Image", dtb="allwinner/sun50i-h616-orangepi-zero2", uboot="orangepi_zero2", ab=0x40200000, wlan=False),
    # nur zum Ausprobieren in QEMU (-M orangepi-pc), kommt nie ins Release. Beide melden sich als Banana Pi
    "nativ-h3": dict(name="Nativ-H3", arch="arm", vor="arm-linux-gnueabihf", uboot="orangepi_pc", ab=0x42000000, wlan=False, nativ="H3", als="bananapi-m2-zero"),
    "probe-h3": dict(name="Probe-H3", arch="arm", vor="arm-linux-gnueabihf", kern="zImage", dtb="allwinner/sun8i-h3-orangepi-pc", uboot="orangepi_pc", ab=0x42000000, wlan=True, als="bananapi-m2-zero", dazu="CONFIG_MAC80211=y\nCONFIG_MAC80211_HWSIM=y\nCONFIG_CRYPTO_CCM=y\nCONFIG_CRYPTO_GCM=y\nCONFIG_CRYPTO_CMAC=y\n"),
}


def los(*b, still=True, **k):
    r = subprocess.run([str(x) for x in b], stdout=subprocess.PIPE if still else None, stderr=subprocess.STDOUT if still else None, **k)
    if r.returncode:
        sys.exit((r.stdout or b"").decode(errors="replace")[-4000:] + f"\nGescheitert: {' '.join(map(str, b))[:300]}")


def quelle(n):
    repo, stand, _ = QUELLEN[n]
    z = BAU / "quellen" / n
    if not (z / ".git").exists():
        los("git", "init", "-q", z)
        los("git", "fetch", "-q", "--depth", "1", f"https://github.com/{repo}", stand, cwd=z)
        los("git", "checkout", "-q", "FETCH_HEAD", cwd=z)
    return z


def fertig(name, *zutaten):
    """Ordner für ein fertiges Teil. Ändert sich eine Zutat, ist es ein neuer"""
    h = hashlib.sha256()
    for x in zutaten:
        h.update(x.read_bytes() if isinstance(x, pathlib.Path) else str(x).encode())
    z = BAU / "fertig" / f"{name}-{h.hexdigest()[:12]}"
    return z, (z / "fertig").exists()


def abschliessen(z):
    (z / "fertig").write_text("ja\n")
    return z


def kern(r):
    f = HIER / "kern.config"
    dtbs = [f"{x['dtb']}.dtb" for x in RECHNER.values() if x["arch"] == r["arch"] and "dtb" in x]
    art = r["arch"] + ("-probe" if "dazu" in r else "")
    z, da = fertig(f"kern-{art}", f, QUELLEN["linux"][1], r.get("dazu", ""), *dtbs)
    if da:
        return z
    q, bau = quelle("linux"), BAU / "bau" / f"kern-{art}"
    bau.mkdir(parents=True, exist_ok=True)
    (bau / "tafflynos.config").write_text(f.read_text() + r.get("dazu", ""))
    make = ["make", "-s", f"-j{KERNE}", f"ARCH={r['arch']}", f"CROSS_COMPILE={r['vor']}-", f"O={bau}", "KBUILD_BUILD_USER=tafflynos", "KBUILD_BUILD_HOST=bau"]
    los(*make, f"KCONFIG_ALLCONFIG={bau}/tafflynos.config", "allnoconfig", cwd=q)
    los(*make, r["kern"], *dtbs, cwd=q)
    z.mkdir(parents=True, exist_ok=True)
    shutil.copy(bau / "arch" / r["arch"] / "boot" / r["kern"], z)
    for d in dtbs:
        shutil.copy(bau / "arch" / r["arch"] / "boot/dts" / d, z)
    shutil.copy(bau / ".config", z / "config")
    shutil.copy(q / "COPYING", z)
    return abschliessen(z)


def uboot(r):
    einst = [HIER / "uboot.config"] + ([HIER / "uboot-arm64.config"] if r["arch"] == "arm64" else [])
    z, da = fertig(f"uboot-{r['uboot']}", *einst, QUELLEN["uboot"][1], QUELLEN["tfa"][1], "karte steckt")
    if da:
        return z
    q, bau = quelle("uboot"), BAU / "bau" / f"uboot-{r['uboot']}"
    umwelt = dict(os.environ)
    if r["arch"] == "arm64":
        t = quelle("tfa")
        los("make", f"-j{KERNE}", f"CROSS_COMPILE={r['vor']}-", "PLAT=sun50i_h616", "DEBUG=0", "bl31", cwd=t)
        umwelt |= {"BL31": str(t / "build/sun50i_h616/release/bl31.bin"), "SCP": "/dev/null"}
    bau.mkdir(parents=True, exist_ok=True)
    make = ["make", "-s", f"-j{KERNE}", f"CROSS_COMPILE={r['vor']}-", f"O={bau}"]
    if r["uboot"] == "bananapi_m2_zero":
        # Ob eine Karte steckt, meldet diese Platine je nach Baujahr genau umgekehrt. Er startet aber von ihr, also steckt sie
        (q / "arch/arm/dts/sun8i-h2-plus-bananapi-m2-zero-u-boot.dtsi").write_text('#include "sunxi-u-boot.dtsi"\n&mmc0 { /delete-property/ cd-gpios; broken-cd; };\n')
    los(*make, f"{r['uboot']}_defconfig", cwd=q)
    los(q / "scripts/kconfig/merge_config.sh", "-m", "-O", bau, bau / ".config", *einst, cwd=q)
    los(*make, "olddefconfig", cwd=q)
    los(*make, cwd=q, env=umwelt)
    z.mkdir(parents=True, exist_ok=True)
    shutil.copy(bau / "u-boot-sunxi-with-spl.bin", z)
    shutil.copy(bau / "u-boot.dtb", z)
    return abschliessen(z)


def wpa(r):
    z, da = fertig(f"wpa-{r['arch']}", HIER / "wpa.config", QUELLEN["libnl"][1], QUELLEN["hostap"][1])
    if da:
        return z
    q, nl, aus = quelle("libnl"), BAU / "bau" / f"libnl-{r['arch']}", BAU / "bau" / f"libnl-{r['arch']}" / "aus"
    if not (q / "configure").exists():
        los("./autogen.sh", cwd=q)
    nl.mkdir(parents=True, exist_ok=True)
    los(q / "configure", f"--host={r['vor']}", f"--prefix={aus}", "--enable-static", "--disable-shared", "--disable-cli", "--disable-pthreads", "CFLAGS=-Os -ffunction-sections", cwd=nl)
    los("make", f"-j{KERNE}", "install", cwd=nl)
    h = BAU / "bau" / f"hostap-{r['arch']}"
    shutil.rmtree(h, ignore_errors=True)
    shutil.copytree(quelle("hostap"), h, ignore=shutil.ignore_patterns(".git"))
    shutil.copy(HIER / "wpa.config", h / "wpa_supplicant/.config")
    umwelt = dict(os.environ, PKG_CONFIG_LIBDIR=f"{aus}/lib/pkgconfig", CFLAGS=f"-Os -ffunction-sections -fdata-sections -MMD -I{aus}/include/libnl3", LDFLAGS=f"-static -Wl,--gc-sections -L{aus}/lib")
    los("make", f"-j{KERNE}", f"CC={r['vor']}-gcc", "wpa_supplicant", cwd=h / "wpa_supplicant", env=umwelt)
    z.mkdir(parents=True, exist_ok=True)
    los(f"{r['vor']}-strip", "-o", z / "wpa_supplicant", h / "wpa_supplicant/wpa_supplicant")
    return abschliessen(z)


def programm(r):
    """TafflynOS selbst, in einem eigenen Ordner: Die Teile für den Raspberry Pi heißen genauso"""
    nativ = r.get("nativ")
    if EIGEN and nativ:
        los(sys.executable, PI / "unterbau/holen.py", pi.BAU)
    elif nativ == "H3":
        funkbibliothek()
    bau = BAU / "bau" / f"tafflynos-{nativ or r['arch']}{'-eigen' if EIGEN else ''}"
    (bau / "pi").mkdir(parents=True, exist_ok=True)
    los("rsync", "-a", "--delete", "--exclude=o", "--exclude=*.o", "--exclude=*.d", f"{PI}/", f"{bau}/pi/")
    for n, wo in (("build-pi", pi.BAU), ("firmware", PI.parent / "firmware")):
        if wo.exists() and not (bau / n).exists():
            (bau / n).symlink_to(wo)
    los("make", "-s", f"-j{KERNE}", f"LINUX={r['arch']}", *(["H3=1", "CIRCLEH3=../build-pi/circle-h3"] if nativ else []), *(["H616=1"] if nativ == "H616" else []), *EIGEN, "tafflynos", cwd=bau / "pi")
    return bau / "pi/tafflynos"


def funkbibliothek():
    """Anmeldung am WLAN aus Circle, übersetzt für den Cortex-A7"""
    c, a7 = pi.BAU / "circle-h3", "-mcpu=cortex-a7 -marm -mfpu=neon-vfpv4 -mfloat-abi=hard"
    patch = (pi.CIRCLE["3"] / "patch.txt").read_text()
    if not (c / "fertig.txt").exists() or (c / "fertig.txt").read_text() != patch:
        los("rsync", "-a", "--delete", "--exclude=*.o", "--exclude=*.a", "--exclude=*.d", "--exclude=.git", f"{pi.CIRCLE['3']}/", f"{c}/")
        los("./configure", "-r", "2", "-p", "arm-none-eabi-", "-f", cwd=c)
        los("make", "-s", f"-j{KERNE}", "-C", c / "addon/wlan/hostap/wpa_supplicant", "-f", "Makefile.circle", f"ARCHCPU={a7}")
        (c / "fertig.txt").write_text(patch)


def funkdateien():
    lade = pi.BAU / "laden"
    d = {}
    for c in ("43430",):
        for e in ("bin", "clm_blob"):
            f = lade / "firmware" / f"brcmfmac{c}-sdio.{e}"
            pi.hole(pi.FUNK + f"cypress/cyfmac{c}-sdio.{e}", f)
            d[f"lib/firmware/brcm/brcmfmac{c}-sdio.{e}"] = f.read_bytes()
    for von, nach in (("brcmfmac43430a0-sdio.bin", ["brcmfmac43430a0-sdio.bin"]), ("brcmfmac43430-sdio.AP6212.txt", ["brcmfmac43430-sdio.txt", "brcmfmac43430a0-sdio.txt"])):
        f = lade / "firmware-linux" / von
        pi.hole(FUNK + von, f)
        for n in nach:
            d[f"lib/firmware/brcm/{n}"] = f.read_bytes()
    for n in ("regulatory.db", "regulatory.db.p7s"):  # was in welchem Land erlaubt ist, unterschrieben
        d[f"lib/firmware/{n}"] = (HIER / "regeln" / n).read_bytes()
    return d


def anfangsdateien(dateien):
    """Das ganze Dateisystem: ein cpio, das der Kern beim Start in den Speicher entpackt"""
    aus = io.BytesIO()

    def eintrag(name, modus, daten=b"", major=0, minor=0):
        eintrag.nr += 1
        n = name.encode() + b"\0"
        aus.write(b"070701" + b"".join(b"%08X" % x for x in (eintrag.nr, modus, 0, 0, 1, 0, len(daten), 0, 0, major, minor, len(n), 0)) + n)
        aus.write(b"\0" * (-aus.tell() % 4) + daten)
        aus.write(b"\0" * (-aus.tell() % 4))
    eintrag.nr = 0
    ordner = {"dev", "proc", "sys", "run"}
    for n in dateien:
        ordner |= {str(p) for p in pathlib.PurePosixPath(n).parents if str(p) != "."}
    for o in sorted(ordner):
        eintrag(o, 0o040755)
    eintrag("dev/console", 0o020600, major=5, minor=1)
    for n, daten in sorted(dateien.items()):
        eintrag(n, 0o100755 if n == "init" or n.startswith("bin/") else 0o100644, daten)
    eintrag("TRAILER!!!", 0)
    return lzma.compress(aus.getvalue(), format=lzma.FORMAT_XZ, check=lzma.CHECK_CRC32, filters=[{"id": lzma.FILTER_LZMA2, "preset": 9, "dict_size": 1 << 22}])


def start(id_, r):
    """Kern, Beschreibung der Platine und TafflynOS in einer Datei mit Prüfsummen (FIT). U-Boot lehnt eine beschädigte ab"""
    z = BAU / "bau" / f"start-{id_}"
    shutil.rmtree(z, ignore_errors=True)
    z.mkdir(parents=True)
    if "nativ" in r:
        return start_nativ(id_, r, z)
    k = kern(r)
    dateien = {"init": programm(r).read_bytes()}
    if "dazu" in r:
        los(f"{r['vor']}-gcc", "-static", "-O2", "-o", z / "probe", HIER / "probe/probe.c")
        dateien = {"bin/tafflynos": dateien["init"], "init": (z / "probe").read_bytes()}
    if r["wlan"]:
        dateien |= {"bin/wpa_supplicant": (wpa(r) / "wpa_supplicant").read_bytes()} | funkdateien()
    (z / "init.cpio.xz").write_bytes(anfangsdateien(dateien))
    kernel = (k / r["kern"]).read_bytes()
    if r["arch"] == "arm64":  # der Kern von arm64 kommt ungepackt
        kernel = lzma.compress(kernel, format=lzma.FORMAT_ALONE, preset=9)
    (z / "kern").write_bytes(kernel)
    shutil.copy(k / f"{pathlib.Path(r['dtb']).name}.dtb", z / "platine.dtb")
    ab, art = f"<{r['ab']:#x}>", "lzma" if r["arch"] == "arm64" else "none"
    summe = 'hash-1 { algo = "sha256"; };'
    (z / "start.its").write_text(f"""/dts-v1/;
/ {{ description = "TafflynOS"; #address-cells = <1>;
images {{
 kern {{ data = /incbin/("kern"); type = "kernel"; arch = "{r['arch']}"; os = "linux"; compression = "{art}"; load = {ab}; entry = {ab}; {summe} }};
 platine {{ data = /incbin/("platine.dtb"); type = "flat_dt"; arch = "{r['arch']}"; compression = "none"; {summe} }};
 tafflynos {{ data = /incbin/("init.cpio.xz"); type = "ramdisk"; arch = "{r['arch']}"; os = "linux"; compression = "none"; {summe} }};
}};
configurations {{ default = "a"; a {{ kernel = "kern"; fdt = "platine"; ramdisk = "tafflynos"; }}; }};
}};
""")
    los("mkimage", "-f", "start.its", "start.img", cwd=z)
    n = (z / "start.img").stat().st_size
    if n > 15 * MB:
        sys.exit(f"{id_}: {n / MB:.1f} MB sind zu viel fürs Update (aktualisieren.cpp, MAX)")
    print(f"{id_}: {n / MB:.2f} MB, davon Kern {len(kernel) / MB:.2f}, TafflynOS {len(dateien.get('bin/tafflynos', dateien['init'])) / MB:.2f} ungepackt")
    return z / "start.img"


def start_nativ(id_, r, z):
    """TafflynOS allein. U-Boot startet es wie einen Linux-Kern und gibt die Beschreibung der Platine mit, daraus liest es die Größe des Speichers"""
    shutil.copy(programm(r), z / "tafflynos")
    shutil.copy(uboot(r) / "u-boot.dtb", z / "platine.dtb")
    packe(z / "tafflynos", z / "tafflynos.lzma")
    (z / "start.its").write_text(f"""/dts-v1/;
/ {{ description = "TafflynOS"; #address-cells = <1>;
images {{
 tafflynos {{ data = /incbin/("tafflynos.lzma"); type = "kernel"; arch = "{r['arch']}"; os = "linux"; compression = "lzma"; load = <{r['ab']:#x}>; entry = <{r['ab']:#x}>; hash-1 {{ algo = "sha256"; }}; }};
 platine {{ data = /incbin/("platine.dtb"); type = "flat_dt"; arch = "{r['arch']}"; compression = "none"; hash-1 {{ algo = "sha256"; }}; }};
}};
configurations {{ default = "a"; a {{ kernel = "tafflynos"; fdt = "platine"; }}; }};
}};
""")
    los("mkimage", "-f", "start.its", "start.img", cwd=z)
    print(f"{id_}: {(z / 'start.img').stat().st_size / MB:.2f} MB, ungepackt {(z / 'tafflynos').stat().st_size / MB:.2f}")
    return z / "start.img"


def packe(von, nach):
    """Mit der Größe im Kopf, sonst weiß U-Boot nicht, wann Schluss ist"""
    roh = von.read_bytes()
    gepackt = lzma.compress(roh, format=lzma.FORMAT_ALONE, preset=9)
    nach.write_bytes(gepackt[:5] + struct.pack("<Q", len(roh)) + gepackt[13:])


def lizenzen(r):
    t = (PI / "karte/Lizenzen.txt").read_text(encoding="utf-8")
    quellen = [q for n, q in QUELLEN.items() if "nativ" not in r or n == "uboot" or n == "tfa" and r["arch"] == "arm64"]
    t += "\n\nUnterbau für Banana Pi und Orange Pi. Alles unverändert, die Einstellungen (*.config, boot.cmd, bauen.py) liegen im Quelltext von TafflynOS unter linux/.\n"
    return t + "".join(f"- {was}: https://github.com/{repo}/tree/{stand}\n" for repo, stand, was in quellen) + ("- Ordner \"firmware/uwe5622\": Funk-Firmware von Unisoc, nicht unter der GPL, siehe HERKUNFT.txt dort\n" if r.get("nativ") == "H616" else "") + ("" if "nativ" in r else "- wireless-regdb, ISC\n")


def main(wahl):
    id_, r = wahl, RECHNER[wahl]
    datei = r.get("als", id_)
    karte = BAU / "bau" / f"karte-{id_}"
    shutil.rmtree(karte, ignore_errors=True)
    karte.mkdir(parents=True)
    img = start(id_, r)
    shutil.copy(img, karte / f"{datei}.img")
    if id_ == datei:
        shutil.copy(img, pi.BAU / f"{datei}.img")
    (karte / "config.txt").write_text(f"# TafflynOS. Welche der beiden Fassungen startet, siehe aktualisieren.cpp\nkernel={datei}.img\n")
    (karte / "boot.cmd").write_text((HIER / "boot.cmd").read_text(encoding="utf-8").replace("@BOARD@", datei), encoding="utf-8")
    los("mkimage", "-A", r["arch"], "-O", "linux", "-T", "script", "-C", "none", "-d", karte / "boot.cmd", karte / "boot.scr")
    (karte / "Lizenzen.txt").write_text(lizenzen(r), encoding="utf-8")
    funk = r["wlan"] or r.get("nativ") == "H3"
    if r.get("nativ") == "H3":
        for n, daten in funkdateien().items():
            if "/brcm/" in n:
                (karte / "firmware").mkdir(exist_ok=True)
                (karte / "firmware" / n.rsplit("/", 1)[1]).write_bytes(daten)
    if funk:
        for n in ("LICENCE.broadcom_bcm43xx", "LICENCE.cypress"):
            pi.hole(FUNK.replace("/brcm/", "/LICENSES/") + n, pi.BAU / "laden/firmware-linux" / n)
            shutil.copy(pi.BAU / "laden/firmware-linux" / n, karte / f"{n}.txt")
    if r.get("nativ") == "H616":  # unverändert, als eigene Dateien, damit man sie jederzeit weglassen kann. TafflynOS läuft dann nur mit Kabel
        (karte / "firmware/uwe5622").mkdir(parents=True)
        for n in ("wcnmodem.bin", "wifi_2355b001_1ant.ini", "bt_configure_pskey.ini", "bt_configure_rf.ini"):
            pi.hole(UWE.removesuffix("uwe5622/" if n[0] == "b" else "") + n, pi.BAU / "laden/firmware-uwe5622" / n)
            shutil.copy(pi.BAU / "laden/firmware-uwe5622" / n, karte / "firmware/uwe5622" / n)
        (karte / "firmware/uwe5622/HERKUNFT.txt").write_text(f"Funk-Firmware des Chips UWE5622 (AW859A) auf dem Orange Pi Zero 2.\nHersteller: Unisoc. Nicht von uns und NICHT unter der GPL. Eine Lizenz des Herstellers liegt der Quelle nicht bei.\nUnveraendert aus: {UWE.replace('raw.githubusercontent.com', 'github.com').replace('/firmware/', '/firmware/tree/', 1)}\nDie beiden Dateien bt_ liegen dort einen Ordner hoeher.\nOhne diesen Ordner laeuft TafflynOS weiter, dann nur mit Netzwerkkabel und ohne Bluetooth.\n")
    if "nativ" not in r:
        shutil.copy(kern(r) / "COPYING", karte / "Linux-COPYING.txt")
    pi.beilagen(karte)
    pi.abbild(karte, f"TafflynOS-{r['name']}-v{pi.version()}", (uboot(r) / "u-boot-sunxi-with-spl.bin").read_bytes())


if __name__ == "__main__":
    pi.vorbereiten()
    pi.circle("3")
    for w in [a for a in sys.argv[1:] if not a.startswith("-")] or ["bananapi-m2-zero", "orangepi-zero2"]:
        main(w)
