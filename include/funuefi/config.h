#ifndef FUNUEFI_CONFIG_H
#define FUNUEFI_CONFIG_H

#include <Uefi.h>
#include <Protocol/SimpleFileSystem.h>

#define FUNUEFI_DEFAULT_TIMEOUT  5
#define FUNUEFI_DEFAULT_ID_SIZE  64

typedef struct {
  UINTN   TimeoutSeconds;
  CHAR16  DefaultId[FUNUEFI_DEFAULT_ID_SIZE];
} FUNUEFI_CONFIG;

VOID
FunConfigDefaults (
  OUT FUNUEFI_CONFIG  *Config
  );

//
// Parse a simple key = value configuration file:
//   timeout = 3          # seconds, 0 disables the countdown
//   default = services   # entry id (or numeric index)
// Unknown keys and malformed lines are ignored.
//
EFI_STATUS
FunLoadConfig (
  IN EFI_FILE_PROTOCOL  *Root,
  IN CONST CHAR16       *Path,
  OUT FUNUEFI_CONFIG    *Config
  );

#endif
