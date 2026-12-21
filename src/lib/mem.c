/** @file
  Minimal freestanding memory primitives.

  A compiler may emit calls to these functions even in freestanding code
  (for example when copying or zeroing structures), so every UEFI image
  built here has to provide them.
**/

#include <Uefi.h>
#include <funuefi/mem.h>
#include <funuefi/uefi.h>

typedef __SIZE_TYPE__ funuefi_size_t;

void *
memcpy (
  void             *Dest,
  const void       *Src,
  funuefi_size_t    Count
  )
{
  UINT8        *D = Dest;
  const UINT8  *S = Src;

  while (Count--) {
    *D++ = *S++;
  }

  return Dest;
}

void *
memset (
  void             *Dest,
  int               Value,
  funuefi_size_t    Count
  )
{
  UINT8 *D = Dest;

  while (Count--) {
    *D++ = (UINT8)Value;
  }

  return Dest;
}

void *
memmove (
  void             *Dest,
  const void       *Src,
  funuefi_size_t    Count
  )
{
  UINT8        *D = Dest;
  const UINT8  *S = Src;

  if (D < S) {
    while (Count--) {
      *D++ = *S++;
    }
  } else {
    D += Count;
    S += Count;
    while (Count--) {
      *--D = *--S;
    }
  }

  return Dest;
}

int
memcmp (
  const void       *A,
  const void       *B,
  funuefi_size_t    Count
  )
{
  const UINT8  *PA = A;
  const UINT8  *PB = B;

  while (Count--) {
    if (*PA != *PB) {
      return (int)*PA - (int)*PB;
    }
    PA++;
    PB++;
  }

  return 0;
}

VOID *
FunAllocatePool (
  IN UINTN  Size
  )
{
  VOID        *Buffer;
  EFI_STATUS   Status;

  Buffer = NULL;
  Status = gBS->AllocatePool (EfiLoaderData, Size, &Buffer);
  if (EFI_ERROR (Status)) {
    return NULL;
  }

  return Buffer;
}

VOID *
FunAllocateZeroPool (
  IN UINTN  Size
  )
{
  VOID  *Buffer;

  Buffer = FunAllocatePool (Size);
  if (Buffer != NULL) {
    memset (Buffer, 0, Size);
  }

  return Buffer;
}

VOID
FunFreePool (
  IN VOID  *Buffer
  )
{
  if (Buffer != NULL) {
    gBS->FreePool (Buffer);
  }
}

EFI_STATUS
FunAllocatePages (
  IN UINTN                  Pages,
  IN EFI_MEMORY_TYPE        Type,
  OUT EFI_PHYSICAL_ADDRESS  *Address
  )
{
  if ((Pages == 0) || (Address == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  return gBS->AllocatePages (AllocateAnyPages, Type, Pages, Address);
}

EFI_STATUS
FunFreePages (
  IN EFI_PHYSICAL_ADDRESS  Address,
  IN UINTN                Pages
  )
{
  if (Pages == 0) {
    return EFI_INVALID_PARAMETER;
  }

  return gBS->FreePages (Address, Pages);
}
