/** @file
  loader.conf parser (timeout / default / [entry] sections).
**/

#include <funuefi/config.h>
#include <funuefi/file.h>
#include <funuefi/mem.h>
#include <funuefi/string.h>

STATIC
BOOLEAN
FunIsSpace (
  IN CHAR8  Char
  )
{
  return (Char == ' ') || (Char == '\t') || (Char == '\r');
}

STATIC
CHAR8 *
FunTrim (
  IN CHAR8  *String
  )
{
  CHAR8  *End;

  while (FunIsSpace (*String)) {
    String++;
  }

  End = String;
  while (*End != 0) {
    End++;
  }
  while ((End > String) && FunIsSpace (End[-1])) {
    *--End = 0;
  }

  return String;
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
VOID
FunAsciiToStr16 (
  IN CONST CHAR8  *Source,
  OUT CHAR16       *Dest,
  IN UINTN          DestSize
  )
{
  UINTN  Index;

  Index = 0;
  while ((Source[Index] != 0) && (Index < DestSize - 1)) {
    Dest[Index] = (CHAR16)(UINT8)Source[Index];
    Index++;
  }
  Dest[Index] = 0;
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
  UINTN    Base;
  UINTN    Digit;
  CHAR8    Char;

  Result   = 0;
  AnyDigit = FALSE;
  Base     = 10;

  if ((String[0] == '0') && ((String[1] == 'x') || (String[1] == 'X'))) {
    Base    = 16;
    String += 2;
  }

  for (;;) {
    Char = *String;
    if ((Char >= '0') && (Char <= '9')) {
      Digit = (UINTN)(Char - '0');
    } else if ((Char >= 'a') && (Char <= 'f')) {
      Digit = (UINTN)(Char - 'a') + 10;
    } else if ((Char >= 'A') && (Char <= 'F')) {
      Digit = (UINTN)(Char - 'A') + 10;
    } else {
      break;
    }
    if (Digit >= Base) {
      break;
    }
    Result = Result * Base + Digit;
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
  IN CHAR8                  *Line,
  IN OUT FUNUEFI_CONFIG     *Config,
  IN OUT FUNUEFI_CONFIG_ENTRY  **CurrentEntry
  )
{
  CHAR8  *Key;
  CHAR8  *Value;
  CHAR8  *Cursor;
  UINTN   Number;

  //
  // Strip comments.
  //
  for (Cursor = Line; *Cursor != 0; Cursor++) {
    if (*Cursor == '#') {
      *Cursor = 0;
      break;
    }
  }

  Key = FunTrim (Line);
  if (*Key == 0) {
    return;
  }

  if (*Key == '[') {
    if (FunAsciiEqual (Key, "[entry]") &&
        (Config->EntryCount < FUNUEFI_MAX_ENTRIES)) {
      *CurrentEntry = &Config->Entries[Config->EntryCount];
      **CurrentEntry = (FUNUEFI_CONFIG_ENTRY){ 0 };
      Config->EntryCount++;
    } else {
      *CurrentEntry = NULL;
    }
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

  Key   = FunTrim (Key);
  Value = FunTrim (Value);

  if (FunAsciiEqual (Key, "timeout")) {
    if (FunParseUint (Value, &Number)) {
      Config->TimeoutSeconds = (Number > 3600) ? 3600 : Number;
    }
    return;
  }
  if (FunAsciiEqual (Key, "default")) {
    FunAsciiToStr16 (Value, Config->DefaultId, FUNUEFI_DEFAULT_ID_SIZE);
    return;
  }

  if (*CurrentEntry == NULL) {
    return;
  }

  if (FunAsciiEqual (Key, "id")) {
    FunAsciiToStr16 (Value, (*CurrentEntry)->Id, FUNUEFI_ID_SIZE);
  } else if (FunAsciiEqual (Key, "title")) {
    FunAsciiToStr16 (Value, (*CurrentEntry)->Title, FUNUEFI_TITLE_SIZE);
  } else if (FunAsciiEqual (Key, "loader")) {
    FunAsciiToStr16 (Value, (*CurrentEntry)->Loader, FUNUEFI_LOADER_SIZE);
  } else if (FunAsciiEqual (Key, "path")) {
    FunAsciiToStr16 (Value, (*CurrentEntry)->Path, FUNUEFI_PATH_SIZE);
  } else if (FunAsciiEqual (Key, "options")) {
    FunAsciiToStr16 (Value, (*CurrentEntry)->Options, FUNUEFI_OPTIONS_SIZE);
  } else if (FunAsciiEqual (Key, "bootarg")) {
    FunAsciiToStr16 (Value, (*CurrentEntry)->BootArg, FUNUEFI_BOOTARG_SIZE);
  } else if (FunAsciiEqual (Key, "load_offset")) {
    if (FunParseUint (Value, &Number)) {
      (*CurrentEntry)->LoadOffset = (UINT64)Number;
    }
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
  Config->EntryCount     = 0;
}

EFI_STATUS
FunLoadConfig (
  IN EFI_FILE_PROTOCOL  *Root,
  IN CONST CHAR16       *Path,
  OUT FUNUEFI_CONFIG    *Config
  )
{
  EFI_STATUS              Status;
  EFI_FILE_PROTOCOL      *File;
  CHAR8                  *Data;
  UINTN                   Size;
  CHAR8                  *Line;
  CHAR8                  *Cursor;
  FUNUEFI_CONFIG_ENTRY   *CurrentEntry;
  UINTN                   Read;
  UINTN                   Write;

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

  CurrentEntry = NULL;
  Line         = Data;
  Cursor       = Data;
  while ((UINTN)(Cursor - Data) < Size) {
    if (*Cursor == '\n') {
      *Cursor = 0;
      FunParseLine (Line, Config, &CurrentEntry);
      Line = Cursor + 1;
    }
    Cursor++;
  }
  if (Line < Data + Size) {
    FunParseLine (Line, Config, &CurrentEntry);
  }

  FunFreePool (Data);

  //
  // Fill in defaults and drop incomplete entries.
  //
  Write = 0;
  for (Read = 0; Read < Config->EntryCount; Read++) {
    if ((Config->Entries[Read].Id[0] == 0) ||
        (Config->Entries[Read].Path[0] == 0)) {
      continue;
    }
    if (Config->Entries[Read].Title[0] == 0) {
      FunStrCopy (
        Config->Entries[Read].Title,
        Config->Entries[Read].Id,
        FUNUEFI_TITLE_SIZE
        );
    }
    if (Config->Entries[Read].Loader[0] == 0) {
      FunStrCopy (
        Config->Entries[Read].Loader,
        L"linux",
        FUNUEFI_LOADER_SIZE
        );
    }
    if (Config->Entries[Read].BootArg[0] == 0) {
      FunStrCopy (
        Config->Entries[Read].BootArg,
        L"bootinfo",
        FUNUEFI_BOOTARG_SIZE
        );
    }
    if (Write != Read) {
      Config->Entries[Write] = Config->Entries[Read];
    }
    Write++;
  }
  Config->EntryCount = Write;

  return EFI_SUCCESS;
}
