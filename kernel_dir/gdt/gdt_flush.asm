; void gdt_flush(const struct gdt_ptr *gdtr);
;
; En assembleur car le C ne sait pas exprimer :
;  - lgdt (charger le registre GDTR) ;
;  - le rechargement de CS, qui exige un saut lointain (far jump).
;
; Après lgdt, chaque registre de segment garde une copie cachée de son
; ancien descripteur (celui de GRUB). Il faut donc les recharger un par un
; pour que le processeur relise notre table.

bits 32
section .text
global gdt_flush

gdt_flush:
        mov eax, [esp + 4]      ; 1er argument : adresse de la structure gdtr
        lgdt [eax]              ; GDTR <- limite (16 bits) + base (32 bits)

        mov ax, 0x10            ; sélecteur kernel data (ligne 2)
        mov ds, ax
        mov es, ax
        mov fs, ax
        mov gs, ax
        mov ax, 0x18            ; sélecteur kernel stack (ligne 3)
        mov ss, ax

        jmp 0x08:.reload_cs     ; far jump : CS <- 0x08 (kernel code, ligne 1)
.reload_cs:
        ret
