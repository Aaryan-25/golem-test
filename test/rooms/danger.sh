#!/bin/bash
# danger.sh: all of danger mode (danger.c) as Golem's own compiler makes it, on a pretend PC that can make rooms, with a person's keys: a Linux room, in, out, in again, save, back, throw, the walls, off.
# (Behind each ^ the room's last moment is written by itself; a key would stop that, and be swallowed. So the pretend person waits.)
# The first MB of memory that was free when it started is full of marks: after "off" none may be left. "OK: danger" = all of it. (Does it refuse when something of his is plugged in? test/danger.py)
here=$(cd "$(dirname "$0")" && pwd); O=$(mktemp); trap 'rm -f "$O"' EXIT
K='new test linux~rooms~1~````````````````````````````````a=before; echo $((6*7))is~`````^````````````````````save~saves~go~````a=after~```}````echo $a$((2+3))~`````^````````````go~```echo $((8*8))on~````^````````````throw~go~walls 24~'; for i in $(seq 110); do K="$K\`"; done; K="${K}off~"      # (while the walls are tried, keys are swallowed too)
CHIP=1 OWN=${KEYS:-$K} bash "$here/run.sh" ${1:-480} "$here/../../mantle/linux/linux.bin" </dev/null > "$O" 2>&1; [ -n "$OUT" ] && cp "$O" "$OUT"
bad=0; for w in "DANGER MODE" "Made: mantle" "1  test" "42is" "a room waits" "Saved: " "before5" "64on" "The room is wiped, and gone" "No room waits" "THE PC IS OFF 2, marks left in free memory: 0"; do if grep -aqF "$w" "$O"; then echo "  ok    $w"; else echo "  NO    $w"; bad=1; fi; done
grep -aE "NO    |STUMBLED|went wrong" "$O" | head -5; [ $bad = 0 ] && ! grep -aqE "STUMBLED|ISN'T AS IT WAS" "$O" && echo "OK: danger"
