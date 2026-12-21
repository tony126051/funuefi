#ifndef FUNUEFI_CONSOLE_H
#define FUNUEFI_CONSOLE_H

#include <Uefi.h>

//
// Minimal console output on top of ConOut.
//
// Integer conversions (%d, %u, %x, %X) read a full UEFI-native word
// (INTN / UINTN), so cast arguments to those types at the call site.
// Supported conversions: %s (CHAR16 *), %a (CHAR8 *), %c (int),
// %d (INTN), %u (UINTN), %x / %X (UINTN), %p (VOID *), %%.
//

VOID
FunConsoleClear (
  VOID
  );

VOID
FunConsoleSetCursor (
  IN UINTN  Column,
  IN UINTN  Row
  );

VOID
FunPrint (
  IN CONST CHAR16  *Format,
  ...
  );

#endif
