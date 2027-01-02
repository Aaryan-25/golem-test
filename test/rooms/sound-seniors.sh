#!/bin/bash
# sound-seniors.sh [SEED] [ROOMS]: the sound card of a room (mantle/chips/voice.c, tune.c), with gcc's memory guards on: what goes in must come out, to the last bit; and nasty rooms get nothing. "SOUND 1" = all good.
# PLANT=voice, voice-list, voice-right or voice-step: a fault planted on purpose (plants.py): then it must say "SOUND 0". PLANTED=1: all four, one after the other. "SOUND PLANTS 1" = each was found.
here=$(cd "$(dirname "$0")" && pwd); tree=${TREE:-$here/../..}
if [ -n "$PLANTED" ]; then bad=0; for p in voice voice-list voice-right voice-step; do PLANTED= PLANT=$p bash "$0" "$@" > /tmp/sound-plant 2>&1; r=$?
    if [ $r = 1 ] && grep -q "^PLANTED" /tmp/sound-plant; then echo "found, as it must be: $p"; grep -aE "^  NO  |ERROR: Addr|WITHOUT|MAY NOT" /tmp/sound-plant | head -3 | cut -c1-160; else echo "NOT FOUND (or not planted): $p"; bad=1; fi; done
    [ $bad = 0 ] && echo "SOUND PLANTS 1" || { echo "SOUND PLANTS 0"; exit 1; }; exit; fi
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; cd "$W"
python3 "$tree/builder/pack.py" "$tree" mantle.c mantle_all.c tree; sed -i '/^u64 order(u64 which, u64 a, u64 b, u64 c)$/,/^}/c\u64 order(u64 which, u64 a, u64 b, u64 c);' mantle_all.c
[ -n "$PLANT" ] && { python3 "$here/plants.py" mantle_all.c "$PLANT" || exit 3; }
gcc -g -O1 -std=gnu11 -w -fsanitize=address,undefined -fno-sanitize=alignment,shift,pointer-overflow -fno-sanitize-recover=undefined -I. -I"$here/../.." -DMANTLE='"mantle_all.c"' "$here/sound-seniors.c" -lm -o seniors || exit 1
export ASAN_OPTIONS=detect_leaks=0:quarantine_size_mb=64
gzip -dc "$here/old-4mb.room.gz" > old.room; bad=0
for a in 1 2 3 4 "5 old.room" 6 7 8 9 "10 ${1:-1} ${2:-300}" 11; do echo "== $a"; ./seniors $a > out 2>&1; r=$?; grep -v "^ *#[6-9]\|^  0x\|^=>" out | head -${LINES_:-40}; [ $r = 0 ] || bad=1; done
[ $bad = 0 ] && echo "SOUND 1" || { echo "SOUND 0"; exit 1; }
