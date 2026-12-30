# Pi-Basis, siehe LIESMICH.md. Bauen mit bauen.py
include mesh/quellen.mk
MESHCORE ?= ../build-pi/MeshCore
CRYPTO ?= ../build-pi/arduinolibs/libraries/Crypto
BEARSSL ?= ../build-pi/bearssl
SQLITE ?= ../build-pi/sqlite
MESH = $(addprefix mesh/o/,tafflynmesh.o modemfunk.o mqttnetz.o aprs.o faehrmann.o tls.o mqtt.o http.o google.o sprache.o ton.o ohr.o wetter.o warnung.o zeitung.o nachschlagen.o lernplan.o badgedatei.o badgeupdate.o badgeruf.o bluetooth.o badgefunk.o umgebung.o galaxie.o flugzeuge.o radio.o senderbild.o boxen.o guss.o echo.o dlna.o etikett.o smb.o sammlung.o nasleser.o filmbau.o filmliste.o filmleser.o highlights.o streaming.o tresor.o crypto_zufall.o minic.o $(notdir $(MESHCORE_CPP:.cpp=.o) $(CRYPTO_CPP:.cpp=.o) $(MESHCORE_C:.c=.o)))
BEAR = $(addprefix mesh/o/bear/,$(notdir $(patsubst %.c,%.o,$(wildcard $(BEARSSL)/src/*.c $(BEARSSL)/src/*/*.c))))
POST = $(addprefix mesh/o/post/,postwerk.o bibliothek.o postamt.o poststelle.o meshcore.o funkfreunde.o siegel.o umschlag.o util.o)
CIRCLEHOME ?= ../build-pi/circle
KERN = gemeinsam
OBJS = main.o kernel.o aktualisieren.o netzadresse.o protokoll.o wlansuche.o netzdienste.o bruecke.o brueckensuche.o kabeldienst.o espnow.o espnowrahmen.o kabelleitung.o funkkabel.o besuch.o stammbaum.o lernen.o lager.o kofferlager.o chronik.o zuhoeren.o postdienst.o gespraech.o tafflynbesuch.o einzug.o tafflyneinzug.o web.o anmeldung.o meshdienst.o sprachdienst.o moduldienst.o minibasis.o fernabgleich.o fern.o musikdienst.o nasdienst.o kinodienst.o stromdienst.o modulschalter.o monitor.o takt.o datenbank.o daten/packen.o daten/o/sqlite3.o speicher.o einstellung.o draht.o crypto.o adpcm.o sprachfunk.o tafflynruf.o x25519.o funkton.o funkradio.o matrixfunk.o matrixdienst.o badgedienst.o updateliste.o hinweise.o bluetoothchip.o modemupdate.o uhrdienst.o $(MESH) $(POST)
EXTRAINCLUDE += -I $(SQLITE) -I modem/quelle -I $(BEARSSL)/inc -I mesh $(if $(EIGEN),,-I ersatz) -I $(KERN)/include -I $(CIRCLEHOME)/addon
LIBS = mesh/o/libbear.a $(CIRCLEHOME)/lib/sound/libsound.a $(CIRCLEHOME)/addon/fatfs/libfatfs.a $(CIRCLEHOME)/addon/SDCard/libsdcard.a $(CIRCLEHOME)/lib/net/libnet.a $(CIRCLEHOME)/lib/sched/libsched.a \
	$(CIRCLEHOME)/lib/usb/libusb.a $(CIRCLEHOME)/lib/input/libinput.a $(CIRCLEHOME)/lib/fs/libfs.a $(CIRCLEHOME)/lib/libcircle.a
ifeq ($(EMULATOR),1)
DEFINE += -DTAFFLYN_EMULATOR
ifeq ($(BTPROBE),1)
DEFINE += -DTAFFLYN_BTPROBE
endif
ifeq ($(KABELPROBE),1)
DEFINE += -DTAFFLYN_KABELPROBE
endif
else
LIBS := $(CIRCLEHOME)/addon/wlan/hostap/wpa_supplicant/libwpa_supplicant.a $(CIRCLEHOME)/addon/wlan/libwlan.a $(LIBS)
endif
ifdef LINUX
LIBS := mesh/o/libbear.a
endif
OPTIMIZE = -O2
EXTRACLEAN += daten/*.o daten/*.d daten/o/*.o mesh/o/*.o mesh/o/*.d mesh/o/bear/*.o mesh/o/post/*.o mesh/o/post/*.d mesh/o/libbear.a
include $(if $(LINUX),linux,$(CIRCLEHOME))/Rules.mk
web.o: badgeseite.h ledspielseite.h updateseite.h neuesseite.h matrixuhr.h postseite.h kinoseite.h stammbaumseite.h tafflynsseite.h funkkarte.h musikseite.h weltseite.h seite.h systemseite.h monitorseite.h funkland.h sprachseite.h modulseite.h anmelden.h senderbildseite.h ansichtenseite.h
# Die Seiten liegen gepackt im Kernel, siehe einbetten.py
musikseite.h: musik.html einbetten.py
	@python3 einbetten.py kMusikseite $@ musik.html
postseite.h: post.html einbetten.py
	@python3 einbetten.py kPostseite $@ post.html
kinoseite.h: kino.html einbetten.py
	@python3 einbetten.py kKinoseite $@ kino.html
weltseite.h: welt.html einbetten.py
	@python3 einbetten.py kWeltseite $@ welt.html
systemseite.h: einstellungen.html einbetten.py
	@python3 einbetten.py kSystemseite $@ einstellungen.html
stammbaumseite.h: stammbaum.html einbetten.py
	@python3 einbetten.py kStammbaum $@ stammbaum.html
tafflynsseite.h: tafflyns.html einbetten.py
	@python3 einbetten.py kTafflyns $@ tafflyns.html
monitorseite.h: monitor.html einbetten.py
	@python3 einbetten.py kMonitorseite $@ monitor.html
modulseite.h: module.html einbetten.py
	@python3 einbetten.py kModulseite $@ module.html
sprachseite.h: sprache.html einbetten.py
	@python3 einbetten.py kSprachseite $@ sprache.html
ansichtenseite.h: ansichten.js ansichtenpi.js einbetten.py
	@python3 einbetten.py kAnsichten $@ ansichten.js ansichtenpi.js
senderbildseite.h: senderbild.js einbetten.py
	@python3 einbetten.py kSenderbild $@ senderbild.js
anmelden.h: anmelden.js gamepad.js einbetten.py
	@python3 einbetten.py kAnmelden $@ anmelden.js gamepad.js
badgeseite.h: badge.js einbetten.py
	@python3 einbetten.py kBadgeseite $@ badge.js
ledspielseite.h: ledspiel.js einbetten.py
	@python3 einbetten.py kLedspielseite $@ ledspiel.js
updateseite.h: updates.js einbetten.py
	@python3 einbetten.py kUpdateseite $@ updates.js
neuesseite.h: neues.js einbetten.py
	@python3 einbetten.py kNeues $@ neues.js
matrixuhr.h: matrixuhr.js einbetten.py
	@python3 einbetten.py kMatrixuhr $@ matrixuhr.js
funkkarte.h: funkkarte.js einbetten.py
	@python3 einbetten.py kFunkkarte $@ funkkarte.js
funkland.h: funkland.html einbetten.py
	@python3 einbetten.py kFunkland $@ funkland.html
seite.h: seite.html assistent.js assistent.css einbetten.py
	@python3 einbetten.py kSeite $@ seite.html
tafflynbesuch.o: $(KERN)/src/besuch.cpp
	@echo "  CPP   $@"
	@$(CPP) $(CPPFLAGS) -c -o $@ $<
fern.o: abgleich/fern.cpp
	@echo "  CPP   $@"
	@$(CPP) $(CPPFLAGS) -I $(BEARSSL)/inc -c -o $@ $<
tafflyneinzug.o: $(KERN)/src/einzug.cpp
	@echo "  CPP   $@"
	@$(CPP) $(CPPFLAGS) -c -o $@ $<
%.o: $(KERN)/src/%.cpp
	@echo "  CPP   $@"
	@$(CPP) $(CPPFLAGS) -c -o $@ $<
# TafflynMesh kommt ohne Circle aus und sieht darum auch dessen Kopfdateien nicht
MESHFLAGS = -MMD -fno-math-errno $(ARCH) -O2 -ffunction-sections -fdata-sections -fno-stack-protector -U_FORTIFY_SOURCE -DRP2040_PLATFORM  -U_GNU_SOURCE -D_DEFAULT_SOURCE -Dstrtoul=mesh_strtoul
MESHINC = -I $(KERN)/include -I module -I sprache -I modem/quelle -I $(BEARSSL)/inc -I mesh/ohne -I mesh/ardu -I mesh -I $(MESHCORE)/src -I $(MESHCORE)/examples/simple_repeater -I $(MESHCORE)/lib/ed25519 -I $(CRYPTO)
vpath %.cpp mesh sprache module mesh/ohne $(MESHCORE)/src $(MESHCORE)/src/helpers $(MESHCORE)/examples/simple_repeater $(CRYPTO)
vpath %.c $(MESHCORE)/lib/ed25519
mesh/o/sammlung.o mesh/o/filmliste.o: MESHINC += -I $(SQLITE)
mesh/o/%.o: %.cpp
	@mkdir -p mesh/o
	@echo "  CPP   $@"
	@$(CPP) -std=c++17 $(MESHFLAGS) -w -nostdinc++ -fno-exceptions -fno-rtti -fno-threadsafe-statics $(MESHINC) -c -o $@ $<
mesh/o/%.o: %.c
	@mkdir -p mesh/o
	@$(CC) $(MESHFLAGS) -w $(MESHINC) -c -o $@ $<
# BearSSL (MIT) für TLS. Zufall und Uhr bekommt es von uns, nicht von einem Betriebssystem
vpath %.c $(BEARSSL)/src $(wildcard $(BEARSSL)/src/*/)
mesh/o/bear/%.o: %.c
	@mkdir -p mesh/o/bear
	@$(CC) $(ARCH) -O2 -ffreestanding -ffunction-sections -fdata-sections -fno-stack-protector -U_FORTIFY_SOURCE -DBR_USE_URANDOM=0 -DBR_USE_GETENTROPY=0 -DBR_USE_UNIX_TIME=0 -w -I $(BEARSSL)/inc -I $(BEARSSL)/src -c -o $@ $<
# SQLite (gemeinfrei). Klein übersetzt: schnell genug und spart 200 KB
daten/o/sqlite3.o: $(SQLITE)/sqlite3.c daten/sqlite.h
	@mkdir -p daten/o
	@echo "  CC    $@"
	@$(CC) $(ARCH) -Os -ffreestanding -ffunction-sections -fdata-sections -fno-stack-protector -U_FORTIFY_SOURCE -w -include daten/sqlite.h -include string.h -include stdlib.h -c -o $@ $<
mesh/o/libbear.a: $(BEAR)
	@$(AR) rcs $@ $^
# Die Eltern-Post nutzt als Einzige die C++-Bibliothek: ihre Kopfdateien, was dazu fehlt, steht in post/bibliothek.cpp
FW = gemeinsam
vpath %.cpp post $(FW)/tafflyn_post/src $(FW)/tafflyn_lager/src $(KERN)/src
mesh/o/post/%.o: %.cpp
	@mkdir -p mesh/o/post
	@echo "  CPP   $@"
	@$(CPP) -std=c++17 -MMD $(ARCH) -O2 -ffunction-sections -fdata-sections -fno-math-errno -fno-stack-protector -U_FORTIFY_SOURCE -fno-exceptions -fno-rtti -fno-threadsafe-statics -D_GLIBCXX_EXTERN_TEMPLATE=0 -DTAFFLYN_BEARSSL -DTAFFLYN_OHNE_DATEIEN \
		-U_GNU_SOURCE -D_DEFAULT_SOURCE -w -I $(FW)/tafflyn_post/include -I $(FW)/tafflyn_lager/include -I $(KERN)/include -I $(MESHCORE)/lib/ed25519 -I $(BEARSSL)/inc -c -o $@ $<
-include $(wildcard mesh/o/*.d mesh/o/post/*.d)
