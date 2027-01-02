#!/bin/bash
# picture-seniors.sh [SEED] [ROOMS]: the picture card with 16 MB, the one with 4 MB as it always was, and a save from before there was a choice (old-4mb.room.gz). With gcc's memory guards on. "PICTURE 1" = all good. TREE=/other/golem6: try that Mantle instead.
here=$(cd "$(dirname "$0")" && pwd); tree=${TREE:-$here/../..}; W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; cd "$W"
python3 "$tree/builder/pack.py" "$tree" mantle.c mantle_all.c tree; sed -i '/^u64 order(u64 which, u64 a, u64 b, u64 c)$/,/^}/c\u64 order(u64 which, u64 a, u64 b, u64 c);' mantle_all.c
gcc -g -O1 -std=gnu11 -w -fsanitize=address,undefined -fno-sanitize=alignment,shift,pointer-overflow -fno-sanitize-recover=undefined -I. -I"$here/../.." -DMANTLE='"mantle_all.c"' "$here/picture-seniors.c" -o seniors || exit 1
export ASAN_OPTIONS=detect_leaks=0:quarantine_size_mb=64; [ -n "$MAKE" ] && { ./seniors 0 "$MAKE"; exit; }
gzip -dc "$here/old-4mb.room.gz" > old.room; bad=0
for a in "1 old.room" 2 3 4 5 6 "7 ${1:-1} ${2:-60}"; do echo "== $a"; ./seniors $a > out 2>&1; r=$?; grep -v "^ *#[6-9]\|^  0x\|^=>" out | head -${LINES_:-40}; [ $r = 0 ] || bad=1; done
[ $bad = 0 ] && echo "PICTURE 1" || { echo "PICTURE 0"; exit 1; }
