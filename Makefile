# funuefi - cross-architecture UEFI bootloader
#
# M1: build a minimal UEFI application for x86_64 and AArch64.
#
# Usage:
#   make headers      # fetch EDK2 MdePkg headers (once)
#   make              # build both architectures
#   make esp          # stage BOOTX64.EFI / BOOTAA64.EFI into qemu/esp
#   make test         # boot both architectures in QEMU and check output

CLANG     ?= clang
LLD_LINK  ?= lld-link
EDK2      ?= third_party/edk2
BUILD     ?= build
OBJ       := $(BUILD)/obj
ESP_DIR   := qemu/esp

EDK2_INCLUDE := $(EDK2)/MdePkg/Include

CFLAGS_COMMON := -std=c17 -ffreestanding -fno-builtin -fno-stack-protector \
                 -fshort-wchar -fno-unwind-tables -fno-asynchronous-unwind-tables \
                 -Wall -Wextra -Werror -I$(EDK2_INCLUDE)

X64_CFLAGS := --target=x86_64-unknown-windows-gnu -I$(EDK2_INCLUDE)/X64 \
              -mno-red-zone -mno-stack-arg-probe
A64_CFLAGS := --target=aarch64-unknown-windows-gnu -I$(EDK2_INCLUDE)/AArch64 \
              -mgeneral-regs-only -mno-outline-atomics

LDFLAGS_COMMON := /nologo /nodefaultlib /subsystem:efi_application /entry:uefi_entry
X64_LDFLAGS    := /machine:amd64
A64_LDFLAGS    := /machine:arm64

X64_OBJS := $(OBJ)/x86_64/main.o $(OBJ)/x86_64/lib/mem.o $(OBJ)/x86_64/arch/x86_64/entry.o
A64_OBJS := $(OBJ)/aarch64/main.o $(OBJ)/aarch64/lib/mem.o $(OBJ)/aarch64/arch/aarch64/entry.o

.PHONY: all x86_64 aarch64 headers esp test test-x86_64 test-aarch64 clean

all: x86_64 aarch64

x86_64: $(BUILD)/BOOTX64.EFI

aarch64: $(BUILD)/BOOTAA64.EFI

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

headers:
	@if [ ! -d "$(EDK2_INCLUDE)" ]; then \
		mkdir -p third_party; \
		git clone --depth 1 --filter=blob:none --sparse \
			https://github.com/tianocore/edk2 $(EDK2); \
		git -C $(EDK2) sparse-checkout set MdePkg/Include; \
	fi

esp: $(BUILD)/BOOTX64.EFI $(BUILD)/BOOTAA64.EFI
	@mkdir -p $(ESP_DIR)/EFI/BOOT
	cp $(BUILD)/BOOTX64.EFI $(ESP_DIR)/EFI/BOOT/BOOTX64.EFI
	cp $(BUILD)/BOOTAA64.EFI $(ESP_DIR)/EFI/BOOT/BOOTAA64.EFI

test-x86_64: $(BUILD)/BOOTX64.EFI
	@mkdir -p $(ESP_DIR)/EFI/BOOT
	cp $< $(ESP_DIR)/EFI/BOOT/BOOTX64.EFI
	./ci/smoke-test.sh x86_64

test-aarch64: $(BUILD)/BOOTAA64.EFI
	@mkdir -p $(ESP_DIR)/EFI/BOOT
	cp $< $(ESP_DIR)/EFI/BOOT/BOOTAA64.EFI
	./ci/smoke-test.sh aarch64

test: test-x86_64 test-aarch64

clean:
	rm -rf $(BUILD) $(ESP_DIR)/EFI
