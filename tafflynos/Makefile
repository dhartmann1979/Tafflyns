# Pi-Basis, siehe LIESMICH.md. Bauen mit bauen.py
CIRCLEHOME ?= ../build-pi/circle
KERN = gemeinsam
OBJS = main.o kernel.o netzdienste.o bruecke.o web.o draht.o crypto.o x25519.o
EXTRAINCLUDE += -I ersatz -I $(KERN)/include -I $(CIRCLEHOME)/addon
LIBS = $(CIRCLEHOME)/addon/fatfs/libfatfs.a $(CIRCLEHOME)/addon/SDCard/libsdcard.a $(CIRCLEHOME)/lib/net/libnet.a $(CIRCLEHOME)/lib/sched/libsched.a \
	$(CIRCLEHOME)/lib/usb/libusb.a $(CIRCLEHOME)/lib/input/libinput.a $(CIRCLEHOME)/lib/fs/libfs.a $(CIRCLEHOME)/lib/libcircle.a
ifeq ($(EMULATOR),1)
DEFINE += -DTAFFLYN_EMULATOR
else
LIBS := $(CIRCLEHOME)/addon/wlan/hostap/wpa_supplicant/libwpa_supplicant.a $(CIRCLEHOME)/addon/wlan/libwlan.a $(LIBS)
endif
OPTIMIZE = -O2
include $(CIRCLEHOME)/Rules.mk
web.o: seite.h
seite.h: seite.html
	@printf 'static const char kSeite[] = R"SEITE(' > $@; cat $< >> $@; printf ')SEITE";\n' >> $@
%.o: $(KERN)/src/%.cpp
	@echo "  CPP   $@"
	@$(CPP) $(CPPFLAGS) -c -o $@ $<
