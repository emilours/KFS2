bits 32

section .multiboot               ;according to multiboot spec
        dd 0x1BADB002            ;set magic number for bootloader
        dd 0x0                   ;set flags
        dd - (0x1BADB002 + 0x0)  ;set checksum

section .text
global start
extern main                      ;defined in the C file
global stack_bottom              ;used by print_kernel_stack()
global stack_top

start:
        cli                      ;block interrupts
        mov esp, stack_space     ;set stack pointer
        xor ebp, ebp             ;ebp = 0 : end marker of the EBP chain
        call main
        hlt                      ;halt the CPU

section .bss
alignb 16
stack_bottom:                    ;lowest address of the stack
resb 8192                        ;8KB for stack
stack_space:                     ;the stack grows down from here
stack_top: