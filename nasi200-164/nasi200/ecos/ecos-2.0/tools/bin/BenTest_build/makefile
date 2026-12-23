# eCos makefile

# This is a generated file - do not edit

export REPOSITORY := /opt/ecos/ecos-2.0/packages
export HOST := UNIX
export PREFIX := /opt/ecos/ecos-2.0/tools/bin/BenTest_install
export COMMAND_PREFIX := i386-elf-
export CC := $(COMMAND_PREFIX)gcc
export OBJCOPY := $(COMMAND_PREFIX)objcopy
export AR := $(COMMAND_PREFIX)ar

.PHONY: default build clean tests headers

build: headers $(PREFIX)/include/pkgconf/ecos.mak
	$(MAKE) -r -C services/memalloc/common/v2_0 heapgeninc.tcl
	$(MAKE) -r -C services/memalloc/common/v2_0 heaps.cxx
	$(MAKE) -r -C hal/i386/arch/v2_0 $@
	$(MAKE) -r -C hal/i386/generic/v2_0 $@
	$(MAKE) -r -C hal/i386/pc/v2_0 $@
	$(MAKE) -r -C hal/i386/pcmb/v2_0 $@
	$(MAKE) -r -C io/pci/v2_0 $@
	$(MAKE) -r -C hal/common/v2_0 $@
	$(MAKE) -r -C infra/v2_0 $@
	$(MAKE) -r -C redboot/v2_0 $@
	$(MAKE) -r -C isoinfra/v2_0 $@
	$(MAKE) -r -C language/c/libc/string/v2_0 $@
	$(MAKE) -r -C net/ns/dns/v2_0 $@
	$(MAKE) -r -C services/crc/v2_0 $@
	$(MAKE) -r -C io/eth/v2_0 $@
	$(MAKE) -r -C devs/eth/i386/pc/r6040/v2_0 $@
	$(MAKE) -r -C devs/eth/rdc/r6040/v2_0 $@
	$(MAKE) -r -C services/memalloc/common/v2_0 $@
	$(MAKE) -r -C language/c/libc/common/v2_0 $@
	$(MAKE) -r -C hal/common/v2_0 $(PREFIX)/lib/extras.o
	$(MAKE) -r -C hal/i386/arch/v2_0 $(PREFIX)/lib/vectors.o
	$(MAKE) -r -C hal/i386/arch/v2_0 $(PREFIX)/lib/target.ld
	$(MAKE) -r -C hal/i386/pc/v2_0 $(PREFIX)/lib/romboot.ld
	$(MAKE) -r -C hal/i386/pc/v2_0 $(PREFIX)/bin/romboot.elf
	$(MAKE) -r -C redboot/v2_0 $(PREFIX)/bin/redboot.elf
	$(MAKE) -r -C hal/i386/pc/v2_0 $(PREFIX)/bin/redboot.bin
	@echo $@ finished

clean:
	$(MAKE) -r -C hal/i386/arch/v2_0 $@
	$(MAKE) -r -C hal/i386/generic/v2_0 $@
	$(MAKE) -r -C hal/i386/pc/v2_0 $@
	$(MAKE) -r -C hal/i386/pcmb/v2_0 $@
	$(MAKE) -r -C io/pci/v2_0 $@
	$(MAKE) -r -C hal/common/v2_0 $@
	$(MAKE) -r -C infra/v2_0 $@
	$(MAKE) -r -C redboot/v2_0 $@
	$(MAKE) -r -C isoinfra/v2_0 $@
	$(MAKE) -r -C language/c/libc/string/v2_0 $@
	$(MAKE) -r -C net/ns/dns/v2_0 $@
	$(MAKE) -r -C services/crc/v2_0 $@
	$(MAKE) -r -C io/eth/v2_0 $@
	$(MAKE) -r -C devs/eth/i386/pc/r6040/v2_0 $@
	$(MAKE) -r -C devs/eth/rdc/r6040/v2_0 $@
	$(MAKE) -r -C services/memalloc/common/v2_0 $@
	$(MAKE) -r -C language/c/libc/common/v2_0 $@
	@echo $@ finished

tests: build
	$(MAKE) -r -C hal/i386/arch/v2_0 $@
	$(MAKE) -r -C hal/i386/generic/v2_0 $@
	$(MAKE) -r -C hal/i386/pc/v2_0 $@
	$(MAKE) -r -C hal/i386/pcmb/v2_0 $@
	$(MAKE) -r -C io/pci/v2_0 $@
	$(MAKE) -r -C hal/common/v2_0 $@
	$(MAKE) -r -C infra/v2_0 $@
	$(MAKE) -r -C redboot/v2_0 $@
	$(MAKE) -r -C isoinfra/v2_0 $@
	$(MAKE) -r -C language/c/libc/string/v2_0 $@
	$(MAKE) -r -C net/ns/dns/v2_0 $@
	$(MAKE) -r -C services/crc/v2_0 $@
	$(MAKE) -r -C io/eth/v2_0 $@
	$(MAKE) -r -C devs/eth/i386/pc/r6040/v2_0 $@
	$(MAKE) -r -C devs/eth/rdc/r6040/v2_0 $@
	$(MAKE) -r -C services/memalloc/common/v2_0 $@
	$(MAKE) -r -C language/c/libc/common/v2_0 $@
	@echo $@ finished

headers:
	$(MAKE) -r -C hal/i386/arch/v2_0 $@
	$(MAKE) -r -C hal/i386/generic/v2_0 $@
	$(MAKE) -r -C hal/i386/pc/v2_0 $@
	$(MAKE) -r -C hal/i386/pcmb/v2_0 $@
	$(MAKE) -r -C io/pci/v2_0 $@
	$(MAKE) -r -C hal/common/v2_0 $@
	$(MAKE) -r -C infra/v2_0 $@
	$(MAKE) -r -C redboot/v2_0 $@
	$(MAKE) -r -C isoinfra/v2_0 $@
	$(MAKE) -r -C language/c/libc/string/v2_0 $@
	$(MAKE) -r -C net/ns/dns/v2_0 $@
	$(MAKE) -r -C services/crc/v2_0 $@
	$(MAKE) -r -C io/eth/v2_0 $@
	$(MAKE) -r -C devs/eth/i386/pc/r6040/v2_0 $@
	$(MAKE) -r -C devs/eth/rdc/r6040/v2_0 $@
	$(MAKE) -r -C services/memalloc/common/v2_0 $@
	$(MAKE) -r -C language/c/libc/common/v2_0 $@
	@echo $@ finished

$(PREFIX)/include/pkgconf/ecos.mak: makefile
	@echo 'ECOS_GLOBAL_CFLAGS = -Wall -Wpointer-arith -Wstrict-prototypes -Winline -Wundef -Woverloaded-virtual -g -O2 -ffunction-sections -fdata-sections -fno-rtti -fno-exceptions -fvtable-gc -finit-priority' > $@
	@echo 'ECOS_GLOBAL_LDFLAGS = -g -nostdlib -Wl,--gc-sections -Wl,-static' >> $@
	@echo 'ECOS_COMMAND_PREFIX = $(COMMAND_PREFIX)' >> $@

