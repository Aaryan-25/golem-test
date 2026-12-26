#!/bin/bash
# pieces.sh: four attacks on the network side of Mantle (pieces.c). "PIECES 1" = 1, 2 and 4 hold. (3 is known and open: a room can learn whether a name exists in the home network.)
here=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; cd "$W"
python3 "$here/../../builder/pack.py" "$here/../.." mantle.c mantle_all.c tree; sed -i '/^u64 order(u64 which, u64 a, u64 b, u64 c)$/,/^}/c\u64 order(u64 which, u64 a, u64 b, u64 c);' mantle_all.c
gcc -g -O1 -std=gnu11 -w -fsanitize=address,undefined -fno-sanitize=alignment,shift,pointer-overflow -fno-sanitize-recover=undefined -I. -I"$here/../.." -DMANTLE='"mantle_all.c"' "$here/pieces.c" -o pieces || exit 1
export ASAN_OPTIONS=detect_leaks=0; bad=0; for a in "1" "2 14400" "4"; do echo "== $a"; ./pieces $a || bad=1; done; echo "== 3 (open)"; ./pieces 3; [ $bad = 0 ] && echo "PIECES 1"
