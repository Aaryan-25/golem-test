#!/bin/bash
# react.sh: what ReactOS's (and Windows') starter asks of a PC, on the pretend PC (react.asm); some minutes at most. No ReactOS is in it. "REACT 1" = every line on the room's screen ends with 1. Needs the same as run.sh. "REACTCD 1" = the same for a CD (needs xorriso).
here=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; nasm -f bin "$here/react.asm" -o "$W/react.img" || exit 1
DISK=react.img LONG=${LONG:-6} timeout 400 bash "$here/run.sh" "${1:-300}" "$W/react.img" </dev/null > "$W/out"; cat "$W/out"
[ "$(grep -cE '(memory|parts|find|who|none|odd|keyboard|mouse|vesa|v86 picture|v86 parts|v86 page) 1' "$W/out")" = 12 ] && grep -q "REACT END" "$W/out" && echo "REACT 1" || echo "REACT 0"
# the second part: the CD, the quick way (reactcd.asm)
mkdir "$W/cd"; nasm -f bin "$here/reactcd.asm" -o "$W/cd/start.bin" && xorriso -as mkisofs -quiet -b start.bin -no-emul-boot -boot-load-size 4 -o "$W/react.iso" "$W/cd" 2>/dev/null
DISK=react.iso LONG=${LONG:-6} timeout 400 bash "$here/run.sh" "${1:-300}" "$W/react.iso" </dev/null > "$W/out2"; cat "$W/out2"
[ "$(grep -cE 'cd (may|read|who|far) 1' "$W/out2")" = 4 ] && echo "REACTCD 1" || echo "REACTCD 0"
