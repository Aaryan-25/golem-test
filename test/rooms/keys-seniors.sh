#!/bin/bash
# keys-seniors.sh: are the small faults of keyboard, mouse and clocks there (keys-seniors.c)? 1 behind a name = it's there. "SENIORS7 1" = all were asked, and nothing went outside its memory.
here=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; cd "$W"
python3 "$here/../../builder/pack.py" "$here/../.." mantle.c mantle_all.c tree; sed -i '/^u64 order(u64 which, u64 a, u64 b, u64 c)$/,/^}/c\u64 order(u64 which, u64 a, u64 b, u64 c);' mantle_all.c
gcc -g -O1 -std=gnu11 -w -fsanitize=address,undefined -fno-sanitize=alignment,shift,pointer-overflow -fno-sanitize-recover=undefined -I. -I"$here" "$here/keys-seniors.c" -o seniors || exit 1
ASAN_OPTIONS=detect_leaks=0 ./seniors && echo "SENIORS7 1"
