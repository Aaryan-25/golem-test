#!/bin/bash
# token-left.sh: open the token, ask GitHub, open a room: is anything left in memory that the token can be made from (the token, the password, one of the keys, the last question)? "TOKEN 1" = no. (notes/AUDIT-1JAN.md, K1)
here=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; cd "$W"
python3 "$here/../../builder/pack.py" "$here/../.." golem.c golem_all.c tree
sed -i 's/^u64 tcp_write(u8 \*what, u64 size)$/u64 tcp_write(u8*,u64); u64 tcp_write_real(u8 *what, u64 size)/; s/^u64 tls_open(u8 \*name)$/u64 tls_open(u8*); u64 tls_open_real(u8 *name)/; s/^u64 tls_read()$/u64 tls_read(); u64 tls_read_real()/; s/^void tcp_close() {/void tcp_close(); void tcp_close_real() {/' golem_all.c
[ "$(grep -c '_real(' golem_all.c)" -ge 4 ] || { echo "Golem's scripts look different now: mend the line above"; exit 1; }
# (two compilers, and the second one as builder/build.sh does it: one that is too clever leaves wiping out: gcc -O2 does. So never build Golem with more than -O1 without this test)
bad=0; for with in "gcc -O1" "clang -O1 -mno-sse"; do echo "== $with"
    $with -std=gnu11 -w -fno-strict-aliasing -fno-builtin -fno-stack-protector -I. -DGOLEM_ALL='"golem_all.c"' "$here/token-left.c" -o left || { bad=1; continue; }
    ./left "four words nobody knows" || bad=1
done
[ $bad = 0 ] && echo "TOKEN 1" || { echo "TOKEN 0"; exit 1; }
