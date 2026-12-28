# TafflynOS auf Banana Pi und Orange Pi: Was der Raspberry Pi mit config.txt und tryboot.txt in seiner Firmware macht, macht hier U-Boot.
# Beide Dateien enthalten eine Zeile kernel=<Datei>, auf Wunsch auch mehr=<Angaben für den Linux-Kern>. Eine neue Fassung startet genau einmal zur Probe, dafür legt TafflynOS einmal.txt daneben
setenv kernel
setenv mehr
if test -e mmc 0:1 einmal.txt; then
	fatrm mmc 0:1 einmal.txt
	if load mmc 0:1 ${scriptaddr} tryboot.txt; then env import -t ${scriptaddr} ${filesize} kernel mehr; fi
fi
if test -z "${kernel}"; then
	if load mmc 0:1 ${scriptaddr} config.txt; then env import -t ${scriptaddr} ${filesize} kernel mehr; fi
fi
setenv bootargs console=ttyS0,115200 loglevel=4 panic=5 maxcpus=2 cfg80211.ieee80211_regdom=DE ${mehr}
echo TafflynOS: ${kernel}
load mmc 0:1 0x50000000 ${kernel} && bootm 0x50000000
# Die Datei fehlt oder ist kaputt: dann die andere
for i in @BOARD@.img @BOARD@.neu; do
	load mmc 0:1 0x50000000 ${i} && bootm 0x50000000
done
sleep 5
reset
