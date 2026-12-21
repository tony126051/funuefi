// funuefi - jump to a loaded OS entry point
//
// VOID FunJumpToEntry (FUNUEFI_BOOT_INFO *BootInfo, UINTN Entry);
// AAPCS64: x0 = BootInfo, x1 = Entry.
// The OS entry point receives x0 = BootInfo.

    .text
    .globl FunJumpToEntry
FunJumpToEntry:
    br x1
