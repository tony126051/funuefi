/** @file
  funuefi - cross-architecture UEFI bootloader.

  M1: print a hello message on the UEFI console.
  M3: exercise the UEFI service layer (console, memory, file system, events).
**/

#include <Uefi.h>
#include <funuefi/console.h>
#include <funuefi/event.h>
#include <funuefi/file.h>
#include <funuefi/mem.h>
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

STATIC
EFI_STATUS
FunServicesDemo (
  VOID
  )
{
  EFI_STATUS         Status;
  EFI_FILE_PROTOCOL *Root;
  EFI_FILE_PROTOCOL *File;
  VOID              *Data;
  UINTN              Size;

  Root = NULL;
  Status = FunOpenRoot (&Root);
  if (EFI_ERROR (Status)) {
    FunPrint (L"  open ESP root failed: %x\r\n", (UINTN)Status);
    return Status;
  }

  FunPrint (L"ESP root:\r\n");
  Status = FunListDirectory (Root);
  if (EFI_ERROR (Status)) {
    FunPrint (L"  list directory failed: %x\r\n", (UINTN)Status);
  }

  File = NULL;
  Status = FunOpenFile (Root, L"loader\\loader.conf", &File);
  if (EFI_ERROR (Status)) {
    FunPrint (L"  open loader\\loader.conf failed: %x\r\n", (UINTN)Status);
  } else {
    Data = NULL;
    Size = 0;
    Status = FunReadFile (File, &Data, &Size);
    File->Close (File);
    if (EFI_ERROR (Status)) {
      FunPrint (L"  read loader.conf failed: %x\r\n", (UINTN)Status);
    } else {
      FunPrint (L"loader.conf (%u bytes):\r\n%a\r\n", Size, (CHAR8 *)Data);
      FunFreePool (Data);
    }
  }

  Root->Close (Root);

  return Status;
}

EFI_STATUS
EFIAPI
efi_main (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS  Status;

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

  Status = FunServicesDemo ();
  FunPrint (
    L"funuefi: M3 services %s\r\n",
    EFI_ERROR (Status) ? L"FAILED" : L"OK"
    );

  //
  // The M1/M3 payload is a smoke test: give the serial console time to
  // drain and shut the machine down so QEMU exits instead of idling.
  //
  FunStall (100 * 1000);
  gRT->ResetSystem (EfiResetShutdown, EFI_SUCCESS, 0, NULL);

  return Status;
}
