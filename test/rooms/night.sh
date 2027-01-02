#!/bin/bash
# night.sh KIND MINUTES [FOLDER]: one attacker of the nightly attack on Mantle (job 5a; notes/NIGHT.md says more). night.yml starts one on each of GitHub's computers. It ends with "NIGHT good" or "NIGHT FOUND", and then the seed or the row that does it again.
#   dice, pieces      plain dice play nasty rooms; pieces: the room's memory lies in several pieces
#   big               big disks in several files, beside a plain copy; and nasty rooms with them
#   net               wild packets for both network cards and the door, and damaged saves
#   learn, learn-pieces, learn-big      the dice that learn. FOLDER keeps what they learned, for the next night
#   planted           seven faults planted on purpose: each must be found, or the attackers are blind
#   real              the whole of Golem on a real Intel (only where the computer can do it; otherwise it says SKIP)
here=$(cd "$(dirname "$0")" && pwd); kind=$1; end=$(($(date +%s) + ${2:-10} * 60)); to=$(realpath -m "${3:-/tmp/learned}"); out=/tmp/night-$kind; mkdir -p "$out"; export W=$out/work
# (other rooms each night, and each can be made again: the number is said)
seed=${SEED:-$(($(date +%s) / 86400 % 10000 * 100000 + ${NUMBER:-0} * 20000 + 1))}; rooms=0
found() { echo "$1"; grep -aE 'ERROR|runtime error|OUTSIDE|WRONG|GUIDED:|NATIVE 0|^ *#[0-9]+ ' "$out/log" | head -25 | cut -c1-250; echo "NIGHT FOUND: $kind"; exit 1; }
# rooms_ MANY [MODE]: dice until the time is over
turn() { bash "$here/native.sh" $seed $1 $2 > "$out/log" 2>&1 && grep -aq "NATIVE 1" "$out/log" || found "again with: TIGHT=$TIGHT BIG=$BIG native.sh $seed $1 $2"; seed=$((seed + $1)); rooms=$((rooms + $1)); }
learn() { left=$((end - $(date +%s))); [ $left -lt 30 ] && left=30; bash "$here/guided.sh" "$to" $left > "$out/log" 2>&1 || { f=$(ls -t "$to.found"/* 2>/dev/null | head -1); [ -n "$f" ] && { echo "the row, as base64:"; base64 -w 0 "$f"; echo; }; found "again with: TIGHT=$TIGHT BIG=$BIG guided.sh ROW"; }; cat "$out/log"; }
# must NAME HOW...: this fault has to be found, and by its own name: a test that only breaks doesn't count
blind=0
must() { q=$1; shift; PLANT=$q W=$out/$q "$@" > "$out/log" 2>&1; r=$?
    if [ $r != 0 ] && grep -aq "^PLANTED" "$out/log" && grep -aqE 'AddressSanitizer|OUTSIDE|IS WRONG|NATIVE 0|deadly signal' "$out/log"; then echo "  found, as it must be: $(grep -a -m1 ^PLANTED "$out/log" | cut -d' ' -f2-)"; else echo "  NOT FOUND ($q, ended with $r)"; tail -3 "$out/log" | cut -c1-200; blind=1; fi; }
case $kind in
dice) while [ $(date +%s) -lt $end ]; do turn 400; done ;;
pieces) export TIGHT=1; while [ $(date +%s) -lt $end ]; do turn 400; done ;;
big) export BIG=1; while [ $(date +%s) -lt $end ]; do turn 200 big; turn 200; done ;;
net) while [ $(date +%s) -lt $end ]; do turn 40 net; turn 200 saves; done ;;
learn) learn ;;
learn-pieces) export TIGHT=1; learn ;;
learn-big) export BIG=1; learn ;;
planted)
    TIGHT=1 must list bash "$here/native.sh" 1 50; must disk bash "$here/native.sh" 1 60; must memory bash "$here/native.sh" 1 20 net; must asleep bash "$here/native.sh" 1 60; must shot bash "$here/native.sh" 1 200; BIG=1 must boxes bash "$here/native.sh" 1 20 big; must voice bash "$here/native.sh" 720000 80
    must disk bash "$here/guided.sh" /tmp/planted-row 600
    [ $blind = 0 ] || { echo "NIGHT FOUND: the attackers are blind"; exit 1; } ;;
real) cd "$here/../.." && sed -i /guidepack/d builder/build.sh && sh builder/build.sh "$out/built" > "$out/log" 2>&1 || found "it wasn't built"; cd "$out" && python3 "$here/real.py" built/golem6.img "$here/../../mantle/linux/linux.bin" $((seed % 1000000 + ${NUMBER:-0} % 2 * 1000000)) ${2:-10} > "$out/log" 2>&1; r=$?; tail -40 "$out/log" | cut -c1-250; [ $r = 0 ] || { echo "NIGHT FOUND: real"; exit 1; }; grep -aq "^SKIP" "$out/log" && { echo "NIGHT SKIPPED: real (this computer can't make rooms, so nothing was tried)"; exit 0; } ;;
*) echo "night.sh: dice, pieces, big, net, learn, learn-pieces, learn-big, planted or real"; exit 2 ;;
esac
[ $rooms = 0 ] || echo "$rooms rooms, disks or packets, the last seed $seed"; echo "NIGHT good: $kind"
