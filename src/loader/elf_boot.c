/** @file
  ELF64 executable loading and bare-metal handoff.

  The image is loaded at its physical addresses (p_paddr, or p_vaddr when
  p_paddr is zero), boot services are exited, and control is transferred to
  e_entry with a FUNUEFI_BOOT_INFO pointer.

  Limitations (v1): ET_EXEC only, no dynamic linking/relocations, and the
  entry point must be reachable without an MMU (identity-mapped).
**/

#include <Uefi.h>
#include <funuefi/bootinfo.h>
#include <funuefi/config.h>
#include <funuefi/console.h>
#include <funuefi/file.h>
#include <funuefi/loader.h>
#include <funuefi/mem.h>
#include <funuefi/multiboot.h>
#include <funuefi/string.h>
#include <funuefi/uefi.h>

#define FUNUEFI_PT_LOAD          1
#define FUNUEFI_ET_EXEC          2
#define FUNUEFI_EM_X86_64      62
#define FUNUEFI_EM_AARCH64    183
#define FUNUEFI_ELFCLASS64      2
#define FUNUEFI_ELFDATA2LSB     1
#define FUNUEFI_PAGE_SIZE       0x1000
#define FUNUEFI_EXIT_ATTEMPTS     8

typedef struct {
  UINT8   Ident[16];
  UINT16  Type;
  UINT16  Machine;
  UINT32  Version;
  UINT64  Entry;
  UINT64  PhOff;
  UINT64  ShOff;
  UINT32  Flags;
  UINT16  EhSize;
  UINT16  PhEntSize;
  UINT16  PhNum;
  UINT16  ShEntSize;
  UINT16  ShNum;
  UINT16  ShStrNdx;
} FUNUEFI_ELF64_HEADER;

typedef struct {
  UINT32  Type;
  UINT32  Flags;
  UINT64  Offset;
  UINT64  Vaddr;
  UINT64  Paddr;
  UINT64  FileSize;
  UINT64  MemSize;
  UINT64  Align;
} FUNUEFI_ELF64_PHDR;

STATIC FUNUEFI_BOOT_INFO  mBootInfo;

STATIC EFI_GUID  mAcpi20TableGuid = {
  0x8868E871, 0xE4F1, 0x11D3, { 0xBC, 0x22, 0x00, 0x80, 0xC7, 0x3C, 0x88, 0x81 }
};

STATIC EFI_GUID  mAcpi10TableGuid = {
  0xEB9D2D30, 0x2D88, 0x11D3, { 0x9A, 0x16, 0x00, 0x90, 0x27, 0x3F, 0xC1, 0x4D }
};

STATIC EFI_GUID  mFdtTableGuid = {
  0xB1B621D5, 0xF19C, 0x41A5, { 0x83, 0x0B, 0xD9, 0x15, 0x2C, 0x69, 0xAA, 0xE0 }
};

NORETURN
VOID
FunJumpToEntry (
  IN UINTN  Argument,
  IN UINTN  Entry
  );

STATIC
VOID
FunCopyMemory (
  OUT VOID        *Dest,
  IN CONST VOID   *Src,
  IN UINTN         Count
  )
{
  UINT8        *D;
  CONST UINT8  *S;

  D = Dest;
  S = Src;
  while (Count-- != 0) {
    *D++ = *S++;
  }
}

STATIC
VOID
FunZeroMemory (
  OUT VOID   *Dest,
  IN UINTN    Count
  )
{
  UINT8  *D;

  D = Dest;
  while (Count-- != 0) {
    *D++ = 0;
  }
}

STATIC
BOOLEAN
FunGuidEqual (
  IN CONST EFI_GUID  *A,
  IN CONST EFI_GUID  *B
  )
{
  return (A->Data1 == B->Data1) &&
         (A->Data2 == B->Data2) &&
         (A->Data3 == B->Data3) &&
         (A->Data4[0] == B->Data4[0]) &&
         (A->Data4[1] == B->Data4[1]) &&
         (A->Data4[2] == B->Data4[2]) &&
         (A->Data4[3] == B->Data4[3]) &&
         (A->Data4[4] == B->Data4[4]) &&
         (A->Data4[5] == B->Data4[5]) &&
         (A->Data4[6] == B->Data4[6]) &&
         (A->Data4[7] == B->Data4[7]);
}

STATIC
UINT64
FunFindConfigurationTable (
  IN CONST EFI_GUID  *Guid
  )
{
  UINTN  Index;

  for (Index = 0; Index < gST->NumberOfTableEntries; Index++) {
    if (FunGuidEqual (&gST->ConfigurationTable[Index].VendorGuid, Guid)) {
      return (UINT64)(UINTN)gST->ConfigurationTable[Index].VendorTable;
    }
  }

  return 0;
}

STATIC
EFI_STATUS
FunElfValidate (
  IN CONST FUNUEFI_ELF64_HEADER  *Elf,
  IN UINTN                       FileSize
  )
{
  if (FileSize < sizeof (FUNUEFI_ELF64_HEADER)) {
    return EFI_LOAD_ERROR;
  }
  if ((Elf->Ident[0] != 0x7F) || (Elf->Ident[1] != 'E') ||
      (Elf->Ident[2] != 'L') || (Elf->Ident[3] != 'F')) {
    return EFI_LOAD_ERROR;
  }
  if ((Elf->Ident[4] != FUNUEFI_ELFCLASS64) ||
      (Elf->Ident[5] != FUNUEFI_ELFDATA2LSB)) {
    return EFI_UNSUPPORTED;
  }
  if (Elf->Type != FUNUEFI_ET_EXEC) {
    return EFI_UNSUPPORTED;
  }

#if defined (MDE_CPU_X64)
  if (Elf->Machine != FUNUEFI_EM_X86_64) {
    return EFI_UNSUPPORTED;
  }
#else
  if (Elf->Machine != FUNUEFI_EM_AARCH64) {
    return EFI_UNSUPPORTED;
  }
#endif

  if ((Elf->PhEntSize != sizeof (FUNUEFI_ELF64_PHDR)) ||
      (Elf->PhNum == 0)) {
    return EFI_LOAD_ERROR;
  }
  if (Elf->PhOff + (UINT64)Elf->PhNum * Elf->PhEntSize > FileSize) {
    return EFI_LOAD_ERROR;
  }

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
FunElfLoadSegments (
  IN CONST FUNUEFI_ELF64_HEADER  *Elf,
  IN CONST UINT8                *FileData,
  IN UINTN                       FileSize,
  IN UINT64                      LoadOffset,
  IN UINT64                      AddressLimit,
  OUT UINT64                    *LoadedStart,
  OUT UINT64                    *LoadedEnd
  )
{
  CONST FUNUEFI_ELF64_PHDR  *Phdr;
  UINTN                     Index;
  UINT64                    SpanStart;
  UINT64                    SpanEnd;
  UINT64                    Dest;
  UINT64                    Start;
  UINT64                    End;
  UINTN                     Pages;
  EFI_PHYSICAL_ADDRESS      Base;
  UINT8                    *Image;
  EFI_STATUS                Status;

  Phdr      = (CONST FUNUEFI_ELF64_PHDR *)(FileData + Elf->PhOff);
  SpanStart = ~(UINT64)0;
  SpanEnd   = 0;

  //
  // First pass: validate and compute the page span covering every segment.
  // Allocating the whole span once avoids overlapping allocations when two
  // segments share a page.
  //
  for (Index = 0; Index < Elf->PhNum; Index++) {
    if (Phdr[Index].Type != FUNUEFI_PT_LOAD) {
      continue;
    }
    if (Phdr[Index].MemSize == 0) {
      continue;
    }
    if (Phdr[Index].FileSize > Phdr[Index].MemSize) {
      return EFI_LOAD_ERROR;
    }
    if (Phdr[Index].Offset + Phdr[Index].FileSize > FileSize) {
      return EFI_LOAD_ERROR;
    }

    Dest  = (Phdr[Index].Paddr != 0) ? Phdr[Index].Paddr : Phdr[Index].Vaddr;
    if (Dest < LoadOffset) {
      return EFI_LOAD_ERROR;
    }
    Dest -= LoadOffset;
    Start = Dest & ~(UINT64)(FUNUEFI_PAGE_SIZE - 1);
    End   = (Dest + Phdr[Index].MemSize + FUNUEFI_PAGE_SIZE - 1) &
            ~(UINT64)(FUNUEFI_PAGE_SIZE - 1);
    if ((AddressLimit != 0) && (End > AddressLimit)) {
      return EFI_LOAD_ERROR;
    }
    if (Start < SpanStart) {
      SpanStart = Start;
    }
    if (End > SpanEnd) {
      SpanEnd = End;
    }
  }

  if ((SpanEnd <= SpanStart) || (SpanStart > (UINT64)(UINTN)~(UINTN)0)) {
    return EFI_LOAD_ERROR;
  }

  Pages = (UINTN)((SpanEnd - SpanStart) / FUNUEFI_PAGE_SIZE);
  Base  = (EFI_PHYSICAL_ADDRESS)SpanStart;
  Status = gBS->AllocatePages (AllocateAddress, EfiLoaderData, Pages, &Base);
  if (EFI_ERROR (Status)) {
    FunPrint (
      L"  AllocatePages at %x (%u pages) failed: %x\r\n",
      (UINTN)SpanStart,
      Pages,
      (UINTN)Status
      );
    return Status;
  }

  Image = (UINT8 *)(UINTN)SpanStart;
  FunZeroMemory (Image, Pages * FUNUEFI_PAGE_SIZE);

  *LoadedStart = SpanStart;
  *LoadedEnd   = SpanEnd;

  for (Index = 0; Index < Elf->PhNum; Index++) {
    if ((Phdr[Index].Type != FUNUEFI_PT_LOAD) || (Phdr[Index].MemSize == 0)) {
      continue;
    }
    Dest = (Phdr[Index].Paddr != 0) ? Phdr[Index].Paddr : Phdr[Index].Vaddr;
    Dest -= LoadOffset;
    FunCopyMemory (
      Image + (UINTN)(Dest - SpanStart),
      FileData + Phdr[Index].Offset,
      (UINTN)Phdr[Index].FileSize
      );
  }

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
FunExitBootServices (
  IN OUT FUNUEFI_BOOT_INFO  *BootInfo
  )
{
  EFI_STATUS  Status;
  VOID       *Map;
  UINTN       MapSize;
  UINTN       MapCapacity;
  UINTN       MapKey;
  UINTN       DescriptorSize;
  UINT32      DescriptorVersion;
  UINTN       Attempt;

  Map                 = NULL;
  MapSize             = 0;
  MapCapacity         = 0;
  MapKey              = 0;
  DescriptorSize      = 0;
  DescriptorVersion   = 0;
  Status              = EFI_LOAD_ERROR;

  for (Attempt = 0; Attempt < FUNUEFI_EXIT_ATTEMPTS; Attempt++) {
    MapSize = MapCapacity;
    Status  = gBS->GetMemoryMap (
                     &MapSize,
                     Map,
                     &MapKey,
                     &DescriptorSize,
                     &DescriptorVersion
                     );
    if (Status == EFI_BUFFER_TOO_SMALL) {
      if (Map != NULL) {
        FunFreePool (Map);
      }
      MapCapacity = MapSize + 4 * DescriptorSize;
      Map         = FunAllocatePool (MapCapacity);
      if (Map == NULL) {
        return EFI_OUT_OF_RESOURCES;
      }
      continue;
    }
    if (EFI_ERROR (Status)) {
      return Status;
    }

    //
    // The memory map can change between GetMemoryMap and ExitBootServices
    // (e.g. timer events): on failure, fetch a fresh map key and retry.
    //
    Status = gBS->ExitBootServices (gImageHandle, MapKey);
    if (!EFI_ERROR (Status)) {
      BootInfo->MemoryMap                  = (UINT64)(UINTN)Map;
      BootInfo->MemoryMapSize              = (UINT64)MapSize;
      BootInfo->MemoryMapDescriptorSize    = (UINT64)DescriptorSize;
      BootInfo->MemoryMapDescriptorVersion = (UINT32)DescriptorVersion;
      return EFI_SUCCESS;
    }
  }

  return Status;
}

EFI_STATUS
FunBootElf (
  IN EFI_FILE_PROTOCOL          *Root,
  IN CONST FUNUEFI_CONFIG_ENTRY *Entry
  )
{
  EFI_STATUS              Status;
  EFI_FILE_PROTOCOL      *File;
  UINT8                  *FileData;
  UINTN                   FileSize;
  FUNUEFI_ELF64_HEADER   *Elf;
  UINTN                   EntryPoint;
  UINTN                   BootArgument;
  UINT64                  AddressLimit;
  UINT64                  LoadedStart;
  UINT64                  LoadedEnd;
#if defined (MDE_CPU_X64)
  BOOLEAN                 Multiboot;
#endif

  File     = NULL;
  FileData = NULL;
  FileSize = 0;

  Status = FunOpenFile (Root, Entry->Path, &File);
  if (EFI_ERROR (Status)) {
    FunPrint (L"  open %s failed: %x\r\n", Entry->Path, (UINTN)Status);
    return Status;
  }

  Status = FunReadFile (File, (VOID **)&FileData, &FileSize);
  File->Close (File);
  if (EFI_ERROR (Status)) {
    FunPrint (L"  read %s failed: %x\r\n", Entry->Path, (UINTN)Status);
    return Status;
  }

  Elf    = (FUNUEFI_ELF64_HEADER *)FileData;
  Status = FunElfValidate (Elf, FileSize);
  if (EFI_ERROR (Status)) {
    FunPrint (L"  %s is not a supported ELF64 image: %x\r\n", Entry->Path, (UINTN)Status);
    FunFreePool (FileData);
    return Status;
  }

  if (Elf->Entry < Entry->LoadOffset) {
    FunPrint (
      L"  entry %x is below load offset %x\r\n",
      (UINTN)Elf->Entry,
      (UINTN)Entry->LoadOffset
      );
    FunFreePool (FileData);
    return EFI_LOAD_ERROR;
  }

  AddressLimit = 0;
  LoadedStart  = 0;
  LoadedEnd    = 0;
#if defined (MDE_CPU_X64)
  Multiboot = FunStrEqual (Entry->BootArg, L"multiboot");
  if (Multiboot) {
    AddressLimit = 0x100000000ULL;
  }
#else
  if (FunStrEqual (Entry->BootArg, L"multiboot")) {
    FunPrint (L"  multiboot is only supported on x86_64\r\n");
    FunFreePool (FileData);
    return EFI_UNSUPPORTED;
  }
#endif

  EntryPoint = (UINTN)(Elf->Entry - Entry->LoadOffset);
  FunPrint (
    L"Loading %s (%u bytes, entry %x, load offset %x)\r\n",
    Entry->Path,
    FileSize,
    EntryPoint,
    (UINTN)Entry->LoadOffset
    );

  Status = FunElfLoadSegments (
             Elf,
             FileData,
             FileSize,
             Entry->LoadOffset,
             AddressLimit,
             &LoadedStart,
             &LoadedEnd
             );
  FunFreePool (FileData);
  if (EFI_ERROR (Status)) {
    FunPrint (L"  ELF segment loading failed: %x\r\n", (UINTN)Status);
    return Status;
  }

  mBootInfo.Magic                     = FUNUEFI_BOOT_INFO_MAGIC;
  mBootInfo.Version                   = FUNUEFI_BOOT_INFO_VERSION;
  mBootInfo.MemoryMap                 = 0;
  mBootInfo.MemoryMapSize             = 0;
  mBootInfo.MemoryMapDescriptorSize   = 0;
  mBootInfo.MemoryMapDescriptorVersion = 0;
  mBootInfo.Reserved                  = 0;
  mBootInfo.AcpiRsdp                  = FunFindConfigurationTable (&mAcpi20TableGuid);
  if (mBootInfo.AcpiRsdp == 0) {
    mBootInfo.AcpiRsdp = FunFindConfigurationTable (&mAcpi10TableGuid);
  }
  mBootInfo.Fdt = FunFindConfigurationTable (&mFdtTableGuid);

#if defined (MDE_CPU_X64)
  if (Multiboot &&
      ((EntryPoint > 0xFFFFFFFFU) || !FunMultibootAddressesValid ())) {
    FunPrint (L"  multiboot requires all addresses below 4 GiB\r\n");
    return EFI_UNSUPPORTED;
  }
#endif

  //
  // The entry argument is either our boot info structure or the device
  // tree (e.g. ArceOS on AArch64 expects x0 = DTB). Some firmware (AAVMF
  // at the time of writing) does not expose the FDT configuration table;
  // in that case pass 0 and let the OS decide.
  //
  if (FunStrEqual (Entry->BootArg, L"fdt")) {
    if (mBootInfo.Fdt == 0) {
      FunPrint (L"  warning: bootarg = fdt, but no device tree was found\r\n");
    }
    BootArgument = (UINTN)mBootInfo.Fdt;
  } else {
    BootArgument = (UINTN)&mBootInfo;
  }

  FunPrint (L"Exiting boot services...\r\n");
  Status = FunExitBootServices (&mBootInfo);
  if (EFI_ERROR (Status)) {
    FunPrint (L"  ExitBootServices failed: %x\r\n", (UINTN)Status);
    return Status;
  }

  //
  // No UEFI services are available from here on.
  //
#if defined (MDE_CPU_X64)
  if (Multiboot) {
    FunBuildMultibootInfo (&mBootInfo, LoadedStart, LoadedEnd);
    FunJumpToMultiboot (
      (UINT32)FunMultibootInfoAddress (),
      (UINT32)EntryPoint
      );
  }
#endif

  FunJumpToEntry (BootArgument, EntryPoint);

  return EFI_LOAD_ERROR;
}
