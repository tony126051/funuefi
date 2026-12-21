#ifndef FUNUEFI_EVENT_H
#define FUNUEFI_EVENT_H

#include <Uefi.h>

VOID
FunStall (
  IN UINTN  Microseconds
  );

BOOLEAN
FunReadKey (
  OUT EFI_INPUT_KEY  *Key
  );

//
// Wait for a key press. TimeoutMicroseconds == 0 waits forever.
// Returns EFI_TIMEOUT when the timeout expires.
//
EFI_STATUS
FunWaitForKey (
  IN UINTN          TimeoutMicroseconds,
  OUT EFI_INPUT_KEY *Key
  );

#endif
