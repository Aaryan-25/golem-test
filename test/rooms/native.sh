#!/bin/bash
# native.sh SEED ROOMS: Mantle on the building computer itself with gcc's memory guards on; dice instead of a room (native.c says more). "NATIVE 1" = nothing went outside its memory. SAY=1: the number of each room.
set -e
here=$(cd "$(dirname "$0")" && pwd); W=${W:-/tmp/native-rooms}; mkdir -p "$W"; cd "$W"
python3 "$here/../../builder/pack.py" "$here/../.." mantle.c mantle_all.c tree; sed -i 's/^u64 order(u64 which, u64 a, u64 b, u64 c) {.*/u64 order(u64 which, u64 a, u64 b, u64 c);/' mantle_all.c
gcc -g -O1 -std=gnu11 -w -fsanitize=address,undefined -fno-sanitize=alignment,shift,pointer-overflow -fno-sanitize-recover=undefined -I. -I"$here" "$here/native.c" -o native
ASAN_OPTIONS=detect_leaks=0:quarantine_size_mb=64:allocator_may_return_null=1 ./native "${1:-1}" "${2:-200}" $3
