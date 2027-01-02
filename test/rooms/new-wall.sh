#!/bin/bash
# new-wall.sh SEEDS: every new room gets the whole second wall, an older one keeps what its file says, and it can be switched off (new-wall.c). Two minutes, on any computer. "NEW-WALL 1" = all of it holds.
# PLANTED=1 (with 10 seeds, five minutes): seven faults, one after the other, planted into copies of the code: each must be found. "NEW-WALL PLANTS 1" = all were.
here=$(cd "$(dirname "$0")" && pwd); root=$here/../..; W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; n=${1:-100}
# build FOLDER: the three programs from the code in this folder
build() { local c=$1 k=0 p; for p in lantern mantle golem; do k=$((k+1)); mkdir -p "$c/b$k"; python3 "$root/builder/pack.py" "$c" $p.c "$c/b$k/all.c" "$c/b$k/tree" || return 2
    # (the files lie in memory: the real ones step aside under another name)
    sed -i -E 's/^(u64|void|u8 \*)( ?)(open|close|exists|make_folder|delete|write_file|read_file|next_in)\(([^;]*)$/\1\2\3(\4; \1\2\3_real(\4/; s/^(u64|void) (exists|make_folder|close|next_in)\(([^){;]*)\) \{/\1 \2(\3); \1 \2_real(\3) {/; s/^void give\(u8 \*p\) \{/void give(u8 *p); void give_real(u8 *p) {/; s/^(u8 \*)take\(u64 (n|size)\)$/\1take(u64 \2); \1take_real(u64 \2)/; s/^void show_n\(u8 \*t, u64 n\)$/void show_n(u8 *t, u64 n); void show_n_real(u8 *t, u64 n)/' "$c/b$k/all.c"
    sed -i 's/^#include "/\/\/#include "/' "$c/b$k/all.c"
    gcc -g -O1 -std=gnu11 -w -fno-builtin -fsanitize=address,undefined -fno-sanitize=alignment,shift,pointer-overflow -fno-sanitize-recover=undefined -DWHO=$k -I"$c/b$k" "$here/new-wall.c" -o "$c/t$k" || return 2; done; }
run() { local k r=0; for k in 1 2 3; do ASAN_OPTIONS=detect_leaks=0 "$1/t$k" $n 2>&1 || r=1; done; return $r; }
copy_() { mkdir -p "$1"; (cd "$root" && tar cf - golem.c lantern.c mantle.c golem lantern mantle carapace drivers needle eye spider) | tar xf - -C "$1"; }
if [ -z "$PLANTED" ]; then copy_ "$W/c"; build "$W/c" || { echo "NEW-WALL: it can't be built"; exit 2; }; run "$W/c" && echo "NEW-WALL 1" && exit 0; echo "NEW-WALL 0"; exit 1; fi
bad=0; k=0
while IFS='~' read -r name file from to; do
    k=$((k+1)); c=$W/p$k; copy_ "$c"; F=$from T=$to python3 - "$c/$file" <<'P' || { echo "NO   $name: couldn't be planted"; bad=1; continue; }
import os, sys; p = sys.argv[1]; s = open(p).read(); a, b = os.environ["F"], os.environ["T"]
if s.count(a) != 1: sys.exit(1)
open(p, "w").write(s.replace(a, b))
P
    build "$c" >/dev/null 2>&1 || { echo "NO   $name: it can't be built"; bad=1; continue; }
    run "$c" > "$W/said"; r=$?; if [ $r = 1 ] && grep -q "^NO " "$W/said"; then echo "found  $name: $(grep -m1 "^NO " "$W/said" | cut -c1-140)"; else echo "NO   $name: NOT FOUND"; tail -3 "$W/said"; bad=1; fi; rm -rf "$c"
done <<'L'
NEW ROOM forgets the wall~lantern/menu/rooms.c~may_default(); may_new_wall(); u64 m~may_default(); u64 m
mantle may new forgets it~mantle/walls/may.c~may_default(); may_new_wall(); put64~may_default(); put64
the browser's room forgets it~carapace/github/get.c~second wall full\r\n~
only half of it~mantle/walls/rights.c~put64((u64)may_next + MA_SECOND, 2);~put64((u64)may_next + MA_SECOND, 1);
older rooms get it unasked~mantle/walls/rights.c~void may_default() { fill(may_next, 0, MA_ROOM); }~void may_default() { fill(may_next, 0, MA_ROOM); put64((u64)may_next + MA_SECOND, 2); }
SETTINGS doesn't know full~lantern/sets/more.c~no yes full | full~no yes | no
Enter never gets to full~lantern/menu/rooms.c~i == RIGHT_SECOND && next_is(MA_SECOND) == 1) add~i == RIGHT_SECOND && next_is(MA_SECOND) == 9) add
L
[ $k = 7 ] && [ $bad = 0 ] && echo "NEW-WALL PLANTS 1" && exit 0; echo "NEW-WALL PLANTS 0"; exit 1
