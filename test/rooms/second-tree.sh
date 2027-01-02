#!/bin/bash
# second-tree.sh OUT: a copy of the code in the folder OUT, in which every room gets the second wall (mantle/walls/second.c). SECOND=2: the full one (mantle/walls/porter.c). Only for tests: the tests that only want mantle_all.c can say SECOND=1 to run.sh instead.
set -e
here=$(cd "$(dirname "$0")/../.." && pwd); mkdir -p "$1"; tar cf - -C "$here" --exclude=.git --exclude=./notes --exclude=./old --exclude=./guides --exclude=./out . | tar xf - -C "$1"
sed -i 's/^u64 second_always; /u64 second_always = '${SECOND:-1}'; /' "$1/mantle/walls/second.c"; grep -q "^u64 second_always = ${SECOND:-1};" "$1/mantle/walls/second.c"
