#ifndef FUNUEFI_BOOTINFO_H
#define FUNUEFI_BOOTINFO_H

#include <stdint.h>

//
// Handoff structure passed to an OS entry point by the ELF backend.
//
// The structure itself lives in the loader image, which the UEFI memory map
// describes as EfiLoaderData: the OS must copy it (and the memory map) before
// reusing that memory.
//
#define FUNUEFI_BOOT_INFO_MAGIC    0x46554E46U  // "FUNF"
#define FUNUEFI_BOOT_INFO_VERSION  1U

typedef struct {
  uint32_t  Magic;
  uint32_t  Version;
  uint64_t  MemoryMap;                // EFI_MEMORY_DESCRIPTOR array
  uint64_t  MemoryMapSize;            // bytes
  uint64_t  MemoryMapDescriptorSize;  // bytes per descriptor
  uint32_t  MemoryMapDescriptorVersion;
  uint32_t  Reserved;
  uint64_t  AcpiRsdp;                 // 0 if not found
  uint64_t  Fdt;                      // device tree blob, 0 if not found
} FUNUEFI_BOOT_INFO;

#endif
