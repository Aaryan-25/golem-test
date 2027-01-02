#!/bin/bash
# lists-seniors.sh: a stranger's words in our lists (S5, S6), and the permission UEFI, tried by lists-seniors.c with gcc's memory guards on. "LISTS 1" = all of it holds. CODE=folder: another version of Mantle.
here=$(cd "$(dirname "$0")" && pwd); code=${CODE:-$here/../..}; W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; cd "$W"
python3 "$here/../../builder/pack.py" "$code" mantle.c mantle_all.c tree; sed -i '/^u64 order(u64 which, u64 a, u64 b, u64 c)$/,/^}/c\u64 order(u64 which, u64 a, u64 b, u64 c);' mantle_all.c
gcc -g -O1 -std=gnu11 -w -fsanitize=address,undefined -fno-sanitize=alignment,shift,pointer-overflow -fno-sanitize-recover=undefined -I. -I"$here/../.." -DMANTLE='"mantle_all.c"' "$here/lists-seniors.c" -o lists || exit 1
export ASAN_OPTIONS=detect_leaks=0; bad=0; for a in 1 2 3 4; do echo "== $a"; ./lists $a 2>&1 | head -20; [ ${PIPESTATUS[0]} = 0 ] || bad=1; done; [ $bad = 0 ] && echo "LISTS 1" || { echo "LISTS 0"; exit 1; }
