#ifndef FUNUEFI_MULTIBOOT_H
#define FUNUEFI_MULTIBOOT_H

#include <Uefi.h>
#include <funuefi/bootinfo.h>

#if defined (MDE_CPU_X64)

//
// Multiboot1 handoff (x86_64). The target kernel is entered in 32-bit
// protected mode with EAX = 0x2BADB002 and EBX = multiboot info.
//
UINTN
FunMultibootInfoAddress (
  VOID
  );

BOOLEAN
FunMultibootAddressesValid (
  VOID
  );

VOID
FunBuildMultibootInfo (
  IN FUNUEFI_BOOT_INFO  *BootInfo,
  IN UINT64              ReservedStart,
  IN UINT64              ReservedEnd
  );

NORETURN
VOID
FunJumpToMultiboot (
  IN UINT32  Info,
  IN UINT32  Entry
  );

#endif

#endif
