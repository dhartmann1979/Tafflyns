# TafflynOS als Programm auf einem Linux-Kern (Banana Pi M2 Zero, Orange Pi Zero 2). Eingebunden aus ../Makefile mit LINUX=arm oder LINUX=arm64
CIRCLE ?= ../build-pi/circle
ifeq ($(LINUX),arm64)
PREFIX ?= aarch64-linux-gnu-
ARCH = -DAARCH=64 -mcpu=cortex-a53 -mlittle-endian
else
PREFIX ?= arm-linux-gnueabihf-
ARCH = -DAARCH=32 -mcpu=cortex-a7 -marm -mfpu=neon-vfpv4 -mfloat-abi=hard
endif
CC = $(PREFIX)gcc
CPP = $(PREFIX)g++
AR = $(PREFIX)ar
INCLUDE += -I linux/ersatz -I $(CIRCLE)/include -I $(CIRCLE)/addon
DEFINE += -DTAFFLYN_LINUX -D__circle__=510101 -DRASPPI=3 -DSTDLIB_SUPPORT=1 -U__unix__ -U__linux__
CFLAGS += $(ARCH) -MMD -Wall -fsigned-char -g -ffunction-sections -fdata-sections -fno-stack-protector -U_FORTIFY_SOURCE $(DEFINE) $(INCLUDE) $(EXTRAINCLUDE) -O2
CPPFLAGS += $(CFLAGS) -std=c++17 -fno-exceptions -fno-rtti -nostdinc++ -fno-threadsafe-statics
CFLAGS += -ffreestanding

# Das unveränderte Circle: Aufgaben, Netzwerk, Dateisystem, Texte
VONCIRCLE = $(addprefix lib/,string.cpp logger.cpp device.cpp devicenameservice.cpp nulldevice.cpp koptions.cpp time.cpp ptrarray.cpp ptrlist.cpp numberpool.cpp classallocator.cpp macaddress.cpp netdevice.cpp new.cpp \
	$(addprefix sched/,scheduler.cpp synchronizationevent.cpp mutex.cpp semaphore.cpp) \
	$(addprefix net/,arphandler.cpp checksumcalculator.cpp dhcpclient.cpp dnsclient.cpp httpdaemon.cpp icmphandler.cpp igmphandler.cpp ipaddress.cpp linklayer.cpp mdnsdaemon.cpp netbuffer.cpp netbufferqueue.cpp netconfig.cpp netconnection.cpp \
	netqueue.cpp netsocket.cpp netsubsystem.cpp networklayer.cpp ntpclient.cpp phytask.cpp reassemblyqueue.cpp retranstimeoutcalc.cpp routecache.cpp socket.cpp tcpconnection.cpp tcprejector.cpp transportlayer.cpp udpconnection.cpp)) \
	addon/fatfs/diskio.cpp addon/fatfs/ffsystem.cpp addon/fatfs/ff.c addon/fatfs/ffunicode.c
KREIS = $(addprefix linux/o/,$(addsuffix .o,$(subst /,_,$(basename $(VONCIRCLE)))) netdevlayer.o aufgabe.o system.o geraet.o ruhe.o wechsel.o)

tafflynos: $(OBJS) $(LIBS) $(KREIS)
	@echo "  LD    $@"
	@$(CPP) $(ARCH) -static -Wl,--gc-sections -o $@.elf $(OBJS) $(KREIS) -Wl,--start-group $(LIBS) -Wl,--end-group -lm
	@$(PREFIX)strip -o $@ $@.elf
	@wc -c $@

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
-include $(wildcard *.d linux/o/*.d daten/*.d daten/o/*.d)
