# funuefi - enter 32-bit protected mode and hand off to a Multiboot1 kernel
#
# VOID FunJumpToMultiboot (UINT32 Info, UINT32 Entry);
# Microsoft x64 ABI: ECX = Info, EDX = Entry.
#
# The target is entered with:
#   EAX = 0x2BADB002 (multiboot bootloader magic)
#   EBX = Info (physical address, below 4 GiB)
#   32-bit protected mode, paging disabled.

    .text
    .globl FunJumpToMultiboot
FunJumpToMultiboot:
    cli
    movl %ecx, %ebx           # EBX <- multiboot info
    movl %edx, %ebp          # EBP <- 32-bit entry point
    leaq mb_stack_end(%rip), %rsi

    lgdt gdt_desc(%rip)

    #
    # Far return to a 32-bit code segment. From there the CPU is in
    # compatibility mode and REX prefixes are ignored, so plain 32-bit
    # instructions keep working while we leave long mode.
    #
    pushq $0x08
    leaq 1f(%rip), %rax
    pushq %rax
    lretq

1:
    movw $0x10, %ax
    movw %ax, %ds
    movw %ax, %es
    movw %ax, %ss
    movw %ax, %fs
    movw %ax, %gs
    movq %rsi, %rsp

    #
    # Leave long mode: clear CR0.PG, then EFER.LME, then CR4.PAE.
    # These are encoded as 64-bit instructions; REX.W is ignored while
    # running in 32-bit compatibility mode.
    #
    movq %cr0, %rax
    andl $0x7FFFFFFF, %eax
    movq %rax, %cr0

    movl $0xC0000080, %ecx
    rdmsr
    andl $~0x100, %eax
    wrmsr

    movq %cr4, %rax
    andl $~0x20, %eax
    movq %rax, %cr4

    movl $0x2BADB002, %eax
    jmp *%rbp

    .data
    .align 8
gdt:
    .quad 0
    .quad 0x00CF9A000000FFFF    # 32-bit code, ring 0
    .quad 0x00CF92000000FFFF    # 32-bit data, ring 0
gdt_end:
gdt_desc:
    .word gdt_end - gdt - 1
    .quad gdt

    .bss
    .align 16
mb_stack:
    .skip 16384
mb_stack_end:
