#!/bin/sh
# Test sans fenêtre : démarre le noyau dans QEMU, attend qu'il ait affiché
# son écran, copie la mémoire VGA texte (0xB8000) dans un fichier, puis
# affiche ce texte dans le terminal.
#
# - "-kernel" : QEMU charge lui-même un noyau Multiboot (pas besoin de GRUB,
#   d'ISO ni de Docker).
# - "-display none" : aucune fenêtre.
# - "-monitor stdio" : on pilote QEMU en lui envoyant des commandes du
#   moniteur sur l'entrée standard (pmemsave, puis quit).
#
# Variable facultative KEYS : touches à taper avant la capture, avec les noms
# de touches du moniteur QEMU ("sendkey"), séparées par des espaces :
#   KEYS="h e l p ret" sh scripts/qemu_test.sh
# (ret = Entrée, spc = espace, backspace = effacer)
#
# La mémoire VGA texte fait 80x25 cases de 2 octets : [caractère][couleur].
# On ne garde qu'un octet sur deux (les caractères) pour reconstruire l'écran.

KERNEL=${1:-kernel}
DELAY=${2:-2}
DUMP=$(mktemp)

if [ ! -f "$KERNEL" ]; then
	echo "qemu_test: $KERNEL introuvable" >&2
	exit 1
fi

(sleep "$DELAY"
 for key in $KEYS; do echo "sendkey $key"; sleep 0.1; done
 [ -n "$KEYS" ] && sleep 1
 echo "pmemsave 0xb8000 4000 \"$DUMP\""; sleep 1; echo quit) \
	| qemu-system-i386 -kernel "$KERNEL" -display none -monitor stdio >/dev/null 2>&1

if [ ! -s "$DUMP" ]; then
	echo "qemu_test: aucune mémoire VGA récupérée" >&2
	rm -f "$DUMP"
	exit 1
fi

python3 -c '
import sys
text = open(sys.argv[1], "rb").read()[0::2]
print("+" + "-" * 80 + "+")
for row in range(25):
    print("|" + text[row * 80:(row + 1) * 80].decode("cp437") + "|")
print("+" + "-" * 80 + "+")
' "$DUMP"

rm -f "$DUMP"
