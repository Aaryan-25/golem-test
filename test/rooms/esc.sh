#!/bin/bash
# esc.sh: a short Esc is the room's, a held one calls Lantern: does Mantle tell them apart (mantle/view/screen.c), whatever the firmware does? A second. Needs clang on a 64-bit Linux.
set -e
here=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; cp "$here/esc.c" "$W"; cd "$W"
python3 "$here/../../builder/pack.py" "$here/../.." mantle.c mantle_all.c tree
sed -i 's/^u64 ticks()/u64 ticks_()/; s/^u64 key_now()/u64 key_now_()/' mantle_all.c
clang -O1 -fno-builtin -w -no-pie -o t esc.c; timeout 60 ./t
