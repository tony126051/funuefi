// funuefi - AArch64 UEFI entry point
//
// The firmware calls uefi_entry() following AAPCS64:
//   x0 = EFI_HANDLE ImageHandle
//   x1 = EFI_SYSTEM_TABLE *SystemTable
//
// Keep SP 16-byte aligned and preserve x29/x30 across the C call.

    .text
    .globl uefi_entry
uefi_entry:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    bl efi_main
    ldp x29, x30, [sp], #16
    ret
