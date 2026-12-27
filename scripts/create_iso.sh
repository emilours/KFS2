# Creates the bootable ISO image with GRUB, from the iso/ folder
# (iso/boot/kernel + iso/boot/grub/grub.cfg).
#
# Options for a minimal image ("no need to be sized like an elephant"):
#  --compress=xz          : compress the GRUB files
#  --install-modules=...  : only the useful modules (multiboot, menu)
#  --locales/fonts/themes : no translations, fonts or themes
# Result: ~600 KB instead of ~5 MB.
grub-mkrescue -o the_chosen_one.iso \
	--compress=xz \
	--install-modules="multiboot normal" \
	--locales="" --fonts="" --themes="" \
	iso
