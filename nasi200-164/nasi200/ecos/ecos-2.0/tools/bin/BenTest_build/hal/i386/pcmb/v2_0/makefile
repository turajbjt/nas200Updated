# eCos makefile

# This is a generated file - do not edit

export REPOSITORY := /opt/ecos/ecos-2.0/packages
export PREFIX := /opt/ecos/ecos-2.0/tools/bin/BenTest_install
export COMMAND_PREFIX := i386-elf-
export CC := $(COMMAND_PREFIX)gcc
export OBJCOPY := $(COMMAND_PREFIX)objcopy
export HOST := UNIX
export AR := $(COMMAND_PREFIX)ar

PACKAGE := hal/i386/pcmb/v2_0
OBJECT_PREFIX := hal_i386_pcmb
CFLAGS := -Wall -Wpointer-arith -Wstrict-prototypes -Winline -Wundef -Woverloaded-virtual -g -O2 -ffunction-sections -fdata-sections -fno-rtti -fno-exceptions -fvtable-gc -finit-priority
LDFLAGS := -g -nostdlib -Wl,--gc-sections -Wl,-static
VPATH := $(REPOSITORY)/$(PACKAGE)
INCLUDE_PATH := $(INCLUDE_PATH) -I$(PREFIX)/include $(foreach dir,$(VPATH),-I$(dir) -I$(dir)/src -I$(dir)/tests) -I.
MLT := $(wildcard $(REPOSITORY)/$(PACKAGE)/include/pkgconf/mlt*.ldi $(REPOSITORY)/$(PACKAGE)/include/pkgconf/mlt*.h)
TESTS := 

build: headers libtarget.a.stamp

LIBRARY := libtarget.a
COMPILE := src/pcmb_misc.c src/pcmb_serial.c src/pcmb_screen.c
OBJECTS := $(COMPILE:.cxx=.o.d)
OBJECTS := $(OBJECTS:.c=.o.d)
OBJECTS := $(OBJECTS:.S=.o.d)

$(LIBRARY).stamp: $(OBJECTS)
	$(AR) rcs $(PREFIX)/lib/$(@:.stamp=) $(foreach obj,$?,$(dir $(obj))$(OBJECT_PREFIX)_$(notdir $(obj:.o.d=.o)))
	@cat $^ > $(@:.stamp=.deps)
	@touch $@

headers: mlt_headers $(PREFIX)/include/cyg/hal/pcmb.inc $(PREFIX)/include/cyg/hal/pcmb_intr.h $(PREFIX)/include/cyg/hal/pcmb_io.h $(PREFIX)/include/cyg/hal/pcmb_serial.h $(PREFIX)/include/cyg/hal/pcmb_serial.h.orig

$(PREFIX)/include/cyg/hal/pcmb.inc: $(REPOSITORY)/$(PACKAGE)/include/pcmb.inc
	@mkdir -p $(dir $@)
	@cp $< $@
	@chmod u+w $@

$(PREFIX)/include/cyg/hal/pcmb_intr.h: $(REPOSITORY)/$(PACKAGE)/include/pcmb_intr.h
	@mkdir -p $(dir $@)
	@cp $< $@
	@chmod u+w $@

$(PREFIX)/include/cyg/hal/pcmb_io.h: $(REPOSITORY)/$(PACKAGE)/include/pcmb_io.h
	@mkdir -p $(dir $@)
	@cp $< $@
	@chmod u+w $@

$(PREFIX)/include/cyg/hal/pcmb_serial.h: $(REPOSITORY)/$(PACKAGE)/include/pcmb_serial.h
	@mkdir -p $(dir $@)
	@cp $< $@
	@chmod u+w $@

$(PREFIX)/include/cyg/hal/pcmb_serial.h.orig: $(REPOSITORY)/$(PACKAGE)/include/pcmb_serial.h.orig
	@mkdir -p $(dir $@)
	@cp $< $@
	@chmod u+w $@

include $(REPOSITORY)/pkgconf/rules.mak

