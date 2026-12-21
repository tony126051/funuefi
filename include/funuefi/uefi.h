#ifndef FUNUEFI_UEFI_H
#define FUNUEFI_UEFI_H

#include <Uefi.h>

extern EFI_HANDLE            gImageHandle;
extern EFI_SYSTEM_TABLE     *gST;
extern EFI_BOOT_SERVICES    *gBS;
extern EFI_RUNTIME_SERVICES *gRT;

EFI_STATUS
FunInitialize (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  );

#endif
