#!/bin/bash
# pulled-seniors.sh: the pendrive is pulled out at every single step of a save (K4, notes/AUDIT-1JAN.md): does Mantle answer before Golem's timer switches the PC off, and is the room still told to stand still afterwards? "PULLED 1" = yes, each time.
here=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; cd "$W"
python3 "$here/../../builder/pack.py" "$here/../.." mantle.c mantle_all.c tree; sed -i '/^u64 order(u64 which, u64 a, u64 b, u64 c)$/,/^}/c\u64 order(u64 which, u64 a, u64 b, u64 c);' mantle_all.c
gcc -g -O1 -std=gnu11 -w -fsanitize=address,undefined -fno-sanitize=alignment,shift,pointer-overflow -I. -I"$here/../.." -DMANTLE='"mantle_all.c"' "$here/pulled-seniors.c" -o pulled || exit 1
export ASAN_OPTIONS=detect_leaks=0; bad=0; for a in 1 2; do ./pulled $a || bad=1; done; [ $bad = 0 ] && echo "PULLED 1" || { echo "PULLED 0"; exit 1; }
