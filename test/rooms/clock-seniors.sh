#!/bin/bash
# clock-seniors.sh: does a system get out of the clock's call on a slow PC, and does it get every beat (clock-seniors.c)? With gcc's memory guards on. Then the same with two faults planted on purpose (plants.py: beats, lost), and both must be found. "SENIORS8 1" = all of that.
here=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; cd "$W"; export ASAN_OPTIONS=detect_leaks=0
# one NAME: builds it, with the fault NAME in it, and runs it. 0 = good, 1 = it said NO. Everything else (it doesn't build, it crashes) isn't an answer
one()
{
    python3 "$here/../../builder/pack.py" "$here/../.." mantle.c mantle_all.c tree || return 9; sed -i '/^u64 order(u64 which, u64 a, u64 b, u64 c)$/,/^}/c\u64 order(u64 which, u64 a, u64 b, u64 c);' mantle_all.c
    [ -z "$1" ] || python3 "$here/plants.py" mantle_all.c "$1" || return 9
    gcc -g -O1 -std=gnu11 -w -fsanitize=address,undefined -fno-sanitize=alignment,shift,pointer-overflow -fno-sanitize-recover=undefined -I. -I"$here" "$here/clock-seniors.c" -o seniors || return 9
    ./seniors > said 2>&1; r=$?; cat said; grep -q "^12 asked$" said || return 9; return $r
}
one ""; [ $? = 0 ] || { echo "SENIORS8 0"; exit 1; }
for p in beats lost; do one $p; [ $? = 1 ] || { echo "the planted fault \"$p\" wasn't found"; echo "SENIORS8 0"; exit 1; }; echo "found: $p"; done; echo "SENIORS8 1"
