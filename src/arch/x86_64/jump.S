# funuefi - jump to a loaded OS entry point
#
# VOID FunJumpToEntry (UINTN Argument, UINTN Entry);
# Microsoft x64 ABI: RCX = Argument, RDX = Entry.
# The OS entry point follows the System V ABI: RDI = Argument.

    .text
    .globl FunJumpToEntry
FunJumpToEntry:
    movq %rcx, %rdi
    jmpq *%rdx
