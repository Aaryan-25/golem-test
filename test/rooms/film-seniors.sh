#!/bin/bash
# film-seniors.sh [SEED] [ROOMS]: FILM (film-seniors.c), with gcc's memory guards on. "FILM 1" twice = every picture of the film is what stood there, also when there's little memory.
# PLANT=1 (ONLY=3: only the third): eight faults, one after the other; each must be found ("FILM PLANTS 1").
here=$(cd "$(dirname "$0")" && pwd); tree=${TREE:-$here/../..}; W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; cd "$W"
python3 "$tree/builder/pack.py" "$tree" mantle.c clean.c tree; sed -i '/^u64 order(u64 which, u64 a, u64 b, u64 c)$/,/^}/c\u64 order(u64 which, u64 a, u64 b, u64 c);' clean.c
export ASAN_OPTIONS=detect_leaks=0:quarantine_size_mb=64:allocator_may_return_null=1
build() { gcc -g -O1 -std=gnu11 -w -fsanitize=address,undefined -fno-sanitize=alignment,shift,pointer-overflow -fno-sanitize-recover=undefined -I. -I"$here/../.." -DMANTLE='"mantle_all.c"' "$here/film-seniors.c" -o seniors; }
all() { ./seniors $1 $2 > out 2>&1 && ./seniors $1 $2 1 >> out 2>&1; r=$?; grep -v "^ *#[6-9]\|^  0x\|^=>" out | head -40; [ $r = 0 ] && [ "$(grep -c "^FILM 1" out)" = 2 ]; }
if [ -z "$PLANT" ]; then cp clean.c mantle_all.c; build && all ${1:-1} ${2:-20} && exit 0; echo "FILM 0"; exit 1; fi
blind=0; n=0
# (first without any fault: a test that always says no finds everything)
cp clean.c mantle_all.c; build && all ${SEED:-3} 6 > log 2>&1 || { echo "without a fault it isn't good either"; cat log; echo "FILM PLANTS 0"; exit 1; }
plant() { n=$((n+1)); [ -n "$ONLY" ] && [ $ONLY != $n ] && return; python3 - "$2" "$3" <<'P' || { echo "the place to plant isn't there: $1"; blind=1; return; }
import sys
t = open("clean.c").read(); assert t.count(sys.argv[1]) == 1, t.count(sys.argv[1]); open("mantle_all.c", "w").write(t.replace(sys.argv[1], sys.argv[2]))
P
    build || { echo "can't be built: $1"; blind=1; return; }; if all ${SEED:-3} 6 > log 2>&1; then echo "  NOT FOUND: $1"; blind=1; else echo "  found: $1: $(grep -m1 "  NO \|ERROR: Addr\|runtime error" log | cut -c1-150)"; fi; }
plant "the picture's size is believed" "return kind == REEL_PICTURE && w && h && w <= REEL_WIDE && h <= REEL_HIGH;" "return kind == REEL_PICTURE;"
plant "the lines of a picture that goes are forgotten" "u64 r = reel_row(f, 0); reel_lay(f, r, (u8 *)f + REEL_OLD, f + RL_BASE);" "u64 r = reel_row(f, 0);"
plant "nobody looks who lies there already" "hit = at < to + n && at + get64(r + RR_SIZE) > to;" "hit = 0;"
plant "the end of a line isn't looked at" "u64 s = 1; if (at) s = film_sum(at, long_, key_);" "u64 s = 1; if (at) s = film_sum(at, long_ - 8, key_);"
plant "other paints, and nobody notices" "|| colors != get64(f + RL_COLORS);" ";"
plant "another room gets the old film" "if (f && !(waited && same((u8 *)f + RL_ROOM, who)" "if (f && !(waited"
plant "pictures go after half a minute" "RR_TIME) > REEL_MINUTE) reel_off(f);" "RR_TIME) > REEL_MINUTE / 2) reel_off(f);"
plant "the lines go on behind the end of their place" "if (to + n > get64(f + RL_RING)) to = 0;" ""
[ $n = 8 ] && [ $blind = 0 ] && echo "FILM PLANTS 1" && exit 0; echo "FILM PLANTS 0"; exit 1
