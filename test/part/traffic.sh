#!/bin/bash
# traffic.sh [HOW MANY DICE]: the table of the internet's traffic against a second counter (traffic.c), and then the same with faults planted on purpose, each of which must be found. "TRAFFIC 1" = all is right, and every planted fault was found.
here=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; cd "$W"
python3 "$here/../../builder/pack.py" "$here/../.." golem.c golem_all.c tree || exit 1
sed -i 's/^u64 air_put(u8 \*h, u8 \*p, u64 n, u64 quick)$/u64 air_put(u8*,u8*,u64,u64); u64 air_put_real(u8 *h, u8 *p, u64 n, u64 quick)/' golem_all.c
[ "$(grep -c 'air_put_real(' golem_all.c)" = 1 ] || { echo "Golem's scripts look different now: mend the line above"; exit 1; }
# Nobody else may speak to the two drivers: only these places do.
n=$(cat "$here"/../../golem/*.c "$here"/../../{golem,drivers,carapace}/*/*.c | grep -v "^ *//" | grep -cE "ask\(data, 8,|[^_a-z]air_put\(h, b, m, 1\)"); [ "$n" = 3 ] || { echo "$n places hand packets to a driver (should be 3): is the new one counted?"; exit 1; }
export ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=print_stacktrace=1
make_() { gcc -g -O1 -std=gnu11 -w -fno-strict-aliasing -fno-builtin -fsanitize=address,undefined -fno-sanitize=alignment,shift,pointer-overflow -fno-sanitize-recover=undefined -I. -DGOLEM_ALL="\"$1\"" "$here/traffic.c" -o "$2"; }
make_ golem_all.c good || exit 1; bad=0
for d in $(seq 1 "${1:-3}"); do ./good "$d" > said 2>&1; r=$?; if [ "$d" = 1 ] || [ $r != 0 ]; then head -60 said; fi; [ $r = 0 ] && grep -q "switched off again" said || { echo "dice $d: NO"; bad=1; }; done
# The planted faults: a name, what stands in the code, and what stands there instead.
plant() {
    python3 - "$2" "$3" <<'P' || { echo "  NO   $1: the code looks different now, this fault can't be planted"; bad=1; return; }
import sys
s = open("golem_all.c").read(); a, b = sys.argv[1:]
if s.count(a) != 1: raise SystemExit(1)
open("plant.c", "w").write(s.replace(a, b))
P
    make_ plant.c plant || { echo "  NO   $1: it can't be built"; bad=1; return; }
    if ./plant 1 > said 2>&1; then echo "  NO   planted, and NOT found: $1"; bad=1; else echo "  ok   found: $1 ($(grep -m1 -oE 'NO  .*|ERROR: AddressSanitizer: [a-z-]*|runtime error: .*' said | cut -c1-90))"; fi
}
echo "== faults planted on purpose"
plant "the phone counts what it didn't take" 'else count_unsent();' 'else count_packet(out + 44, size, 0);'
plant "the Wi-Fi isn't counted" 'count_packet(e, size, 0); return 1;' 'return 1;'
plant "what comes over the Wi-Fi isn't counted" 'if (!air_next()) return 0; count_packet(packet, packet_size, 1); return 1;' 'return air_next();'
plant "a row that goes takes its bytes along" 'put64(to + TR_IN, get64(to + TR_IN) + get64(r + TR_IN));' ''
plant "the biggest row goes, not the smallest" 'if (size < best) {' 'if (best == 0xffffffffffffffff || size > best) {'
plant "a full shelf: the first row always goes" 'if (size < best) { best = size; least = i; }' ''
plant "a room's packets count as Golem's" 'u64 shelf = SHELF_GOLEM; if (count_guest) shelf = SHELF_ROOMS;' 'u64 shelf = SHELF_GOLEM;'
plant "our own port isn't looked at" 'if (get64(r + TR_OURS) == ours) is = is + 2;' 'is = is + 2;'
plant "the ports are read without asking how long the packet is" '(kind == 6 || kind == 17) && size >= 14 + head + 8)' '(kind == 6 || kind == 17))'
plant "the flags are read without asking" 'if (kind == 6 && size >= 14 + head + 20) flags' 'if (kind == 6) flags'
plant "an answer's own word about its length is believed" 'i = i + 10; if (i + size > n) return;' 'i = i + 10;'
plant "a piece of a name may be longer than what is there" 'if (l > 63 || i + 1 + l >= n || k + l + 1 > 255) return;' 'if (l > 63 || k + l + 1 > 255) return;'
plant "a name may be as long as it likes" 'i + 1 + l >= n || k + l + 1 > 255) return;' 'i + 1 + l >= n) return;'
plant "wild letters stay in a name" "    count_clean(from);" ""
plant "Golem and the rooms share their names" 'get64(n + TN_IP) == ip && get64(n + TN_SHELF) == shelf + 1' 'get64(n + TN_IP) == ip'
plant "a long name loses its end" 'from = name + k - TR_NAME_MOST; from[0]' 'from[TR_NAME_MOST] = 0; from[0]'
plant "the command doesn't look whether it fits" 'return o == get64(t + T_OUT) && n == get64(t + T_IN);' 'return 1;'
plant "a report says whom you talk to" '    if (!record) {
        token_shown = 1; show_line((u8 *)"         OUT' '    if (1) {
        token_shown = 1; show_line((u8 *)"         OUT'
[ $bad = 0 ] && echo "TRAFFIC 1" || { echo "TRAFFIC 0"; exit 1; }
