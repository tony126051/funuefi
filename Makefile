# funuefi - cross-architecture UEFI bootloader
#
# M1: minimal UEFI application for x86_64 and AArch64.
# M3: UEFI service layer (console, memory, file system, events).
#
# Usage:
#   make headers   # fetch EDK2 MdePkg headers (once)
#   make           # build both architectures
#   make esp       # stage binaries and loader.conf into qemu/esp
#   make test      # boot both architectures in QEMU and check the output
#   make ai-demo   # funuefi -> AeroTensor-G1 ArceOS -> NPU GEMM (AArch64)
#   make lint      # shellcheck the scripts (skipped if not installed)

CLANG     ?= clang
LLD_LINK  ?= lld-link
LD_LLD    ?= ld.lld
EDK2      ?= third_party/edk2
BUILD     ?= build
OBJ       := $(BUILD)/obj
GEN       := $(BUILD)/gen
ESP_DIR   := qemu/esp

# AeroTensor-G1 ArceOS checkout used by `make ai-demo`.
AEROTENSOR_ARCEOS ?= $(abspath ../aerotensorg1/arceos)
AI_GEMM_ELF       := $(AEROTENSOR_ARCEOS)/examples/ai-gemm-demo/ai-gemm-demo_aarch64-qemu-virt.elf

VERSION   ?= 0.1.0
GIT_REV   := $(shell git rev-parse --short HEAD 2>/dev/null || echo unknown)
QEMU_DISPLAY ?= gtk

EDK2_INCLUDE   := $(EDK2)/MdePkg/Include
VERSION_HEADER := $(GEN)/funuefi/version.h

CFLAGS_COMMON := -std=c17 -ffreestanding -fno-builtin -fno-stack-protector \
                 -fshort-wchar -fno-unwind-tables -fno-asynchronous-unwind-tables \
                 -Wall -Wextra -Werror -Iinclude -I$(GEN) -I$(EDK2_INCLUDE)

X64_CFLAGS := --target=x86_64-unknown-windows-gnu -I$(EDK2_INCLUDE)/X64 \
              -mno-red-zone -mno-stack-arg-probe
A64_CFLAGS := --target=aarch64-unknown-windows-gnu -I$(EDK2_INCLUDE)/AArch64 \
              -mgeneral-regs-only -mno-outline-atomics

LDFLAGS_COMMON := /nologo /nodefaultlib /subsystem:efi_application /entry:uefi_entry
X64_LDFLAGS    := /machine:amd64
A64_LDFLAGS    := /machine:arm64

LIB_SRCS := src/lib/mem.c src/lib/uefi.c src/lib/console.c src/lib/file.c \
            src/lib/event.c src/lib/string.c src/lib/guids.c
LOADER_SRCS := src/loader/config.c src/loader/menu.c src/loader/loader.c \
               src/loader/linux_efi.c src/loader/elf_boot.c src/loader/multiboot.c

COMMON_SRCS := $(LIB_SRCS) $(LOADER_SRCS)

X64_OBJS := $(OBJ)/x86_64/main.o \
            $(patsubst src/%.c,$(OBJ)/x86_64/%.o,$(COMMON_SRCS)) \
            $(OBJ)/x86_64/arch/x86_64/entry.o \
            $(OBJ)/x86_64/arch/x86_64/jump.o \
            $(OBJ)/x86_64/arch/x86_64/multiboot.o
A64_OBJS := $(OBJ)/aarch64/main.o \
            $(patsubst src/%.c,$(OBJ)/aarch64/%.o,$(COMMON_SRCS)) \
            $(OBJ)/aarch64/arch/aarch64/entry.o \
            $(OBJ)/aarch64/arch/aarch64/jump.o

.PHONY: all x86_64 aarch64 headers esp test test-x86_64 test-aarch64 \
        test-linux-x86_64 test-linux-aarch64 test-elf-x86_64 test-elf-aarch64 \
        ai-demo ai-demo-image ai-demo-hw ai-irq-demo ai-irq-image npu-qemu run run-x86_64 run-aarch64 lint clean FORCE

# Tests share qemu/esp, so they must not run concurrently.
.NOTPARALLEL:

all: x86_64 aarch64

x86_64: $(BUILD)/BOOTX64.EFI

aarch64: $(BUILD)/BOOTAA64.EFI

$(VERSION_HEADER): FORCE
	@mkdir -p $(@D)
	@{ \
		echo '#ifndef FUNUEFI_VERSION_H'; \
		echo '#define FUNUEFI_VERSION_H'; \
		echo '#define FUNUEFI_VERSION "$(VERSION)"'; \
		echo '#define FUNUEFI_GIT_REV "$(GIT_REV)"'; \
		echo '#endif'; \
	} > $@.tmp
	@cmp -s $@.tmp $@ || mv $@.tmp $@
	@rm -f $@.tmp

FORCE:

$(OBJ)/x86_64/main.o $(OBJ)/aarch64/main.o: $(VERSION_HEADER)

$(BUILD)/BOOTX64.EFI: $(X64_OBJS)
	@mkdir -p $(@D)
	$(LLD_LINK) $(LDFLAGS_COMMON) $(X64_LDFLAGS) /out:$@ $^

$(BUILD)/BOOTAA64.EFI: $(A64_OBJS)
	@mkdir -p $(@D)
	$(LLD_LINK) $(LDFLAGS_COMMON) $(A64_LDFLAGS) /out:$@ $^

$(OBJ)/x86_64/%.o: src/%.c
	@mkdir -p $(@D)
	$(CLANG) $(CFLAGS_COMMON) $(X64_CFLAGS) -c $< -o $@

$(OBJ)/x86_64/%.o: src/%.S
	@mkdir -p $(@D)
	$(CLANG) -I$(EDK2_INCLUDE) $(X64_CFLAGS) -c $< -o $@

$(OBJ)/aarch64/%.o: src/%.c
	@mkdir -p $(@D)
	$(CLANG) $(CFLAGS_COMMON) $(A64_CFLAGS) -c $< -o $@

$(OBJ)/aarch64/%.o: src/%.S
	@mkdir -p $(@D)
	$(CLANG) -I$(EDK2_INCLUDE) $(A64_CFLAGS) -c $< -o $@

# Test kernel stub: a second UEFI application used as the payload for the
# Linux EFI stub backend during automated tests.
X64_STUB_OBJS := $(OBJ)/x86_64/test/kernel_stub.o $(OBJ)/x86_64/arch/x86_64/entry.o
A64_STUB_OBJS := $(OBJ)/aarch64/test/kernel_stub.o $(OBJ)/aarch64/arch/aarch64/entry.o

$(OBJ)/x86_64/test/kernel_stub.o: test/kernel_stub.c
	@mkdir -p $(@D)
	$(CLANG) $(CFLAGS_COMMON) $(X64_CFLAGS) -c $< -o $@

$(OBJ)/aarch64/test/kernel_stub.o: test/kernel_stub.c
	@mkdir -p $(@D)
	$(CLANG) $(CFLAGS_COMMON) $(A64_CFLAGS) -c $< -o $@

$(BUILD)/kernel_stub_x86_64.efi: $(X64_STUB_OBJS)
	@mkdir -p $(@D)
	$(LLD_LINK) $(LDFLAGS_COMMON) $(X64_LDFLAGS) /out:$@ $^

$(BUILD)/kernel_stub_aarch64.efi: $(A64_STUB_OBJS)
	@mkdir -p $(@D)
	$(LLD_LINK) $(LDFLAGS_COMMON) $(A64_LDFLAGS) /out:$@ $^

# Bare-metal test OS payload for the ELF backend.
$(OBJ)/x86_64/test/test_os.o: test/test_os.c include/funuefi/bootinfo.h
	@mkdir -p $(@D)
	$(CLANG) --target=x86_64-unknown-none-elf -ffreestanding -fno-builtin \
		-fno-stack-protector -fno-pic -fno-pie -mno-red-zone -Iinclude \
		-c $< -o $@

$(OBJ)/aarch64/test/test_os.o: test/test_os.c include/funuefi/bootinfo.h
	@mkdir -p $(@D)
	$(CLANG) --target=aarch64-unknown-none-elf -ffreestanding -fno-builtin \
		-fno-stack-protector -fno-pic -fno-pie -mgeneral-regs-only -Iinclude \
		-c $< -o $@

$(BUILD)/test_os_x86_64.elf: $(OBJ)/x86_64/test/test_os.o test/test_os_x86_64.ld
	@mkdir -p $(@D)
	$(LD_LLD) -T test/test_os_x86_64.ld --build-id=none -o $@ $<

$(BUILD)/test_os_aarch64.elf: $(OBJ)/aarch64/test/test_os.o test/test_os_aarch64.ld
	@mkdir -p $(@D)
	$(LD_LLD) -T test/test_os_aarch64.ld --build-id=none -o $@ $<

$(ESP_DIR)/EFI/BOOT/BOOTX64.EFI: $(BUILD)/BOOTX64.EFI
	@mkdir -p $(@D)
	cp $< $@

$(ESP_DIR)/EFI/BOOT/BOOTAA64.EFI: $(BUILD)/BOOTAA64.EFI
	@mkdir -p $(@D)
	cp $< $@

$(ESP_DIR)/loader/loader.conf: assets/loader/loader.conf
	@mkdir -p $(@D)
	cp $< $@

esp: $(ESP_DIR)/EFI/BOOT/BOOTX64.EFI $(ESP_DIR)/EFI/BOOT/BOOTAA64.EFI \
     $(ESP_DIR)/loader/loader.conf

test-x86_64: test-linux-x86_64 test-elf-x86_64

test-aarch64: test-linux-aarch64 test-elf-aarch64

test-linux-x86_64: $(ESP_DIR)/EFI/BOOT/BOOTX64.EFI $(BUILD)/kernel_stub_x86_64.efi
	@mkdir -p $(ESP_DIR)/kernel $(ESP_DIR)/loader
	cp $(BUILD)/kernel_stub_x86_64.efi $(ESP_DIR)/kernel/vmlinuz
	cp assets/loader/loader.conf $(ESP_DIR)/loader/loader.conf
	./ci/smoke-test.sh x86_64 linux

test-linux-aarch64: $(ESP_DIR)/EFI/BOOT/BOOTAA64.EFI $(BUILD)/kernel_stub_aarch64.efi
	@mkdir -p $(ESP_DIR)/kernel $(ESP_DIR)/loader
	cp $(BUILD)/kernel_stub_aarch64.efi $(ESP_DIR)/kernel/vmlinuz
	cp assets/loader/loader.conf $(ESP_DIR)/loader/loader.conf
	./ci/smoke-test.sh aarch64 linux

test-elf-x86_64: $(ESP_DIR)/EFI/BOOT/BOOTX64.EFI $(BUILD)/test_os_x86_64.elf
	@mkdir -p $(ESP_DIR)/kernel $(ESP_DIR)/loader
	cp $(BUILD)/test_os_x86_64.elf $(ESP_DIR)/kernel/testos.elf
	cp assets/test/loader-elf.conf $(ESP_DIR)/loader/loader.conf
	./ci/smoke-test.sh x86_64 elf

test-elf-aarch64: $(ESP_DIR)/EFI/BOOT/BOOTAA64.EFI $(BUILD)/test_os_aarch64.elf
	@mkdir -p $(ESP_DIR)/kernel $(ESP_DIR)/loader
	cp $(BUILD)/test_os_aarch64.elf $(ESP_DIR)/kernel/testos.elf
	cp assets/test/loader-elf.conf $(ESP_DIR)/loader/loader.conf
	./ci/smoke-test.sh aarch64 elf

test: test-x86_64 test-aarch64

# End-to-end AI demo: funuefi -> AeroTensor-G1 ArceOS -> NPU GEMM (AArch64).
# Requires the AeroTensor-G1 ArceOS checkout (AEROTENSOR_ARCEOS).
ai-demo-image: $(ESP_DIR)/EFI/BOOT/BOOTAA64.EFI
	@test -d "$(AEROTENSOR_ARCEOS)" || { \
	  echo "ai-demo: AeroTensor ArceOS checkout not found: $(AEROTENSOR_ARCEOS)"; \
	  echo "         set AEROTENSOR_ARCEOS=/path/to/aerotensorg1/arceos"; \
	  exit 1; }
	$(MAKE) -C $(AEROTENSOR_ARCEOS) PWD=$(AEROTENSOR_ARCEOS) defconfig ARCH=aarch64
	$(MAKE) -C $(AEROTENSOR_ARCEOS) PWD=$(AEROTENSOR_ARCEOS) A=examples/ai-gemm-demo ARCH=aarch64 FEATURES=irq
	@mkdir -p $(ESP_DIR)/kernel $(ESP_DIR)/loader
	cp $(AI_GEMM_ELF) $(ESP_DIR)/kernel/aigemm.elf
	cp assets/test/loader-aigemm.conf $(ESP_DIR)/loader/loader.conf

ai-demo: ai-demo-image
	./ci/smoke-test.sh aarch64 aigemm

# Same demo, but with the AeroTensor NPU/HBU device attached. QEMU_NPU must
# point to a qemu-system-aarch64 built with hw/misc/aerotensor_soc.c.
QEMU_NPU ?=
ai-demo-hw: ai-demo-image
	@test -x "$(QEMU_NPU)" || { \
	  echo "ai-demo-hw: QEMU_NPU is not an executable: '$(QEMU_NPU)'"; \
	  echo "             set QEMU_NPU=/path/to/qemu-system-aarch64 (with aerotensor-soc)"; \
	  exit 1; }
	QEMU_ARGS="-device aerotensor-soc,addr=0x20000000" \
	  PATH="$(dir $(QEMU_NPU)):$(PATH)" \
	  ./ci/smoke-test.sh aarch64 aigemm-hw

# HBU interrupt demo: the NPU device raises GIC SPIs and the guest handles
# them. Requires QEMU_NPU (see npu-qemu).
ai-irq-image: $(ESP_DIR)/EFI/BOOT/BOOTAA64.EFI
	@test -d "$(AEROTENSOR_ARCEOS)" || { \
	  echo "ai-irq-demo: AeroTensor ArceOS checkout not found: $(AEROTENSOR_ARCEOS)"; \
	  exit 1; }
	$(MAKE) -C $(AEROTENSOR_ARCEOS) PWD=$(AEROTENSOR_ARCEOS) defconfig ARCH=aarch64
	$(MAKE) -C $(AEROTENSOR_ARCEOS) PWD=$(AEROTENSOR_ARCEOS) \
	  A=examples/ai-npu-irq-demo ARCH=aarch64 FEATURES=irq
	@mkdir -p $(ESP_DIR)/kernel $(ESP_DIR)/loader
	cp $(AEROTENSOR_ARCEOS)/examples/ai-npu-irq-demo/ai-npu-irq-demo_aarch64-qemu-virt.elf \
	  $(ESP_DIR)/kernel/npuirq.elf
	cp assets/test/loader-npuirq.conf $(ESP_DIR)/loader/loader.conf

ai-irq-demo: ai-irq-image
	@test -x "$(QEMU_NPU)" || { \
	  echo "ai-irq-demo: QEMU_NPU is not an executable: '$(QEMU_NPU)'"; \
	  exit 1; }
	QEMU_ARGS="-device aerotensor-soc,addr=0x20000000" \
	  PATH="$(dir $(QEMU_NPU)):$(PATH)" \
	  ./ci/smoke-test.sh aarch64 npuirq

# Build qemu-system-aarch64 with the AeroTensor NPU/HBU device model.
# The binary ends up in build/qemu-npu/qemu-src/build/qemu-system-aarch64.
npu-qemu:
	./scripts/build-npu-qemu.sh

run-x86_64: $(ESP_DIR)/EFI/BOOT/BOOTX64.EFI $(ESP_DIR)/loader/loader.conf
	QEMU_DISPLAY=$(QEMU_DISPLAY) ./qemu/run-x86_64.sh -no-shutdown

run-aarch64: $(ESP_DIR)/EFI/BOOT/BOOTAA64.EFI $(ESP_DIR)/loader/loader.conf
	QEMU_DISPLAY=$(QEMU_DISPLAY) ./qemu/run-aarch64.sh -no-shutdown

run: run-x86_64

lint:
	@if command -v shellcheck >/dev/null 2>&1; then \
		shellcheck qemu/*.sh ci/*.sh; \
	else \
		echo "SKIP: shellcheck is not installed"; \
	fi

headers:
	@if [ ! -d "$(EDK2_INCLUDE)" ]; then \
		mkdir -p third_party; \
		git clone --depth 1 --filter=blob:none --sparse \
			https://github.com/tianocore/edk2 $(EDK2); \
		git -C $(EDK2) sparse-checkout set MdePkg/Include; \
	fi

clean:
	rm -rf $(BUILD) $(ESP_DIR)
