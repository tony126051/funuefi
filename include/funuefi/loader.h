#ifndef FUNUEFI_LOADER_H
#define FUNUEFI_LOADER_H

#include <Uefi.h>
#include <funuefi/config.h>

//
// Boot the given entry through the backend named by Entry->Loader.
//
EFI_STATUS
FunBootEntry (
  IN EFI_FILE_PROTOCOL          *Root,
  IN CONST FUNUEFI_CONFIG_ENTRY *Entry
  );

//
// Load a Linux kernel (EFI stub) from the ESP and start it.
//
EFI_STATUS
FunBootLinux (
  IN EFI_FILE_PROTOCOL          *Root,
  IN CONST FUNUEFI_CONFIG_ENTRY *Entry
  );

//
// Load an ELF64 executable, exit boot services and jump to its entry point.
// The entry point receives a FUNUEFI_BOOT_INFO pointer (RDI on x86_64,
// X0 on AArch64).
//
EFI_STATUS
FunBootElf (
  IN EFI_FILE_PROTOCOL          *Root,
  IN CONST FUNUEFI_CONFIG_ENTRY *Entry
  );

#endif
