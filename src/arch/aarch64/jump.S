// funuefi - jump to a loaded OS entry point
//
// VOID FunJumpToEntry (UINTN Argument, UINTN Entry);
// AAPCS64: x0 = Argument, x1 = Entry.
// The OS entry point receives x0 = Argument.

    .text
    .globl FunJumpToEntry
FunJumpToEntry:
    br x1
