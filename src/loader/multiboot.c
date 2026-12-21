/** @file
  Multiboot1 information for handoff to a 32-bit kernel entry.

  The UEFI memory map is converted into Multiboot memory map entries; the
  loader image itself is reported as reserved so the target kernel does not
  reuse the info buffers before it has parsed them.
**/

#include <Uefi.h>
#include <funuefi/bootinfo.h>
#include <funuefi/multiboot.h>

#if defined (MDE_CPU_X64)

#define FUNUEFI_MULTIBOOT_MAX_MMAP  128

#pragma pack(1)
typedef struct {
  UINT32  Size;
  UINT64  BaseAddr;
  UINT64  Length;
  UINT32  Type;
} FUNUEFI_MULTIBOOT_MMAP_ENTRY;
#pragma pack()

typedef struct {
  UINT32  Flags;
  UINT32  MemLower;
  UINT32  MemUpper;
  UINT32  BootDevice;
  UINT32  CmdLine;
  UINT32  ModsCount;
  UINT32  ModsAddr;
  UINT32  Syms[4];
  UINT32  MmapLength;
  UINT32  MmapAddr;
  UINT32  DrivesLength;
  UINT32  DrivesAddr;
  UINT32  ConfigTable;
  UINT32  BootLoaderName;
  UINT32  ApmTable;
} FUNUEFI_MULTIBOOT_INFO;

STATIC FUNUEFI_MULTIBOOT_INFO      mInfo;
STATIC FUNUEFI_MULTIBOOT_MMAP_ENTRY mMmap[FUNUEFI_MULTIBOOT_MAX_MMAP];
STATIC CHAR8                      mBootLoaderName[] = "funuefi";
STATIC CHAR8                      mCmdLine[]       = "";

STATIC
UINT32
FunMultibootMemoryType (
  IN EFI_MEMORY_TYPE  Type
  )
{
  switch (Type) {
    case EfiLoaderCode:
    case EfiLoaderData:
    case EfiBootServicesCode:
    case EfiBootServicesData:
    case EfiConventionalMemory:
      return 1; // available

    case EfiACPIReclaimMemory:
      return 3;

    case EfiACPIMemoryNVS:
      return 4;

    case EfiUnusableMemory:
      return 5;

    default:
      return 2; // reserved
  }
}

UINTN
FunMultibootInfoAddress (
  VOID
  )
{
  return (UINTN)&mInfo;
}

BOOLEAN
FunMultibootAddressesValid (
  VOID
  )
{
  return ((UINTN)&mInfo <= 0xFFFFFFFFU) &&
         ((UINTN)mMmap <= 0xFFFFFFFFU);
}

VOID
FunBuildMultibootInfo (
  IN FUNUEFI_BOOT_INFO  *BootInfo,
  IN UINT64              ReservedStart,
  IN UINT64              ReservedEnd
  )
{
  EFI_MEMORY_DESCRIPTOR  *Descriptor;
  UINTN                   Count;
  UINTN                   Index;
  UINTN                   MmapCount;
  UINT32                  Type;
  UINT64                  Base;
  UINT64                  Length;
  UINT64                  End;
  UINT64                  MemLower;
  UINT64                  MemUpper;
  UINT64                  InfoStart;
  UINT64                  InfoEnd;
  UINT64                  MmapStart;
  UINT64                  MmapEnd;

  MmapCount = 0;
  MemLower  = 0;
  MemUpper  = 0;

  InfoStart = (UINT64)(UINTN)&mInfo;
  InfoEnd   = InfoStart + sizeof (mInfo);
  MmapStart = (UINT64)(UINTN)mMmap;
  MmapEnd   = MmapStart + sizeof (mMmap);

  Count = (UINTN)(BootInfo->MemoryMapSize / BootInfo->MemoryMapDescriptorSize);
  for (Index = 0; Index < Count; Index++) {
    Descriptor = (EFI_MEMORY_DESCRIPTOR *)(
                   (UINT8 *)(UINTN)BootInfo->MemoryMap +
                   Index * (UINTN)BootInfo->MemoryMapDescriptorSize
                   );
    Base   = Descriptor->PhysicalStart;
    Length = Descriptor->NumberOfPages * 0x1000;
    if (Length == 0) {
      continue;
    }
    End  = Base + Length;
    Type = FunMultibootMemoryType (Descriptor->Type);

    //
    // Protect the multiboot info / mmap buffers and the loaded kernel image
    // from being reused by the target kernel.
    //
    if (((Base < InfoEnd) && (End > InfoStart)) ||
        ((Base < MmapEnd) && (End > MmapStart)) ||
        ((ReservedEnd > ReservedStart) &&
         (Base < ReservedEnd) && (End > ReservedStart))) {
      Type = 2;
    }

    if (Type == 1) {
      if (Base < 0x100000) {
        UINT64  LowEnd;

        LowEnd = (End < 0x100000) ? End : 0x100000;
        MemLower += (LowEnd - Base) / 1024;
      }
      if (End > 0x100000) {
        UINT64  HighStart;

        HighStart = (Base > 0x100000) ? Base : 0x100000;
        MemUpper += (End - HighStart) / 1024;
      }
    }

    //
    // Coalesce adjacent entries of the same type: the UEFI memory map is
    // sorted by address but often fragmented, and consumers may have a small
    // fixed limit on the number of regions they can track (e.g. axplat-x86-pc
    // keeps at most 16 available regions).
    //
    if ((MmapCount > 0) &&
        (mMmap[MmapCount - 1].Type == Type) &&
        (mMmap[MmapCount - 1].BaseAddr + mMmap[MmapCount - 1].Length == Base))
    {
      mMmap[MmapCount - 1].Length += Length;
    } else if (MmapCount < FUNUEFI_MULTIBOOT_MAX_MMAP) {
      mMmap[MmapCount].Size     = sizeof (FUNUEFI_MULTIBOOT_MMAP_ENTRY) - sizeof (UINT32);
      mMmap[MmapCount].BaseAddr = Base;
      mMmap[MmapCount].Length   = Length;
      mMmap[MmapCount].Type     = Type;
      MmapCount++;
    }
  }

  mInfo.Flags         = 0x1 | 0x4 | 0x40 | 0x200; // mem, cmdline, mmap, boot loader name
  mInfo.MemLower      = (UINT32)((MemLower > 0xFFFFFFFF) ? 0xFFFFFFFF : MemLower);
  mInfo.MemUpper      = (UINT32)((MemUpper > 0xFFFFFFFF) ? 0xFFFFFFFF : MemUpper);
  mInfo.BootDevice    = 0xFFFFFFFF;
  mInfo.CmdLine       = (UINT32)(UINTN)mCmdLine;
  mInfo.ModsCount     = 0;
  mInfo.ModsAddr      = 0;
  mInfo.Syms[0]       = 0;
  mInfo.Syms[1]       = 0;
  mInfo.Syms[2]       = 0;
  mInfo.Syms[3]       = 0;
  mInfo.MmapLength    = (UINT32)(MmapCount * sizeof (FUNUEFI_MULTIBOOT_MMAP_ENTRY));
  mInfo.MmapAddr      = (UINT32)(UINTN)mMmap;
  mInfo.DrivesLength  = 0;
  mInfo.DrivesAddr    = 0;
  mInfo.ConfigTable   = 0;
  mInfo.BootLoaderName = (UINT32)(UINTN)mBootLoaderName;
  mInfo.ApmTable      = 0;
}

#endif
