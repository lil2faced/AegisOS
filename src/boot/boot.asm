global start
extern kmain

MB_ALIGN     equ 1<<0
MB_MEMINFO   equ 1<<1
MB_MAGIC     equ 0x1BADB002
MB_FLAGS     equ MB_ALIGN | MB_MEMINFO
MB_CHECKSUM  equ -(MB_MAGIC + MB_FLAGS)

section .multiboot
align 4
    dd MB_MAGIC
    dd MB_FLAGS
    dd MB_CHECKSUM

section .text
start:
    mov esp, stack_top
    push 0
    popf

    push ebx            ; multiboot info pointer
    push eax            ; magic
    call kmain
    add esp, 8

.halt:
    cli
    hlt
    jmp .halt

section .bss
align 16
stack_bottom:
    resb 8192
stack_top:
