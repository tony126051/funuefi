# funuefi - jump to a loaded OS entry point
#
# VOID FunJumpToEntry (FUNUEFI_BOOT_INFO *BootInfo, UINTN Entry);
# Microsoft x64 ABI: RCX = BootInfo, RDX = Entry.
# The OS entry point follows the System V ABI: RDI = BootInfo.

    .text
    .globl FunJumpToEntry
FunJumpToEntry:
    movq %rcx, %rdi
    jmpq *%rdx
