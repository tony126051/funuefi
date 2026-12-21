#ifndef FUNUEFI_CONFIG_H
#define FUNUEFI_CONFIG_H

#include <Uefi.h>
#include <Protocol/SimpleFileSystem.h>

#define FUNUEFI_DEFAULT_TIMEOUT  5
#define FUNUEFI_DEFAULT_ID_SIZE  64
#define FUNUEFI_MAX_ENTRIES      8
#define FUNUEFI_ID_SIZE          32
#define FUNUEFI_TITLE_SIZE       64
#define FUNUEFI_LOADER_SIZE      16
#define FUNUEFI_PATH_SIZE       128
#define FUNUEFI_OPTIONS_SIZE    128
#define FUNUEFI_BOOTARG_SIZE     16

typedef struct {
  CHAR16  Id[FUNUEFI_ID_SIZE];
  CHAR16  Title[FUNUEFI_TITLE_SIZE];
  CHAR16  Loader[FUNUEFI_LOADER_SIZE];
  CHAR16  Path[FUNUEFI_PATH_SIZE];
  CHAR16  Options[FUNUEFI_OPTIONS_SIZE];
  CHAR16  BootArg[FUNUEFI_BOOTARG_SIZE];
  UINT64  LoadOffset;
} FUNUEFI_CONFIG_ENTRY;

typedef struct {
  UINTN                TimeoutSeconds;
  CHAR16               DefaultId[FUNUEFI_DEFAULT_ID_SIZE];
  UINTN                EntryCount;
  FUNUEFI_CONFIG_ENTRY Entries[FUNUEFI_MAX_ENTRIES];
} FUNUEFI_CONFIG;

VOID
FunConfigDefaults (
  OUT FUNUEFI_CONFIG  *Config
  );

//
// Parse a loader.conf:
//
//   timeout = 3          # seconds, 0 disables the countdown
//   default = linux      # entry id (or numeric index)
//
//   [entry]
//   id = linux
//   title = Linux kernel
//   loader = linux       # backend: linux | elf
//   path = \kernel\vmlinuz
//   options = console=ttyS0
//   bootarg = bootinfo   # ELF backend argument: bootinfo | fdt
//   load_offset = 0xffff000000000000  # ELF: subtract from segment and entry
//                                    # addresses (high-half kernels loaded
//                                    # at their physical addresses)
//
// Unknown keys and malformed lines are ignored. Entries without an id or a
// path are dropped.
//
EFI_STATUS
FunLoadConfig (
  IN EFI_FILE_PROTOCOL  *Root,
  IN CONST CHAR16       *Path,
  OUT FUNUEFI_CONFIG    *Config
  );

#endif
