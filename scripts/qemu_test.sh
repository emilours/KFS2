#!/bin/sh
# Headless test: boots the kernel in QEMU, waits until it has displayed
# its screen, copies the VGA text memory (0xB8000) to a file, then
# prints that text in the terminal.
#
# - "-kernel": QEMU loads a Multiboot kernel by itself (no need for GRUB,
#   an ISO or Docker).
# - "-display none": no window.
# - "-monitor stdio": QEMU is controlled by sending monitor commands on
#   its standard input (pmemsave, then quit).
#
# Optional variable KEYS: keys to type before the capture, using the QEMU
# monitor key names ("sendkey"), separated by spaces:
#   KEYS="h e l p ret" sh scripts/qemu_test.sh
# (ret = Enter, spc = space, backspace = erase)
#
# The VGA text memory is 80x25 cells of 2 bytes: [character][color].
# Only every other byte (the characters) is kept to rebuild the screen.

KERNEL=${1:-kernel}
DELAY=${2:-2}
DUMP=$(mktemp)

if [ ! -f "$KERNEL" ]; then
	echo "qemu_test: $KERNEL not found" >&2
	exit 1
fi

(sleep "$DELAY"
 for key in $KEYS; do echo "sendkey $key"; sleep 0.1; done
 [ -n "$KEYS" ] && sleep 1
 echo "pmemsave 0xb8000 4000 \"$DUMP\""; sleep 1; echo quit) \
	| qemu-system-i386 -kernel "$KERNEL" -display none -monitor stdio >/dev/null 2>&1

if [ ! -s "$DUMP" ]; then
	echo "qemu_test: no VGA memory captured" >&2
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
