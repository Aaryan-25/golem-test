#!/bin/bash
# native.sh SEED ROOMS: Mantle on the building computer itself with gcc's memory guards on; dice instead of a room (native.c says more). "NATIVE 1" = nothing went outside its memory. SAY=1: the number of each room.
set -e
here=$(cd "$(dirname "$0")" && pwd); W=${W:-/tmp/native-rooms}; mkdir -p "$W"; cd "$W"
python3 "$here/../../builder/pack.py" "$here/../.." mantle.c mantle_all.c tree; sed -i '/^u64 order(u64 which, u64 a, u64 b, u64 c)$/,/^}/c\u64 order(u64 which, u64 a, u64 b, u64 c);' mantle_all.c      # (the dice take the place of the processor's orders)
# TIGHT=1: the firmware has no big piece of memory: each room lies in two or three pieces, with somebody else's memory between them
[ -n "$TIGHT" ] && sed -i 's/PIECE_FIRST = 67108864, PIECE_LEAST = 4194304, PIECE_SPARE = 33554432/PIECE_FIRST = 2097152, PIECE_LEAST = 2097152, PIECE_SPARE = 4096/; s/\bA_ROOM = [0-9a-fx]*/A_ROOM = 0xc00000/' mantle_all.c
# (the room's memory begins at a round place, so up to 2 MB before and behind it are taken and never used. native.c locks them: a step of a few bytes past the room's end is seen too)
sed -i 's/^u64 ram_look()$/u64 ram_look(); u64 ram_look_()/' mantle_all.c
# (the same for the disks: behind a disk in memory lies Mantle's own list, and the guards can't know where the one ends. So native.c measures each piece that was carried a second time)
sed -i 's/^u64 drive_\(out\|in\)(u64 d, u64 \(from\|at\), u8 \*\(to\|from\), u64 n)$/u64 drive_\1(u64 d, u64 \2, u8 *\3, u64 n); u64 drive_\1_(u64 d, u64 \2, u8 *\3, u64 n)/' mantle_all.c
echo '#define EDGES' >> mantle_all.c
# BIG=1: one file of a big disk holds 512 KB, not 2 GB: so a small "big disk" lies in several files, with holes, as one of 20 GB does
[ -n "$BIG" ] && sed -i 's/^u64 big_one() { return 0x80000000; }/u64 big_one() { return 0x80000; }/' mantle_all.c && grep -q 'return 0x80000; }' mantle_all.c
# PLANT=name: a fault planted on purpose (plants.py has the list): then these dice must find it
[ -n "$PLANT" ] && python3 "$here/plants.py" mantle_all.c "$PLANT"
[ -n "$PACK" ] && exit 0      # (guided.sh only wants mantle_all.c)
gcc ${TIGHT:+-DTIGHT} ${BIG:+-DBIG} -g -O1 -std=gnu11 -w -fsanitize=address,undefined -fno-sanitize=alignment,shift,pointer-overflow -fno-sanitize-recover=undefined -I. -I"$here" "$here/native.c" -o native
ASAN_OPTIONS=detect_leaks=0:quarantine_size_mb=64:allocator_may_return_null=1 ./native "${1:-1}" "${2:-200}" $3      # ($3: saves, parts, big = big disks beside a plain copy, or net = wild packets for both network cards and the door)
