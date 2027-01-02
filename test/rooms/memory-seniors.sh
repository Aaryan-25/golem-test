#!/bin/bash
# memory-seniors.sh [LAYOUTS]: how a room's memory is put together (M1), and the page of ones under the picture's window (M2). The last line of a table at the room's end (M3). "MEMORY 1" = all good.
here=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; cd "$W"
python3 "$here/../../builder/pack.py" "$here/../.." mantle.c mantle_all.c tree; sed -i '/^u64 order(u64 which, u64 a, u64 b, u64 c)$/,/^}/c\u64 order(u64 which, u64 a, u64 b, u64 c);' mantle_all.c
G="gcc -O1 -std=gnu11 -w -I. -I$here/../.. -DMANTLE=\"mantle_all.c\""
S="-g -fsanitize=address,undefined -fno-sanitize=alignment,shift,pointer-overflow"; $G $S "$here/memory-seniors.c" -o one && $G $S "$here/memory-reach.c" -o reach && $G "$here/memory-dice.c" -o dice || exit 1
export ASAN_OPTIONS=detect_leaks=0; bad=0; for mb in 64 65 66; do ./one 1 $mb || bad=1; done; ./one 2 || bad=1; ./one 3 || bad=1; ./reach 3000 || bad=1; ./dice "${1:-500000}" || bad=1
[ $bad = 0 ] && echo "MEMORY 1" || { echo "MEMORY 0"; exit 1; }
