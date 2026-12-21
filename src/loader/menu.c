/** @file
  Text boot menu (ConIn / ConOut).
**/

#include <Uefi.h>
#include <Protocol/SimpleTextIn.h>
#include <funuefi/console.h>
#include <funuefi/event.h>
#include <funuefi/menu.h>

STATIC
BOOLEAN
FunStringEqual (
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

STATIC
VOID
FunMenuDraw (
  IN CONST FUNUEFI_MENU  *Menu,
  IN UINTN                Selected,
  IN UINTN                RemainingSeconds
  )
{
  UINTN  Index;

  FunConsoleClear ();

  if (Menu->Title != NULL) {
    FunPrint (L"%s\r\n\r\n", Menu->Title);
  }

  for (Index = 0; Index < Menu->EntryCount; Index++) {
    FunPrint (
      (Index == Selected) ? L"  > %s\r\n" : L"    %s\r\n",
      Menu->Entries[Index].Title
      );
    if (Menu->Entries[Index].Description != NULL) {
      FunPrint (L"      %s\r\n", Menu->Entries[Index].Description);
    }
  }

  FunPrint (L"\r\nUp/Down: select  Enter: boot\r\n");
  if (RemainingSeconds > 0) {
    FunPrint (L"Booting default in %u s...\r\n", RemainingSeconds);
  }
}

UINTN
FunMenuResolveDefault (
  IN CONST FUNUEFI_MENU  *Menu,
  IN CONST CHAR16       *DefaultId
  )
{
  UINTN    Index;
  UINTN    Number;
  BOOLEAN  Numeric;

  if ((Menu == NULL) || (Menu->EntryCount == 0) ||
      (DefaultId == NULL) || (DefaultId[0] == 0)) {
    return 0;
  }

  Number  = 0;
  Numeric = TRUE;
  for (Index = 0; DefaultId[Index] != 0; Index++) {
    if ((DefaultId[Index] < L'0') || (DefaultId[Index] > L'9')) {
      Numeric = FALSE;
      break;
    }
    Number = Number * 10 + (UINTN)(DefaultId[Index] - L'0');
  }
  if (Numeric) {
    return (Number < Menu->EntryCount) ? Number : 0;
  }

  for (Index = 0; Index < Menu->EntryCount; Index++) {
    if (FunStringEqual (Menu->Entries[Index].Id, DefaultId)) {
      return Index;
    }
  }

  return 0;
}

EFI_STATUS
FunMenuRun (
  IN CONST FUNUEFI_MENU  *Menu,
  IN UINTN                TimeoutSeconds,
  IN CONST CHAR16        *DefaultId,
  OUT UINTN              *SelectedIndex
  )
{
  EFI_STATUS     Status;
  EFI_INPUT_KEY  Key;
  UINTN          Selected;
  UINTN          Remaining;
  BOOLEAN        Countdown;

  if ((Menu == NULL) || (SelectedIndex == NULL) ||
      (Menu->Entries == NULL) || (Menu->EntryCount == 0)) {
    return EFI_INVALID_PARAMETER;
  }

  Selected  = FunMenuResolveDefault (Menu, DefaultId);
  Remaining = TimeoutSeconds;
  Countdown = (Remaining > 0);

  for (;;) {
    FunMenuDraw (Menu, Selected, Countdown ? Remaining : 0);

    if (Countdown) {
      Status = FunWaitForKey (1000000, &Key);
      if (Status == EFI_TIMEOUT) {
        Remaining--;
        if (Remaining == 0) {
          *SelectedIndex = Selected;
          return EFI_SUCCESS;
        }
        continue;
      }
    } else {
      Status = FunWaitForKey (0, &Key);
    }

    if (EFI_ERROR (Status)) {
      return Status;
    }

    if (Key.ScanCode == SCAN_UP) {
      Selected  = (Selected == 0) ? Menu->EntryCount - 1 : Selected - 1;
      Countdown = FALSE;
    } else if (Key.ScanCode == SCAN_DOWN) {
      Selected  = (Selected + 1) % Menu->EntryCount;
      Countdown = FALSE;
    } else if (Key.UnicodeChar == CHAR_CARRIAGE_RETURN) {
      *SelectedIndex = Selected;
      return EFI_SUCCESS;
    } else {
      Countdown = FALSE;
    }
  }
}
