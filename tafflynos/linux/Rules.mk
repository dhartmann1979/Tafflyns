# TafflynOS als Programm auf einem Linux-Kern (Banana Pi M2 Zero, Orange Pi Zero 2). Eingebunden aus ../Makefile mit LINUX=arm oder LINUX=arm64
CIRCLE ?= ../build-pi/circle
ifeq ($(LINUX),arm64)
PREFIX ?= aarch64-linux-gnu-
ARCH = -DAARCH=64 -mcpu=cortex-a53 -mlittle-endian
else
PREFIX ?= arm-linux-gnueabihf-
ARCH = -DAARCH=32 -mcpu=cortex-a7 -marm -mfpu=neon-vfpv4 -mfloat-abi=hard
endif
# LXFUNK: WLAN läuft über lx_wlan_* in system.h statt über den Treiber aus Circle
ifdef H3
include h3/Rules.mk
else
LXFUNK = 1
endif
CC = $(PREFIX)gcc
CPP = $(PREFIX)g++
AR = $(PREFIX)ar
ifdef EIGEN
# Eigener Unterbau: Von Circle bleibt nichts, auch keine Kopfdatei
include unterbau/Rules.mk
INCLUDE += $(UBINC) -I linux/ersatz $(if $(LXFUNK),-I linux/funk)
else
INCLUDE += -I linux/ersatz $(if $(LXFUNK),-I linux/funk) -I $(CIRCLE)/include -I $(CIRCLE)/addon
endif
DEFINE += -DTAFFLYN_LINUX $(if $(LXFUNK),-DTAFFLYN_LXFUNK) -D__circle__=510101 -DRASPPI=3 -DSTDLIB_SUPPORT=1 -U__unix__ -U__linux__
ifdef EIGEN
DEFINE += -DTAFFLYN_EIGEN -D_DEFAULT_SOURCE
endif
CFLAGS += $(ARCH) -MMD -Wall -fsigned-char -g -ffunction-sections -fdata-sections -fno-stack-protector -U_FORTIFY_SOURCE $(DEFINE) $(INCLUDE) $(EXTRAINCLUDE) -O2
CPPFLAGS += $(CFLAGS) -std=c++17 -fno-exceptions -fno-rtti -nostdinc++ -fno-threadsafe-statics
CFLAGS += -ffreestanding

# Das unveränderte Circle: Aufgaben, Netzwerk, Dateisystem, Texte
VONCIRCLE += $(addprefix lib/,string.cpp logger.cpp device.cpp devicenameservice.cpp nulldevice.cpp koptions.cpp time.cpp ptrarray.cpp ptrlist.cpp numberpool.cpp classallocator.cpp macaddress.cpp netdevice.cpp new.cpp \
	$(addprefix sched/,scheduler.cpp synchronizationevent.cpp mutex.cpp semaphore.cpp) \
	$(addprefix net/,arphandler.cpp checksumcalculator.cpp dhcpclient.cpp dnsclient.cpp httpclient.cpp httpdaemon.cpp icmphandler.cpp igmphandler.cpp ipaddress.cpp linklayer.cpp mdnsdaemon.cpp netbuffer.cpp netbufferqueue.cpp netconfig.cpp netconnection.cpp \
	netqueue.cpp netsocket.cpp netsubsystem.cpp networklayer.cpp ntpclient.cpp phytask.cpp reassemblyqueue.cpp retranstimeoutcalc.cpp routecache.cpp socket.cpp tcpconnection.cpp tcprejector.cpp transportlayer.cpp udpconnection.cpp)) \
	addon/fatfs/diskio.cpp addon/fatfs/ffsystem.cpp addon/fatfs/ff.c addon/fatfs/ffunicode.c
KREIS = $(addprefix linux/o/,$(addsuffix .o,$(subst /,_,$(basename $(VONCIRCLE)))) netdevlayer.o $(if $(H3),,aufgabe.o system.o) geraet.o ruhe.o wechsel.o)
ifdef EIGEN
VONCIRCLE =
KREIS = $(UNTERBAU) linux/o/geraet.o
endif

ifdef H3
tafflynos: $(OBJS) $(LIBS) $(KREIS) $(H3TEIL) h3/h3.ld
	@echo "  LD    $@"
	@$(CPP) $(ARCH) -nostartfiles -specs=nosys.specs -T h3/h3.ld -Wl,--gc-sections -Wl,--no-warn-rwx-segments -Wl,-Map=$@.map -o $@.elf $(H3TEIL) $(OBJS) $(KREIS) -Wl,--start-group $(LIBS) $(FUNKLIB) -lm -lc -lgcc -Wl,--end-group
	@$(PREFIX)objcopy -O binary $@.elf $@
	@wc -c $@
h3/o/ether4330.o: $(CIRCLE)/addon/wlan/ether4330.c
	@mkdir -p h3/o
	@$(CC) $(CFLAGS) -std=gnu99 -I $(CIRCLE)/addon/wlan -w -c -o $@ $<
# setjmp aus Circle: Die aus newlib speichert mehr, als der Platz im WLAN-Treiber hergibt
h3/o/sprung.o: $(CIRCLE)/lib/setjmp.S
	@mkdir -p h3/o
	@$(CC) $(ARCH) -c -o $@ $<
h3/o/%.o: h3/%.S
	@mkdir -p h3/o
	@$(CC) $(ARCH) -c -o $@ $<
h3/o/%.o: h3/%.c h3/h3.h
	@mkdir -p h3/o
	@$(CC) $(ARCH) -MMD -O2 -Wall -Wextra -g -ffreestanding -fno-stack-protector -ffunction-sections -fdata-sections -I $(BEARSSL)/inc -c -o $@ $<
h3/o/%.o: h3/%.cpp h3/h3.h
	@mkdir -p h3/o
	@$(CPP) $(CPPFLAGS) -c -o $@ $<
else
tafflynos: $(OBJS) $(LIBS) $(KREIS)
	@echo "  LD    $@"
	@$(CPP) $(ARCH) -static -Wl,--gc-sections -o $@.elf $(OBJS) $(KREIS) -Wl,--start-group $(LIBS) -Wl,--end-group -lm
	@$(PREFIX)strip -o $@ $@.elf
	@wc -c $@
endif

define CIRCLETEIL
linux/o/$(subst /,_,$(basename $(1))).o: $(CIRCLE)/$(1)
	@mkdir -p linux/o
	@echo "  CIRCLE $(1)"
	@$(if $(filter %.c,$(1)),$(CC) $(CFLAGS) -std=gnu99,$(CPP) $(CPPFLAGS)) -w -c -o $$@ $$<
endef
$(foreach d,$(VONCIRCLE),$(eval $(call CIRCLETEIL,$(d))))
# Nur diese Datei fragt nach dem Modell und startet dann die eingebaute Buchse. Mit RASPPI=3 nimmt sie jede Karte, die sich gemeldet hat
linux/o/netdevlayer.o: $(CIRCLE)/lib/net/netdevlayer.cpp
	@mkdir -p linux/o
	@$(CPP) $(CPPFLAGS) -w -c -o $@ $<
# Die Stapel der Aufgaben kommen vom Kern, siehe system.c
linux/o/aufgabe.o: $(CIRCLE)/lib/sched/task.cpp linux/system.h
	@mkdir -p linux/o
	@sed -e 's/new u8\[m_nStackSize\]/(u8 *) lx_stapel (\&m_nStackSize)/' -e 's/delete \[\] m_pStack/lx_stapel_weg (m_pStack, m_nStackSize)/' $< > linux/o/aufgabe.cpp
	@grep -c lx_stapel linux/o/aufgabe.cpp | grep -qx 2
	@$(CPP) $(CPPFLAGS) -include linux/system.h -w -c -o $@ linux/o/aufgabe.cpp
linux/o/system.o: linux/system.c linux/system.h
	@mkdir -p linux/o
	@$(CC) $(ARCH) -O2 -Wall -Wextra -ffunction-sections -c -o $@ $<
linux/o/%.o: linux/%.cpp
	@mkdir -p linux/o
	@echo "  CPP   $@"
	@$(CPP) $(CPPFLAGS) -c -o $@ $<
linux/o/%.o: linux/%.S
	@mkdir -p linux/o
	@$(CC) $(ARCH) -c -o $@ $<
%.o: %.c
	@echo "  CC    $@"
	@$(CC) $(CFLAGS) -std=gnu99 -c -o $@ $<
%.o: %.cpp
	@echo "  CPP   $@"
	@$(CPP) $(CPPFLAGS) -c -o $@ $<
clean:
	@rm -rf *.o *.d tafflynos tafflynos.elf linux/o $(EXTRACLEAN)
-include $(wildcard *.d linux/o/*.d daten/*.d daten/o/*.d h3/o/*.d)
