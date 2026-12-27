; void gdt_flush(const struct gdt_ptr *gdtr);
;
; Written in assembly because C cannot express:
;  - lgdt (load the GDTR register);
;  - reloading CS, which requires a far jump.
;
; After lgdt, each segment register still holds a hidden copy of its old
; descriptor (GRUB's one). They must be reloaded one by one so that the
; CPU reads our table again.

bits 32
section .text
global gdt_flush

gdt_flush:
        mov eax, [esp + 4]      ; 1st argument: address of the gdtr structure
        lgdt [eax]              ; GDTR <- limit (16 bits) + base (32 bits)

        mov ax, 0x10            ; kernel data selector (entry 2)
        mov ds, ax
        mov es, ax
        mov fs, ax
        mov gs, ax
        mov ax, 0x18            ; kernel stack selector (entry 3)
        mov ss, ax

        jmp 0x08:.reload_cs     ; far jump: CS <- 0x08 (kernel code, entry 1)
.reload_cs:
        ret
