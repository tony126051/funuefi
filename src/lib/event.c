/** @file
  Event and timer helpers.
**/

#include <funuefi/event.h>
#include <funuefi/uefi.h>

VOID
FunStall (
  IN UINTN  Microseconds
  )
{
  if (Microseconds != 0) {
    gBS->Stall (Microseconds);
  }
}

BOOLEAN
FunReadKey (
  OUT EFI_INPUT_KEY  *Key
  )
{
  if ((gST->ConIn == NULL) || (Key == NULL)) {
    return FALSE;
  }

  return !EFI_ERROR (gST->ConIn->ReadKeyStroke (gST->ConIn, Key));
}

EFI_STATUS
FunWaitForKey (
  IN UINTN          TimeoutMicroseconds,
  OUT EFI_INPUT_KEY *Key
  )
{
  EFI_STATUS  Status;
  EFI_EVENT   Timer;
  EFI_EVENT   Events[2];
  UINTN       EventCount;
  UINTN       Index;

  if (Key == NULL) {
    return EFI_INVALID_PARAMETER;
  }
  if (gST->ConIn == NULL) {
    return EFI_UNSUPPORTED;
  }

  Timer      = NULL;
  EventCount = 1;
  Index      = 0;
  Events[0]  = gST->ConIn->WaitForKey;

  if (TimeoutMicroseconds != 0) {
    Status = gBS->CreateEvent (EVT_TIMER, TPL_APPLICATION, NULL, NULL, &Timer);
    if (EFI_ERROR (Status)) {
      return Status;
    }

    Status = gBS->SetTimer (
                    Timer,
                    TimerRelative,
                    (UINT64)TimeoutMicroseconds * 10
                    );
    if (EFI_ERROR (Status)) {
      gBS->CloseEvent (Timer);
      return Status;
    }

    Events[1]  = Timer;
    EventCount = 2;
  }

  Status = gBS->WaitForEvent (EventCount, Events, &Index);
  if (!EFI_ERROR (Status)) {
    if (Index == 0) {
      Status = gST->ConIn->ReadKeyStroke (gST->ConIn, Key);
    } else {
      Status = EFI_TIMEOUT;
    }
  }

  if (Timer != NULL) {
    gBS->SetTimer (Timer, TimerCancel, 0);
    gBS->CloseEvent (Timer);
  }

  return Status;
}
