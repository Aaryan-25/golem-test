#!/bin/bash
# fault-seniors.sh: two faults that other processors have (fault-seniors.c), with gcc's memory guards on. "FAULTS 1" = all of it holds.
here=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; cd "$W"
python3 "$here/../../builder/pack.py" "$here/../.." mantle.c mantle_all.c tree; sed -i '/^u64 order(u64 which, u64 a, u64 b, u64 c)$/,/^}/c\u64 order(u64 which, u64 a, u64 b, u64 c);' mantle_all.c
sed -i 's/s = s + get64(fresh_pages\[i\] + k);/{ reads_++; s = s + get64(fresh_pages[i] + k); }/; s/^u64 fresh_sum/u64 fresh_sum/; s/^u8 fresh_list\[32\];/u64 reads_; &/' mantle_all.c
sed 's/if(which==DO_GO)return GO();/if(which==DO_GO){way_in();return GO();}/; s/for(int i=0;i<4;i++)put32(c+i\*4,r\[i\]);/if(a==1)r[0]=says_1;if(a==0)r[0]=22;if(a==7)r[3]=says_7;&/' "$here/native.c" > native.c; [ "$(grep -c "way_in();return\|r\[3\]=says_7" native.c)" = 2 ] || { echo "native.c looks different now: mend the line above"; exit 1; }; cp "$here/fault-seniors.c" .
gcc -g -O1 -std=gnu11 -w -fsanitize=address,undefined -fno-sanitize=alignment,shift,pointer-overflow -fno-sanitize-recover=undefined -I. -I"$here" fault-seniors.c -o seniors || exit 1
export ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=print_stacktrace=1; bad=0; for a in "1"; do echo "== $a"; ./seniors $a 2>&1 | grep -v "^ *#[3-9]\|^  0x\|^=>" | head -${LINES_:-30}; [ ${PIPESTATUS[0]} = 0 ] || bad=1; done; [ $bad = 0 ] && echo "FAULTS 1"
