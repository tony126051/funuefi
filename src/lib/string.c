/** @file
  Minimal CHAR16 string helpers.
**/

#include <funuefi/string.h>

UINTN
FunStrLen (
  IN CONST CHAR16  *String
  )
{
  UINTN  Length;

  Length = 0;
  while (String[Length] != 0) {
    Length++;
  }

  return Length;
}

BOOLEAN
FunStrEqual (
  IN CONST CHAR16  *A,
  IN CONST CHAR16  *B
  )
{
  while ((*A != 0) && (*B != 0)) {
    if (*A != *B) {
      return FALSE;
    }
    A++;
    B++;
  }

  return *A == *B;
}

VOID
FunStrCopy (
  OUT CHAR16       *Dest,
  IN CONST CHAR16  *Source,
  IN UINTN          DestSize
  )
{
  UINTN  Index;

  if ((Dest == NULL) || (DestSize == 0)) {
    return;
  }

  Index = 0;
  while ((Source[Index] != 0) && (Index < DestSize - 1)) {
    Dest[Index] = Source[Index];
    Index++;
  }
  Dest[Index] = 0;
}
