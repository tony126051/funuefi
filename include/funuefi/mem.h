#ifndef FUNUEFI_MEM_H
#define FUNUEFI_MEM_H

#include <Uefi.h>

VOID *
FunAllocatePool (
  IN UINTN  Size
  );

VOID *
FunAllocateZeroPool (
  IN UINTN  Size
  );

VOID
FunFreePool (
  IN VOID  *Buffer
  );

EFI_STATUS
FunAllocatePages (
  IN UINTN                  Pages,
  IN EFI_MEMORY_TYPE        Type,
  OUT EFI_PHYSICAL_ADDRESS  *Address
  );

EFI_STATUS
FunFreePages (
  IN EFI_PHYSICAL_ADDRESS  Address,
  IN UINTN                Pages
  );

#endif
