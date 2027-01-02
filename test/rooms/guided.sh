#!/bin/bash
# guided.sh FOLDER SECONDS: Mantle against dice that learn (guided.c says more). FOLDER keeps the tries that reached something new; the next run goes on from there. "GUIDED 1" = nothing was found. Otherwise the first lines about it, and the try itself stays in FOLDER.found. guided.sh FILE does one try again. TIGHT=1, BIG=1, PLANT=name: as in native.sh. CHECK=1: each try twice. It needs clang 18 or newer.
set -e
here=$(cd "$(dirname "$0")" && pwd); to=$(realpath -m "${1:?guided.sh FOLDER SECONDS}"); W=${W:-/tmp/guided-rooms}; mkdir -p "$W"
PACK=1 W="$W" TIGHT=$TIGHT bash "$here/native.sh"; cd "$W"
# (guided.c stands between Mantle and some of its tools: the dice, where a place of the room lies, and copying and filling, which would be very slow under the guards)
sed -i 's/^u64 roll(u64 n) {/u64 roll(u64 n); u64 dice_roll(u64 n) {/; s/^void bad(u8 \*what) {/& bad_heard(what);/; s/^u64 ram(u64 p)$/u64 ram(u64 p); u64 ram_there(u64 p)/; s/^void copy(u8 \*to, u8 \*from, u64 n)$/void copy(u8 *to, u8 *from, u64 n) { memmove(to, from, n); } void slow_copy(u8 *to, u8 *from, u64 n)/; s/^void fill(u8 \*to, u64 value, u64 n)$/void fill(u8 *to, u64 value, u64 n) { memset(to, (int)value, n); } void slow_fill(u8 *to, u64 value, u64 n)/' mantle_all.c
# (small loops over whole pages and pictures: the guards stay on, but nobody counts in there. Numbers of 2, 4 and 8 bytes: in one go)
sed -i -E 's/^(u64|void) \*?(marks_on|empty_page_|stretch_row|dot|page_row|page_dot|same_bytes)\(.*/__attribute__((no_sanitize("coverage"))) &/; s/^u64 get(16|32|64)\(u64 at\) \{.*/u64 get\1(u64 at) { uint\1_t n; memcpy(\&n, (u8 *)at, sizeof n); return n; }/; s/^void put(16|32|64)\(u64 at, u64 n\) \{.*/void put\1(u64 at, u64 n) { uint\1_t m = n; memcpy((u8 *)at, \&m, sizeof m); }/' mantle_all.c
${CLANG:-clang} ${TIGHT:+-DTIGHT} ${BIG:+-DBIG} -g -O2 -std=gnu11 -w -fno-pie -no-pie -fsanitize=fuzzer,address,undefined -fno-sanitize=alignment,shift,pointer-overflow,function -fno-sanitize-recover=undefined $MORE -I. -I"$here" "$here/guided.c" -o guided
export ASAN_OPTIONS=detect_leaks=0:quarantine_size_mb=16:allocator_may_return_null=1:max_malloc_fill_size=0 UBSAN_OPTIONS=print_stacktrace=1
[ -f "$to" ] && exec ./guided "$to"
mkdir -p "$to" "$to.found"
# (an empty folder: 96 long rows of any bytes to begin with, always the same ones; and 200 rows of only two: a room in which the old dice do everything. Without those, a disk that is one sector too long wasn't found in ten minutes, with them in one)
[ -n "$(ls "$to")" ] || python3 -c "
import random, sys
for i in range(96): open(sys.argv[1] + '/first%d' % i, 'wb').write(bytes([i * 37 % 256]) + random.Random(i).randbytes(350 * (1 + i % 12) - i % 2))
for i in range(200): open(sys.argv[1] + '/short%d' % i, 'wb').write(bytes([i % 136, i * 91 % 256]))" "$to"
if ./guided -max_total_time="${2:-60}" -max_len=8192 -len_control=0 -use_value_profile=1 -timeout=20 -rss_limit_mb=3000 -print_final_stats=1 -artifact_prefix="$to.found/" "$to" > "$W/log" 2>&1; then tail -9 "$W/log" | grep 'Done\|runs\|units_added'; echo "GUIDED 1"
else grep -v '^#[0-9]*[[:space:]]' "$W/log" | grep -m1 -A25 'ERROR\|runtime error\|GUIDED\|OUTSIDE'; ls -t "$to.found" | head -1; echo "GUIDED 0"; exit 1; fi
