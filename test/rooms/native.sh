#!/bin/bash
# native.sh SEED ROOMS: Mantle on the building computer itself with gcc's memory guards on; dice instead of a room (native.c says more). "NATIVE 1" = nothing went outside its memory. SAY=1: the number of each room.
set -e
here=$(cd "$(dirname "$0")" && pwd); W=${W:-/tmp/native-rooms}; mkdir -p "$W"; cd "$W"
python3 "$here/../../builder/pack.py" "$here/../.." mantle.c mantle_all.c tree; sed -i '/^u64 order(u64 which, u64 a, u64 b, u64 c)$/,/^}/c\u64 order(u64 which, u64 a, u64 b, u64 c);' mantle_all.c      # (the dice take the place of the processor's orders)
# TIGHT=1: the firmware has no big piece of memory: each room lies in two or three pieces, with somebody else's memory between them
[ -n "$TIGHT" ] && sed -i 's/PIECE_FIRST = 67108864, PIECE_LEAST = 4194304, PIECE_SPARE = 33554432/PIECE_FIRST = 2097152, PIECE_LEAST = 2097152, PIECE_SPARE = 4096/; s/\bA_ROOM = [0-9a-fx]*/A_ROOM = 0xc00000/' mantle_all.c
[ -n "$PACK" ] && exit 0      # (guided.sh only wants mantle_all.c)
gcc ${TIGHT:+-DTIGHT} -g -O1 -std=gnu11 -w -fsanitize=address,undefined -fno-sanitize=alignment,shift,pointer-overflow -fno-sanitize-recover=undefined -I. -I"$here" "$here/native.c" -o native
ASAN_OPTIONS=detect_leaks=0:quarantine_size_mb=64:allocator_may_return_null=1 ./native "${1:-1}" "${2:-200}" $3
