# CLAUDE.md — KFS_2 (école 42)

Ce dépôt part du code de KFS_1 (copié depuis `emilours/kfs1`) et doit ajouter
une **GDT** (Global Descriptor Table) au noyau.

## Contraintes du projet (non négociables)

- **Architecture : i386 (x86 32 bits).** Tout le C est compilé avec `-m32`,
  NASM produit de l'`elf32`, l'édition de liens se fait avec `ld -m elf_i386`.
  Pas de 64 bits, pas d'instructions spécifiques x86_64.
- **Langages : C et NASM uniquement.** Pas de C++, pas d'assembleur GAS/AT&T
  en dehors de petits `asm volatile` inline si vraiment nécessaire (préférer un
  fichier `.asm` NASM).
- **Aucune libc, aucune bibliothèque de l'hôte.** Flags obligatoires :
  `-ffreestanding -fno-builtin -fno-stack-protector -nostdlib -nodefaultlibs`
  (+ `-fno-exceptions -fno-rtti` cités par le sujet, sans effet en C).
  Toute fonction utilitaire (`memset`, `strlen`, `printf`…) est réécrite dans
  `kernel_dir/lib/` avec le préfixe `ft_`. Seuls les en-têtes *freestanding*
  fournis par le compilateur sont tolérés (`<stddef.h>`, `<stdint.h>`) : ils ne
  contiennent que des types/macros, aucun code.
  Vérification : `nm -u kernel` doit être vide.
- **Script de liaison maison** (`linker.ld`) : on n'utilise jamais celui de
  l'hôte.
- **La GDT doit être placée à l'adresse `0x00000800`** et contenir au minimum :
  kernel code, kernel data, kernel stack, user code, user data, user stack
  (+ le descripteur nul obligatoire en entrée 0). Elle doit être déclarée au
  CPU avec `lgdt`, puis les registres de segment rechargés.
- **Rendu < 10 Mo** au total : ne jamais committer d'artefacts de build
  (`*.o`, `kernel`, `*.iso`, dossiers `iso/`).
- Bonus/attendu du sujet : un outil pour afficher la pile noyau de façon lisible.

## Méthode de travail (soutenance)

L'étudiant doit pouvoir **tout expliquer en soutenance**. Donc :

1. **Avancer par petites étapes**, une modification compréhensible à la fois,
   avec un commit par étape.
2. **Expliquer chaque choix en français** : quoi, pourquoi, et quelles
   alternatives ont été écartées. Citer les valeurs magiques (bits d'accès,
   granularité, limites) et leur signification.
3. Ne pas « magiquement » réécrire du code existant de KFS_1 sans le signaler.
4. Vérifier après chaque étape que ça compile (`make bootloader kernel linker`)
   et, si possible, que ça démarre dans QEMU.
5. Commentaires du code en français ou en anglais, mais cohérents dans un
   même fichier.

## Structure actuelle

- `boot.asm` — en-tête Multiboot (GRUB), pile de 8 Ko, appel de `main`.
- `linker.ld` — noyau chargé à 1 Mo, sections `.multiboot`, `.text`, `.data`, `.bss`.
- `kernel_dir/kernel.c` — point d'entrée C `main()`, 4 écrans virtuels.
- `kernel_dir/drivers/` — `screen.c` (VGA texte 0xB8000), `keyboard.c` (polling PS/2).
- `kernel_dir/lib/` — `string.c`, `stdio.c` (`ft_printf`), `stdlib.c` (`ft_itoa`).
- `kernel_dir/debug/stack.c` — `print_kernel_stack()` : mots entre ESP et
  `stack_top` + chaîne des EBP (bornes `stack_bottom`/`stack_top` exportées
  par `boot.asm`, qui met EBP à 0 avant `call main`). Nécessite
  `-fno-omit-frame-pointer` dans les CFLAGS (sinon -O2 supprime les cadres).
- `kernel_dir/gdt/gdt.c` + `includes/gdt.h` — GDT : 7 descripteurs flat
  (nul, kernel code/data/stack, user code/data/stack), préparés dans un
  tableau C puis copiés à `0x800` ; `gdt_init()` est appelé en premier dans
  `main()`.
- `kernel_dir/gdt/gdt_flush.asm` — `lgdt`, DS/ES/FS/GS = 0x10, SS = 0x18,
  far jump CS = 0x08.
- `kernel_dir/debug/gdt_print.c` — `print_gdt()` : lit le GDTR avec `sgdt`,
  affiche CS/DS/SS et décode chaque descripteur.
- `kernel_dir/shell/shell.c` — mini-shell (help, stack, gdt, reboot, halt).
  Il fournit `keyboard_press_key()`, qui remplace la version `weak` du driver.
- `includes/` — en-têtes (`io.h` : `io_inb`/`io_outb`) ; `kfs1.h` regroupe tout et définit `printk*`.
- `scripts/` + `docker-compose.yaml` — création de l'ISO GRUB via Docker.

## Commandes

- `make bootloader kernel linker` — compile le binaire `kernel` (sans ISO).
- `make` — compile, crée l'ISO (Docker) et lance `qemu-system-i386`.
- `make test` — compile puis démarre le noyau dans QEMU **sans fenêtre** (`-kernel`,
  sans GRUB ni Docker) et affiche l'écran VGA dans le terminal
  (`scripts/qemu_test.sh`, nécessite `qemu-system-i386` et `python3`).
  `make test KEYS="g d t ret"` tape des touches (noms `sendkey` de QEMU)
  avant la capture d'écran.
- `make image` — construit l'image rendue `image/kfs2.iso` (~600 Ko) sans
  Docker (`grub-mkrescue` local) ; `make run-image` la démarre dans QEMU.
- `make clean` / `make fclean` — nettoyage (n'efface pas `image/`).
