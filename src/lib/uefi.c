/** @file
  Global UEFI state shared by the funuefi service layer.
**/

#include <funuefi/uefi.h>

EFI_HANDLE            gImageHandle = NULL;
EFI_SYSTEM_TABLE     *gST          = NULL;
EFI_BOOT_SERVICES    *gBS          = NULL;
EFI_RUNTIME_SERVICES *gRT          = NULL;

EFI_STATUS
FunInitialize (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  if (SystemTable == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  gImageHandle = ImageHandle;
  gST          = SystemTable;
  gBS          = SystemTable->BootServices;
  gRT          = SystemTable->RuntimeServices;

  return EFI_SUCCESS;
}
