/** @file
  Boot entry dispatch.
**/

#include <funuefi/console.h>
#include <funuefi/loader.h>
#include <funuefi/string.h>

EFI_STATUS
FunBootEntry (
  IN EFI_FILE_PROTOCOL          *Root,
  IN CONST FUNUEFI_CONFIG_ENTRY *Entry
  )
{
  if ((Root == NULL) || (Entry == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  if (FunStrEqual (Entry->Loader, L"linux")) {
    return FunBootLinux (Root, Entry);
  }

  if (FunStrEqual (Entry->Loader, L"elf")) {
    FunPrint (L"  ELF backend is not implemented yet\r\n");
    return EFI_UNSUPPORTED;
  }

  FunPrint (L"  unknown loader type: %s\r\n", Entry->Loader);
  return EFI_UNSUPPORTED;
}
