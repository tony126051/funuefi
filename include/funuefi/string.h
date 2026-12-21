#ifndef FUNUEFI_STRING_H
#define FUNUEFI_STRING_H

#include <Uefi.h>

UINTN
FunStrLen (
  IN CONST CHAR16  *String
  );

BOOLEAN
FunStrEqual (
  IN CONST CHAR16  *A,
  IN CONST CHAR16  *B
  );

VOID
FunStrCopy (
  OUT CHAR16       *Dest,
  IN CONST CHAR16  *Source,
  IN UINTN          DestSize
  );

#endif
