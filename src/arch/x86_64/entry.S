# funuefi - x86_64 UEFI entry point
#
# The firmware calls uefi_entry() using the Microsoft x64 calling convention:
#   RCX = EFI_HANDLE ImageHandle
#   RDX = EFI_SYSTEM_TABLE *SystemTable
#
# At entry RSP % 16 == 8 (the firmware's call pushed a return address).
# Before calling into C we reserve the 32-byte shadow space required by the
# Microsoft x64 ABI plus 8 bytes of padding to restore 16-byte alignment.

    .text
    .globl uefi_entry
uefi_entry:
    subq $40, %rsp
    call efi_main
    addq $40, %rsp
    ret
