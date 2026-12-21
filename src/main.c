/** @file
  funuefi - cross-architecture UEFI bootloader.

  M1 entry point: print a hello message on the UEFI console.
**/

#include <Uefi.h>

#if defined (MDE_CPU_X64)
  #define FUNUEFI_ARCH_STRING  L"x86_64"
#elif defined (MDE_CPU_AARCH64)
  #define FUNUEFI_ARCH_STRING  L"aarch64"
#else
  #error "Unsupported architecture"
#endif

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
                          L"funuefi: Hello from " FUNUEFI_ARCH_STRING L" UEFI!\r\n"
                          );

  //
  // M1 is a smoke-test payload: give the serial console time to drain and
  // shut the machine down so QEMU exits instead of idling in the firmware.
  //
  SystemTable->BootServices->Stall (100 * 1000);
  SystemTable->RuntimeServices->ResetSystem (EfiResetShutdown, EFI_SUCCESS, 0, NULL);

  return EFI_SUCCESS;
}
