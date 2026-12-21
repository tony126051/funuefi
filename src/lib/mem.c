/** @file
  Minimal freestanding memory primitives.

  A compiler may emit calls to these functions even in freestanding code
  (for example when copying or zeroing structures), so every UEFI image
  built here has to provide them.
**/

#include <Uefi.h>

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
