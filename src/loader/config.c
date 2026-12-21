/** @file
  loader.conf parser (timeout / default).
**/

#include <funuefi/config.h>
#include <funuefi/file.h>
#include <funuefi/mem.h>

STATIC
BOOLEAN
FunIsSpace (
  IN CHAR8  Char
  )
{
  return (Char == ' ') || (Char == '\t') || (Char == '\r');
}

STATIC
BOOLEAN
FunAsciiEqual (
  IN CONST CHAR8  *A,
  IN CONST CHAR8  *B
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

STATIC
BOOLEAN
FunParseUint (
  IN CONST CHAR8  *String,
  OUT UINTN       *Value
  )
{
  UINTN    Result;
  BOOLEAN  AnyDigit;

  Result   = 0;
  AnyDigit = FALSE;
  while ((*String >= '0') && (*String <= '9')) {
    Result = Result * 10 + (UINTN)(*String - '0');
    String++;
    AnyDigit = TRUE;
  }
  while (FunIsSpace (*String)) {
    String++;
  }
  if (!AnyDigit || (*String != 0)) {
    return FALSE;
  }

  *Value = Result;
  return TRUE;
}

STATIC
VOID
FunParseLine (
  IN CHAR8            *Line,
  IN OUT FUNUEFI_CONFIG  *Config
  )
{
  CHAR8  *Key;
  CHAR8  *Value;
  CHAR8  *Cursor;
  UINTN   Number;
  UINTN   Index;

  //
  // Strip comments.
  //
  for (Cursor = Line; *Cursor != 0; Cursor++) {
    if (*Cursor == '#') {
      *Cursor = 0;
      break;
    }
  }

  Key = Line;
  while (FunIsSpace (*Key)) {
    Key++;
  }
  if (*Key == 0) {
    return;
  }

  Value = Key;
  while ((*Value != 0) && (*Value != '=')) {
    Value++;
  }
  if (*Value != '=') {
    return;
  }
  *Value++ = 0;

  //
  // Trim the key and the value.
  //
  Cursor = Key;
  while ((*Cursor != 0) && !FunIsSpace (*Cursor)) {
    Cursor++;
  }
  *Cursor = 0;

  while (FunIsSpace (*Value)) {
    Value++;
  }
  Cursor = Value;
  while (*Cursor != 0) {
    Cursor++;
  }
  while ((Cursor > Value) && FunIsSpace (Cursor[-1])) {
    *--Cursor = 0;
  }

  if (FunAsciiEqual (Key, "timeout")) {
    if (FunParseUint (Value, &Number)) {
      Config->TimeoutSeconds = (Number > 3600) ? 3600 : Number;
    }
  } else if (FunAsciiEqual (Key, "default")) {
    Index = 0;
    while ((Value[Index] != 0) && (Index < FUNUEFI_DEFAULT_ID_SIZE - 1)) {
      Config->DefaultId[Index] = (CHAR16)(UINT8)Value[Index];
      Index++;
    }
    Config->DefaultId[Index] = 0;
  }
}

VOID
FunConfigDefaults (
  OUT FUNUEFI_CONFIG  *Config
  )
{
  if (Config == NULL) {
    return;
  }

  Config->TimeoutSeconds = FUNUEFI_DEFAULT_TIMEOUT;
  Config->DefaultId[0]   = 0;
}

EFI_STATUS
FunLoadConfig (
  IN EFI_FILE_PROTOCOL  *Root,
  IN CONST CHAR16       *Path,
  OUT FUNUEFI_CONFIG    *Config
  )
{
  EFI_STATUS         Status;
  EFI_FILE_PROTOCOL *File;
  CHAR8             *Data;
  UINTN              Size;
  CHAR8             *Line;
  CHAR8             *Cursor;

  if ((Root == NULL) || (Path == NULL) || (Config == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  FunConfigDefaults (Config);

  File = NULL;
  Status = FunOpenFile (Root, Path, &File);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Data = NULL;
  Size = 0;
  Status = FunReadFile (File, (VOID **)&Data, &Size);
  File->Close (File);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Line   = Data;
  Cursor = Data;
  while ((UINTN)(Cursor - Data) < Size) {
    if (*Cursor == '\n') {
      *Cursor = 0;
      FunParseLine (Line, Config);
      Line = Cursor + 1;
    }
    Cursor++;
  }
  if (Line < Data + Size) {
    FunParseLine (Line, Config);
  }

  FunFreePool (Data);
  return EFI_SUCCESS;
}
