#!/bin/bash
# pictures.sh OUTFOLDER [MODE ...]: little disks that draw patterns, in all kinds of pictures (test/rooms/pictures.asm), and one for the mouse. The pictures of the pretend screen land in OUTFOLDER as PNGs: look at them.
# Modes: 0x13 0x12 0x0d 0x04 0x06 0x99 (mode X) 0x118 0x111 0x103 mouse. Each one takes about 20 seconds. Needs the same as run.sh.
here=$(cd "$(dirname "$0")" && pwd); O=$(realpath -m "$1"); shift; mkdir -p "$O"; W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
for m in ${@:-0x13 0x12 0x0d 0x04 0x06 0x99 0x118 0x111 0x103 mouse}; do
    echo "== $m"; step=3000; mouse=0; [ $m = 0x12 ] && step=6000
    if [ $m = mouse ]; then nasm -f bin "$here/mouse.asm" -o "$W/p.img"; step=200; mouse=15; else nasm -f bin -DMODE=$m "$here/pictures.asm" -o "$W/p.img"; fi
    PICMOUSE=$mouse PICMANY=2 PICSTEP=$step PIC="$O/$m" DISK=p.img bash "$here/run.sh" 200 "$W/p.img" </dev/null | grep "SHOT\|saved and\|STUMBLED\|BAD\|error"
done
