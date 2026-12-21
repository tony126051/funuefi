#ifndef FUNUEFI_MENU_H
#define FUNUEFI_MENU_H

#include <Uefi.h>

typedef struct {
  CONST CHAR16  *Id;
  CONST CHAR16  *Title;
  CONST CHAR16  *Description;
} FUNUEFI_MENU_ENTRY;

typedef struct {
  CONST CHAR16             *Title;
  UINTN                     EntryCount;
  CONST FUNUEFI_MENU_ENTRY  *Entries;
} FUNUEFI_MENU;

//
// Resolve a default entry id: numeric string -> index, otherwise match the
// entry Id. Returns 0 when nothing matches.
//
UINTN
FunMenuResolveDefault (
  IN CONST FUNUEFI_MENU  *Menu,
  IN CONST CHAR16       *DefaultId
  );

//
// Show the text menu and return the selected entry index. With a non-zero
// TimeoutSeconds the default entry is selected when the countdown expires;
// Up/Down changes the selection and Enter confirms it.
//
EFI_STATUS
FunMenuRun (
  IN CONST FUNUEFI_MENU  *Menu,
  IN UINTN                TimeoutSeconds,
  IN CONST CHAR16        *DefaultId,
  OUT UINTN              *SelectedIndex
  );

#endif
