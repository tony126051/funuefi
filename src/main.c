/** @file
  funuefi - cross-architecture UEFI bootloader.

  M1: print a hello message on the UEFI console.
  M3: exercise the UEFI service layer (console, memory, file system, events).
  M4: text boot menu and Linux EFI stub loading.
**/

#include <Uefi.h>
#include <funuefi/config.h>
#include <funuefi/console.h>
#include <funuefi/event.h>
#include <funuefi/file.h>
#include <funuefi/loader.h>
#include <funuefi/mem.h>
#include <funuefi/menu.h>
#include <funuefi/uefi.h>
#include <funuefi/version.h>

#ifndef FUNUEFI_VERSION
  #define FUNUEFI_VERSION  "0.0.0"
#endif

#ifndef FUNUEFI_GIT_REV
  #define FUNUEFI_GIT_REV  "unknown"
#endif

#if defined (MDE_CPU_X64)
  #define FUNUEFI_ARCH_STRING  L"x86_64"
#elif defined (MDE_CPU_AARCH64)
  #define FUNUEFI_ARCH_STRING  L"aarch64"
#else
  #error "Unsupported architecture"
#endif

STATIC CONST FUNUEFI_MENU_ENTRY  mBuiltinEntries[] = {
  { L"services", L"UEFI services demo", L"List the ESP and read loader.conf" },
  { L"reboot",   L"Reboot",             L"Reset the machine" },
  { L"shutdown", L"Shutdown",           L"Power off the machine" }
};

#define FUNUEFI_BUILTIN_COUNT  (sizeof (mBuiltinEntries) / sizeof (mBuiltinEntries[0]))

//
// Large loader structures live in static storage: keeping them off the stack
// avoids the Windows ARM64 ABI stack probe (__chkstk), which freestanding
// images do not provide.
//
STATIC FUNUEFI_CONFIG      mConfig;
STATIC FUNUEFI_MENU_ENTRY  mMenuEntries[FUNUEFI_MAX_ENTRIES + FUNUEFI_BUILTIN_COUNT];
STATIC FUNUEFI_MENU        mMenu;

STATIC
EFI_STATUS
FunServicesDemo (
  IN EFI_FILE_PROTOCOL  *Root
  )
{
  EFI_STATUS         Status;
  EFI_FILE_PROTOCOL *File;
  VOID              *Data;
  UINTN              Size;

  FunPrint (L"ESP root:\r\n");
  Status = FunListDirectory (Root);
  if (EFI_ERROR (Status)) {
    FunPrint (L"  list directory failed: %x\r\n", (UINTN)Status);
  }

  File   = NULL;
  Status = FunOpenFile (Root, L"loader\\loader.conf", &File);
  if (EFI_ERROR (Status)) {
    FunPrint (L"  open loader\\loader.conf failed: %x\r\n", (UINTN)Status);
    return Status;
  }

  Data   = NULL;
  Size   = 0;
  Status = FunReadFile (File, &Data, &Size);
  File->Close (File);
  if (EFI_ERROR (Status)) {
    FunPrint (L"  read loader.conf failed: %x\r\n", (UINTN)Status);
    return Status;
  }

  FunPrint (L"loader.conf (%u bytes):\r\n%a\r\n", Size, (CHAR8 *)Data);
  FunFreePool (Data);

  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
efi_main (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS          Status;
  EFI_FILE_PROTOCOL  *Root;
  UINTN               EntryCount;
  UINTN               BuiltinBase;
  UINTN               Index;
  UINTN               Selected;
  BOOLEAN             FirstRun;

  Status = FunInitialize (ImageHandle, SystemTable);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  FunPrint (L"funuefi %a (git %a)\r\n", FUNUEFI_VERSION, FUNUEFI_GIT_REV);
  FunPrint (L"funuefi: Hello from " FUNUEFI_ARCH_STRING L" UEFI!\r\n");
  FunPrint (
    L"Firmware: %s (rev %x)\r\n",
    gST->FirmwareVendor,
    (UINTN)gST->FirmwareRevision
    );

  Root   = NULL;
  Status = FunOpenRoot (&Root);
  if (EFI_ERROR (Status)) {
    FunPrint (L"funuefi: no ESP: %x\r\n", (UINTN)Status);
    FunConfigDefaults (&mConfig);
  } else {
    FunLoadConfig (Root, L"loader\\loader.conf", &mConfig);
  }

  //
  // Config entries first, then the built-in actions.
  //
  EntryCount = 0;
  for (Index = 0; Index < mConfig.EntryCount; Index++) {
    mMenuEntries[EntryCount].Id          = mConfig.Entries[Index].Id;
    mMenuEntries[EntryCount].Title       = mConfig.Entries[Index].Title;
    mMenuEntries[EntryCount].Description = mConfig.Entries[Index].Path;
    EntryCount++;
  }
  BuiltinBase = EntryCount;
  for (Index = 0; Index < FUNUEFI_BUILTIN_COUNT; Index++) {
    mMenuEntries[EntryCount++] = mBuiltinEntries[Index];
  }

  mMenu.Title      = L"funuefi boot menu";
  mMenu.EntryCount = EntryCount;
  mMenu.Entries    = mMenuEntries;

  Selected = 0;
  FirstRun = TRUE;
  for (;;) {
    Selected = 0;
    Status   = FunMenuRun (
                 &mMenu,
                 FirstRun ? mConfig.TimeoutSeconds : 0,
                 mConfig.DefaultId,
                 &Selected
                 );
    FirstRun = FALSE;
    if (EFI_ERROR (Status)) {
      FunPrint (L"funuefi: menu failed: %x\r\n", (UINTN)Status);
      break;
    }

    FunPrint (
      L"funuefi: M4 menu selected %s (%u)\r\n",
      mMenuEntries[Selected].Id,
      Selected
      );

    if (Selected < BuiltinBase) {
      if (Root == NULL) {
        Status = EFI_NOT_FOUND;
      } else {
        Status = FunBootEntry (Root, &mConfig.Entries[Selected]);
      }
      FunPrint (L"funuefi: boot returned: %x\r\n", (UINTN)Status);
      if (EFI_ERROR (Status)) {
        FunPrint (L"funuefi: boot failed, returning to menu\r\n");
        continue;
      }
      break;
    }

    if (Selected == BuiltinBase) {
      if (Root != NULL) {
        Status = FunServicesDemo (Root);
        FunPrint (
          L"funuefi: M3 services %s\r\n",
          EFI_ERROR (Status) ? L"FAILED" : L"OK"
          );
      }
      continue;
    }

    if (Selected == BuiltinBase + 1) {
      FunStall (100 * 1000);
      gRT->ResetSystem (EfiResetCold, EFI_SUCCESS, 0, NULL);
    }

    break;
  }

  if (Root != NULL) {
    Root->Close (Root);
  }

  //
  // The current payload is still a demo: give the serial console time to
  // drain and shut the machine down so QEMU exits instead of idling.
  //
  FunStall (100 * 1000);
  gRT->ResetSystem (EfiResetShutdown, EFI_SUCCESS, 0, NULL);

  return Status;
}
