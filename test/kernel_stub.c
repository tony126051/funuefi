/** @file
  Test payload for the Linux EFI stub backend.

  It is a normal UEFI application: the loader boots it through
  LoadImage/StartImage, and it prints a marker before returning.
**/

#include <Uefi.h>

EFI_STATUS
EFIAPI
efi_main (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  (void)ImageHandle;

  SystemTable->ConOut->OutputString (
                          SystemTable->ConOut,
                          L"funuefi: test kernel stub running (M4 linux backend reached)\r\n"
                          );

  return EFI_SUCCESS;
}
