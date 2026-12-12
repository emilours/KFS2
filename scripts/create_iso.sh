# Crée l'image ISO amorçable avec GRUB, à partir du dossier iso/
# (iso/boot/kernel + iso/boot/grub/grub.cfg).
#
# Options pour une image minimale ("no need to be sized like an elephant") :
#  --compress=xz          : compresse les fichiers de GRUB
#  --install-modules=...  : seulement les modules utiles (multiboot, menu)
#  --locales/fonts/themes : pas de traductions, polices ni thèmes
# Résultat : ~600 Ko au lieu de ~5 Mo.
grub-mkrescue -o the_chosen_one.iso \
	--compress=xz \
	--install-modules="multiboot normal" \
	--locales="" --fonts="" --themes="" \
	iso
