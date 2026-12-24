# Top-level Makefile for Linksys NAS200 Updated Firmware (Linux 6.12 LTS)
BUILDROOT_VER := 2026.02.3
BUILDROOT_DIR := $(CURDIR)/buildroot
EXTERNAL_DIR  := $(CURDIR)/br2-nas200
OUTPUT_DIR    := $(CURDIR)/output
DL_DIR        := $(CURDIR)/dl
CONTAINER_IMG := nas200-builder
CONTAINER_RUN := $(shell which podman 2>/dev/null || which docker 2>/dev/null)
NPROC         := $(shell nproc 2>/dev/null || echo 4)

ifdef CONTAINER_RUN
RUN_IN_ENV = $(CONTAINER_RUN) run --rm -e FORCE_UNSAFE_CONFIGURE=1 -v "$(CURDIR):/work:Z" -w /work $(CONTAINER_IMG)
BR2_MAKE   = $(RUN_IN_ENV) make -C /work/buildroot O=/work/output BR2_EXTERNAL=/work/br2-nas200 BR2_DL_DIR=/work/dl BR2_JLEVEL=$(NPROC)
else
RUN_IN_ENV =
BR2_MAKE   = make -C $(BUILDROOT_DIR) O=$(OUTPUT_DIR) BR2_EXTERNAL=$(EXTERNAL_DIR) BR2_DL_DIR=$(DL_DIR) BR2_JLEVEL=$(NPROC)
endif

.PHONY: all builder buildroot defconfig image verify qemu-test selftest menuconfig linux-menuconfig clean distclean

all: image

builder:
ifdef CONTAINER_RUN
	$(CONTAINER_RUN) build -t $(CONTAINER_IMG) -f Containerfile .
endif

buildroot:
	@if [ ! -d "$(BUILDROOT_DIR)" ]; then \
		mkdir -p "$(DL_DIR)"; \
		curl -fL -o "$(DL_DIR)/buildroot-$(BUILDROOT_VER).tar.xz" \
			"https://buildroot.org/downloads/buildroot-$(BUILDROOT_VER).tar.xz"; \
		tar -xf "$(DL_DIR)/buildroot-$(BUILDROOT_VER).tar.xz" -C "$(CURDIR)"; \
		mv "$(CURDIR)/buildroot-$(BUILDROOT_VER)" "$(BUILDROOT_DIR)"; \
	fi

defconfig: buildroot
	@mkdir -p "$(OUTPUT_DIR)" "$(DL_DIR)"
	$(BR2_MAKE) linksys_nas200_defconfig

image: defconfig
	$(BR2_MAKE)
	@echo ""
	@echo "================================================================="
	@echo "Build complete: $(OUTPUT_DIR)/images/nas200-updated.bin"
	@echo "================================================================="

verify:
	python3 "$(EXTERNAL_DIR)/board/linksys/nas200/mkimage-nas200.py" verify \
		"$(OUTPUT_DIR)/images/nas200-updated.bin" \
		--pid "$(CURDIR)/nasi200-164/nasi200/images/nd51.pid"

qemu-test:
	@echo "Booting Linksys NAS200 image in QEMU (i486, 32 MiB RAM, SSH->2222, Web->8080)..."
	@echo "Press Ctrl-A X to exit QEMU."
	$(RUN_IN_ENV) qemu-system-i386 \
		-cpu 486 -m 32 -nographic \
		-kernel /work/output/images/bzImage \
		-drive file=/work/output/images/rootfs.squashfs,format=raw,if=ide,snapshot=on \
		-append "console=ttyS0,38400 root=/dev/sda rootfstype=squashfs ro" \
		-netdev user,id=net0,hostfwd=tcp::2222-:22,hostfwd=tcp::8080-:80 \
		-device e1000,netdev=net0

selftest:
	@echo "Running live QEMU (i486, 32 MiB RAM) security & functional selftest..."
	$(RUN_IN_ENV) python3 /work/scripts/qemu-selftest.py

menuconfig: defconfig
	$(CONTAINER_RUN) run --rm -it -v "$(CURDIR):/work:Z" -w /work $(CONTAINER_IMG) \
		make -C /work/buildroot O=/work/output BR2_EXTERNAL=/work/br2-nas200 BR2_DL_DIR=/work/dl menuconfig

linux-menuconfig: defconfig
	$(CONTAINER_RUN) run --rm -it -v "$(CURDIR):/work:Z" -w /work $(CONTAINER_IMG) \
		make -C /work/buildroot O=/work/output BR2_EXTERNAL=/work/br2-nas200 BR2_DL_DIR=/work/dl linux-menuconfig

clean:
	rm -rf "$(OUTPUT_DIR)"

distclean: clean
	rm -rf "$(BUILDROOT_DIR)" "$(DL_DIR)"
