# Pi-Basis, siehe LIESMICH.md. Bauen mit bauen.py
include mesh/quellen.mk
MESHCORE ?= ../build-pi/MeshCore
CRYPTO ?= ../build-pi/arduinolibs/libraries/Crypto
BEARSSL ?= ../build-pi/bearssl
SQLITE ?= ../build-pi/sqlite
MESH = $(addprefix mesh/o/,tafflynmesh.o modemfunk.o mqttnetz.o aprs.o faehrmann.o tls.o mqtt.o http.o google.o sprache.o ton.o ohr.o wetter.o zeitung.o umgebung.o galaxie.o flugzeuge.o radio.o senderbild.o boxen.o guss.o echo.o dlna.o etikett.o smb.o sammlung.o nasleser.o filmbau.o filmliste.o filmleser.o highlights.o streaming.o tresor.o crypto_zufall.o minic.o $(notdir $(MESHCORE_CPP:.cpp=.o) $(CRYPTO_CPP:.cpp=.o) $(MESHCORE_C:.c=.o)))
BEAR = $(addprefix mesh/o/bear/,$(notdir $(patsubst %.c,%.o,$(wildcard $(BEARSSL)/src/*.c $(BEARSSL)/src/*/*.c))))
POST = $(addprefix mesh/o/post/,postwerk.o bibliothek.o postamt.o poststelle.o meshcore.o funkfreunde.o siegel.o umschlag.o util.o)
CIRCLEHOME ?= ../build-pi/circle
KERN = gemeinsam
OBJS = main.o kernel.o aktualisieren.o netzadresse.o protokoll.o wlansuche.o netzdienste.o bruecke.o brueckensuche.o besuch.o stammbaum.o lager.o kofferlager.o chronik.o zuhoeren.o postdienst.o gespraech.o tafflynbesuch.o einzug.o tafflyneinzug.o web.o anmeldung.o meshdienst.o sprachdienst.o moduldienst.o minibasis.o fernabgleich.o fern.o musikdienst.o nasdienst.o kinodienst.o stromdienst.o modulschalter.o monitor.o takt.o datenbank.o daten/packen.o daten/o/sqlite3.o speicher.o einstellung.o draht.o crypto.o adpcm.o sprachfunk.o tafflynruf.o x25519.o funkton.o funkradio.o matrixfunk.o matrixdienst.o modemupdate.o uhrdienst.o $(MESH) $(POST)
EXTRAINCLUDE += -I $(SQLITE) -I modem/quelle -I $(BEARSSL)/inc -I mesh -I ersatz -I $(KERN)/include -I $(CIRCLEHOME)/addon
LIBS = mesh/o/libbear.a $(CIRCLEHOME)/lib/sound/libsound.a $(CIRCLEHOME)/addon/fatfs/libfatfs.a $(CIRCLEHOME)/addon/SDCard/libsdcard.a $(CIRCLEHOME)/lib/net/libnet.a $(CIRCLEHOME)/lib/sched/libsched.a \
	$(CIRCLEHOME)/lib/usb/libusb.a $(CIRCLEHOME)/lib/input/libinput.a $(CIRCLEHOME)/lib/fs/libfs.a $(CIRCLEHOME)/lib/libcircle.a
ifeq ($(EMULATOR),1)
DEFINE += -DTAFFLYN_EMULATOR
else
LIBS := $(CIRCLEHOME)/addon/wlan/hostap/wpa_supplicant/libwpa_supplicant.a $(CIRCLEHOME)/addon/wlan/libwlan.a $(LIBS)
endif
ifdef LINUX
LIBS := mesh/o/libbear.a
endif
OPTIMIZE = -O2
EXTRACLEAN += daten/*.o daten/*.d daten/o/*.o mesh/o/*.o mesh/o/*.d mesh/o/bear/*.o mesh/o/post/*.o mesh/o/post/*.d mesh/o/libbear.a
include $(if $(LINUX),linux,$(CIRCLEHOME))/Rules.mk
web.o: matrixuhr.h postseite.h kinoseite.h stammbaumseite.h funkkarte.h musikseite.h weltseite.h seite.h systemseite.h monitorseite.h funkland.h sprachseite.h modulseite.h anmelden.h senderbildseite.h
musikseite.h: musik.html
	@printf 'static const char kMusikseite[] = R"SEITE(' > $@; cat $< >> $@; printf ')SEITE";\n' >> $@
postseite.h: post.html
	@printf 'static const char kPostseite[] = R"SEITE(' > $@; cat $< >> $@; printf ')SEITE";\n' >> $@
kinoseite.h: kino.html
	@printf 'static const char kKinoseite[] = R"SEITE(' > $@; cat $< >> $@; printf ')SEITE";\n' >> $@
weltseite.h: welt.html
	@printf 'static const char kWeltseite[] = R"SEITE(' > $@; cat $< >> $@; printf ')SEITE";\n' >> $@
systemseite.h: einstellungen.html
	@printf 'static const char kSystemseite[] = R"SEITE(' > $@; cat $< >> $@; printf ')SEITE";\n' >> $@
stammbaumseite.h: stammbaum.html
	@printf 'static const char kStammbaum[] = R"SEITE(' > $@; cat $< >> $@; printf ')SEITE";\n' >> $@
monitorseite.h: monitor.html
	@printf 'static const char kMonitorseite[] = R"SEITE(' > $@; cat $< >> $@; printf ')SEITE";\n' >> $@
modulseite.h: module.html
	@printf 'static const char kModulseite[] = R"SEITE(' > $@; cat $< >> $@; printf ')SEITE";\n' >> $@
sprachseite.h: sprache.html
	@printf 'static const char kSprachseite[] = R"SEITE(' > $@; cat $< >> $@; printf ')SEITE";\n' >> $@
senderbildseite.h: senderbild.js
	@printf 'static const char kSenderbild[] = R"SEITE(' > $@; cat $< >> $@; printf ')SEITE";\n' >> $@
anmelden.h: anmelden.js gamepad.js
	@printf 'static const char kAnmelden[] = R"SEITE(' > $@; cat $^ >> $@; printf ')SEITE";\n' >> $@
matrixuhr.h: matrixuhr.js
	@printf 'static const char kMatrixuhr[] = R"SEITE(' > $@; cat $< >> $@; printf ')SEITE";\n' >> $@
funkkarte.h: funkkarte.js
	@printf 'static const char kFunkkarte[] = R"SEITE(' > $@; cat $< >> $@; printf ')SEITE";\n' >> $@
funkland.h: funkland.html
	@printf 'static const char kFunkland[] = R"SEITE(' > $@; cat $< >> $@; printf ')SEITE";\n' >> $@
seite.h: seite.html assistent.js assistent.css
	@printf 'static const char kSeite[] = R"SEITE(' > $@; sed -e '/^{{assistent.js}}$$/{r assistent.js' -e 'd}' -e '/^{{assistent.css}}$$/{r assistent.css' -e 'd}' $< >> $@; printf ')SEITE";\n' >> $@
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
MESHFLAGS = -MMD -fno-math-errno $(ARCH) -O2 -ffunction-sections -fno-stack-protector -U_FORTIFY_SOURCE -DRP2040_PLATFORM  -U_GNU_SOURCE -D_DEFAULT_SOURCE -Dstrtoul=mesh_strtoul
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
