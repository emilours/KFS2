CP := cp
RM := rm -rf
MKDIR := mkdir -pv

#Use a cross-compiler for i386 target
# Flags du sujet adaptes au C : -fno-rtti est refuse par gcc en C (C++ seulement)
CC := gcc
CFLAGS := -m32 -std=gnu99 -O2 -ffreestanding -fno-builtin -fno-stack-protector -nostdlib -nodefaultlibs -fno-exceptions -fno-omit-frame-pointer -Wall -Wextra -c

BIN = kernel
CFG = grub.cfg
ISO_PATH := iso
ISO_NAME := the_chosen_one.iso
BOOT_PATH := $(ISO_PATH)/boot
GRUB_PATH := $(BOOT_PATH)/grub
DOCKER_CONTAINER := kfs_isobuilder

.PHONY: all clean bootloader kernel linker iso run test image run-image fclean re
all: bootloader kernel linker iso run
	@echo Tasks completed.

# Assembling the bootloader:
# - CPUs boot in real mode (16-bit) and need assembly code to initialize
# - The bootloader handles the transition from real mode to protected mode (32-bit)
# - Sets up critical data structures like the GDT (Global Descriptor Table)
# - C code cannot run until the CPU is properly initialized
# - Creates the entry point that BIOS/UEFI will jump to
bootloader: boot.asm kernel_dir/gdt/gdt_flush.asm
	nasm -f elf32 boot.asm -o boot.o
	nasm -f elf32 kernel_dir/gdt/gdt_flush.asm -o gdt_flush.o

# Compiling the kernel:
# - Contains your actual kernel logic (memory management, process handling, etc.)
# -m32 ensures 32-bit compatibility with your bootloader
# -c creates an object file (not an executable) since it needs special linking
kernel: kernel_dir/kernel.c kernel_dir/drivers/screen.c kernel_dir/lib/string.c kernel_dir/lib/stdio.c kernel_dir/lib/stdlib.c kernel_dir/drivers/keyboard.c kernel_dir/debug/stack.c kernel_dir/shell/shell.c kernel_dir/debug/gdt_print.c kernel_dir/gdt/gdt.c
	$(CC) $(CFLAGS) kernel_dir/kernel.c -o kernel.o
	$(CC) $(CFLAGS) kernel_dir/drivers/screen.c -o screen.o
	$(CC) $(CFLAGS) kernel_dir/lib/string.c -o string.o
	$(CC) $(CFLAGS) kernel_dir/lib/stdio.c -o stdio.o
	$(CC) $(CFLAGS) kernel_dir/lib/stdlib.c -o stdlib.o
	$(CC) $(CFLAGS) kernel_dir/drivers/keyboard.c -o keyboard.o
	$(CC) $(CFLAGS) kernel_dir/debug/stack.c -o stack.o
	$(CC) $(CFLAGS) kernel_dir/shell/shell.c -o shell.o
	$(CC) $(CFLAGS) kernel_dir/debug/gdt_print.c -o gdt_print.o
	$(CC) $(CFLAGS) kernel_dir/gdt/gdt.c -o gdt.o

# Linking everything together:
# - Memory layout control: Kernels need to be loaded at specific memory addresses
# - Section ordering: Bootloader code must come first, kernel code after
# - No standard library: Regular executables expect libc, kernels run bare metal
# - Custom entry point: could be main() or wherever your bootloader jumps
linker: linker.ld boot.o kernel.o screen.o string.o stdio.o stdlib.o keyboard.o stack.o shell.o gdt_print.o gdt.o gdt_flush.o
	ld -m elf_i386 -T linker.ld -o $(BIN) boot.o kernel.o screen.o string.o stdio.o stdlib.o keyboard.o stack.o shell.o gdt_print.o gdt.o gdt_flush.o

# Create a bootable ISO image using GRUB
iso: bootloader kernel linker
	$(MKDIR) scripts/$(GRUB_PATH)
	$(CP) $(BIN) scripts/$(BOOT_PATH)
	$(CP) $(CFG) scripts/$(GRUB_PATH)
# Validates that the kernel binary is Multiboot-compliant
#	grub-file --is-x86-multiboot $(BOOT_PATH)/$(BIN)
	./scripts/check_multiboot.sh
# Creates a bootable ISO file that we can mount in a virtual machine (QEMU)
#	grub-mkrescue -o $(ISO_NAME) $(ISO_PATH)
	docker compose -f docker-compose.yaml up -d --build
	docker wait $(DOCKER_CONTAINER)

run: iso
	$(CP) scripts/$(ISO_NAME) .
	qemu-system-i386 -cdrom $(ISO_NAME)

# Test rapide sans fenêtre, sans GRUB, sans Docker :
# QEMU charge directement le noyau Multiboot (-kernel), puis le script
# affiche dans le terminal le contenu de l'écran VGA.
# Touches à taper (noms QEMU) : make test KEYS="h e l p ret"
test: bootloader kernel linker
	KEYS="$(KEYS)" sh ./scripts/qemu_test.sh $(BIN)

# Image virtuelle rendue avec le projet (sujet, chapitre VII), sans Docker :
# même arborescence et même script que la cible iso, mais grub-mkrescue
# local (paquets grub-pc-bin, grub-common, xorriso). Rangée dans image/
# pour que clean (qui supprime *iso à la racine) ne l'efface pas.
IMAGE := image/kfs2.iso
image: bootloader kernel linker
	$(MKDIR) scripts/$(GRUB_PATH) image
	$(CP) $(BIN) scripts/$(BOOT_PATH)
	$(CP) $(CFG) scripts/$(GRUB_PATH)
	./scripts/check_multiboot.sh
	cd scripts && sh ./create_iso.sh
	$(CP) scripts/$(ISO_NAME) $(IMAGE)
	@du -h $(IMAGE)

# Démarre l'image rendue (GRUB puis le noyau)
run-image:
	qemu-system-i386 -cdrom $(IMAGE)

clean:
	$(RM) *.o $(BIN) *iso
	docker compose -f docker-compose.yaml down

fclean: clean
	$(RM) ./scripts/iso ./scripts/$(ISO_NAME)
	docker system prune -af

re: fclean all