#!/bin/bash
# watch.sh [HOW MANY DICE] (PLANT=words: only the planted faults with these words; ONLY=ntfs: only this file system): WATCH, what a room changed on its disk (mantle/watch/), beside what was really done. Real file systems, made and changed by Linux' own tools (watch.py); then the same with spoiled disks, and with faults planted on purpose, each of which must be found. Needs to be root (it mounts images). "WATCH 1" = all is right, and every planted fault was found.
here=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d); trap 'umount "$W"/m 2>/dev/null; rm -rf "$W"' EXIT; cd "$W"
python3 "$here/../../builder/pack.py" "$here/../.." mantle.c all.c tree || exit 1
sed -i 's/^u64 ask(u64 list, u64 slot, u64 a, u64 b, u64 c, u64 d, u64 e, u64 f)$/u64 ask(u64 list, u64 slot, u64 a, u64 b, u64 c, u64 d, u64 e, u64 f); u64 ask_real(u64 list, u64 slot, u64 a, u64 b, u64 c, u64 d, u64 e, u64 f)/' all.c
[ "$(grep -c 'ask_real(' all.c)" = 1 ] || { echo "Golem's scripts look different now: mend the line above"; exit 1; }
export ASAN_OPTIONS=detect_leaks=0:allocator_may_return_null=1 UBSAN_OPTIONS=print_stacktrace=1
make_() { gcc -g -O1 -std=gnu11 -w -fno-strict-aliasing -fno-builtin -fsanitize=address,undefined -fno-sanitize=alignment,pointer-overflow -fno-sanitize-recover=undefined -I. -DMANTLE_ALL="\"$1\"" "$here/watch.c" -o "$2"; }
make_ all.c good || exit 1
bad=0; [ -n "${PLANT:-}" ] || { python3 "$here/watch.py" "$W" "${1:-3}" ${ONLY:-}; bad=$?; }
# The planted faults: which file system shows it, a name, what stands in the code, and what stands there instead.
plant() {
    [[ "$2" == *"${PLANT:-}"* ]] || return
    python3 - "$3" "$4" <<'P' || { echo "  NO   $2: the code looks different now, this fault can't be planted"; bad=1; return; }
import sys
s = open("all.c").read(); a, b = sys.argv[1:]
if s.count(a) != 1: raise SystemExit(1)
open("plant.c", "w").write(s.replace(a, b))
P
    mv good good-real; make_ plant.c good || { echo "  NO   $2: it can't be built"; bad=1; mv good-real good; return; }
    if python3 "$here/watch.py" "$W" 2 $1 > said 2>&1; then echo "  NO   planted, and NOT found: $2"; bad=1
    elif ! grep -q "^  NO   " said; then echo "  NO   the test itself stopped: $2"; tail -3 said; bad=1
    else echo "  ok   found: $2 ($(grep -m1 "^  NO   " said | cut -c8-130))"; fi
    mv good-real good
}
if [ -z "${ONLY:-}" ]; then echo "== faults planted on purpose"
plant ntfs "a page is different as a whole, or not at all" 'trace_mask[trace_many] = (u8)bits;' 'trace_mask[trace_many] = 255;'
plant ntfs "nobody asks where the disk ends" 'if (trace_bad || at > trace_size || n > trace_size - at) return 0;' 'if (trace_bad) return 0;'
plant ntfs "a place can have two owners in the sum" 'u64 fresh = bits & (trace_own[k] ^ 255);' 'u64 fresh = bits;'
plant ntfs "the ends of the sectors aren't put back" 'put16(end, get16((u64)b + o + k * 2));' ''
plant ntfs "an attribute's length is believed" 'n % 8 || n > rec - o) return 0;' 'n % 8) return 0;'
plant ntfs "a way back in the runs is taken for a way on" 'by = by | 0xffffffffffffffff << o * 8;' 'by = by + 0;'
plant ntfs "a record used anew is taken for the same file" 'if (was && now && nt_fact(0, NF_TURN) != nt_fact(1, NF_TURN))' 'if (0)'
plant ntfs "other streams are forgotten" 'if (b[o + 9]) {' 'if (b[o + 9] > 200) {'
plant ntfs "small files inside their record aren't compared" '|| nt_fact(0, NF_INSIDE) != nt_fact(1, NF_INSIDE)' ''
plant ntfs "what a room wrote isn't seen: now is as before" 'u64 from = 0; if (other) from = TRACE_BOXES;' 'u64 from = 0; other = 0;'
plant ntfs "the gap before the first partition is left out" 'trace_start_row((u8 *)"(between the start of the disk and the first partition)", before_);' ''
plant ntfs "a started program isn't noticed" 'trace_ran(kind, path); trace_row_ = r;' 'trace_row_ = r;'
plant ntfs "a program that says it's a picture isn't noticed" 'flags = flags | WF_MASKED;' 'flags = flags | 0;'
plant fat16 "the long names aren't read" 'if ((e[11] & 63) == 15) {' 'if (e[11] == 255) {'
plant fat16 "only the first cluster of a file is looked at" 'left--; c = ft_next(1, c); }' 'left = 0; }'
plant fat32 "a file under another name is a new one" 'while (first > 1 && !found_' 'while (0 && !found_'
plant two "the longer list of partitions isn't read" 'if (kind == 0xee) { trace_gpt(); return; }' 'if (kind == 0xee) return;'
plant ext4 "branches of the tree aren't followed down" 'ex_tree(v, q, ex_block[v], deep - 1);' ''
plant ext4 "a step in a folder's list is believed" 'if (step < 8 || step % 4 || step > b - x || n + 8 > step) { trace_odd(); return; }' ''
plant ext4 "an inode used anew is taken for the same file" 'get32(a + 100) == get32(b + 100) &&' ''
plant ext4 "who may run a file isn't compared" 'if (get16(a) != get16(b) ||' 'if ('
fi
[ $bad = 0 ] && echo "WATCH 1" || { echo "WATCH 0"; exit 1; }
