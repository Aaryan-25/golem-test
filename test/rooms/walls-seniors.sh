#!/bin/bash
# walls-seniors.sh: the processor's side of a room (walls-seniors.c), with gcc's memory guards on. "SENIORS3 1" = all of it holds.
here=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; cd "$W"
python3 "$here/../../builder/pack.py" "$here/../.." mantle.c mantle_all.c tree; sed -i '/^u64 order(u64 which, u64 a, u64 b, u64 c)$/,/^}/c\u64 order(u64 which, u64 a, u64 b, u64 c);' mantle_all.c
sed 's/if(a==N_CR4_MAY)return 0x3727ff;/if(a==N_CR4_MAY)return cr4_may_;/; s/if(which==DO_GO)return GO();/if(which==DO_GO)return rests_();/' "$here/native.c" > native.c; grep -q "return rests_()" native.c && grep -q "return cr4_may_" native.c || { echo "native.c looks different now: mend the line above"; exit 1; }; cp "$here/walls-seniors.c" .
gcc -g -O1 -std=gnu11 -w -fsanitize=address,undefined -fno-sanitize=alignment,shift,pointer-overflow -fno-sanitize-recover=undefined -I. -I"$here" walls-seniors.c -o seniors || exit 1
export ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=print_stacktrace=1; bad=0; for a in "1" "2" "3" "4"; do echo "== $a"; ./seniors $a 2>&1 | grep -v "^ *#[3-9]\|^  0x\|^=>" | head -${LINES_:-14}; [ ${PIPESTATUS[0]} = 0 ] || bad=1; done; [ $bad = 0 ] && echo "SENIORS3 1"
