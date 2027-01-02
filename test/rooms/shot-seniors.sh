#!/bin/bash
# shot-seniors.sh [SEED] [ROOMS]: PICTURE (F7, mantle/view/shot.c), with gcc's memory guards on. "SHOT 1" = all good. Each picture is opened with PIL, a PNG reader that knows nothing of ours, and compared dot by dot with what the room drew.
# PLANT=1: three faults are planted, one after the other, and each must be found ("SHOT PLANTS 1"), or this test is worth nothing.
here=$(cd "$(dirname "$0")" && pwd); tree=${TREE:-$here/../..}; W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; cd "$W"
python3 -c "import PIL" || { echo "SHOT 0: python3-pil is missing"; exit 1; }
python3 "$tree/builder/pack.py" "$tree" mantle.c clean.c tree; sed -i '/^u64 order(u64 which, u64 a, u64 b, u64 c)$/,/^}/c\u64 order(u64 which, u64 a, u64 b, u64 c);' clean.c
export ASAN_OPTIONS=detect_leaks=0:quarantine_size_mb=64:allocator_may_return_null=1
build() { gcc -g -O1 -std=gnu11 -w -fsanitize=address,undefined -fno-sanitize=alignment,shift,pointer-overflow -fno-sanitize-recover=undefined -I. -I"$here/../.." -DMANTLE='"mantle_all.c"' "$here/shot-seniors.c" -o seniors; }
# all: every test once. It says "WRONG" somewhere, or ends badly, if one isn't good
all() { bad=0; rm -rf pics; mkdir pics
    for a in 1 "2 pics" 3 4 "5 ${1:-1} ${2:-60}"; do echo "== $a"; ./seniors $a > out 2>&1; r=$?; grep -v "^ *#[6-9]\|^  0x\|^=>" out | head -${LINES_:-60}; [ $r = 0 ] || bad=1; done
    python3 - <<'P' || bad=1
import glob, sys, zlib, struct
from PIL import Image
n = 0; wrong = 0
for p in sorted(glob.glob("pics/*.ppm")):
    try: a = Image.open(p[:-4] + ".png"); a.load()
    except Exception as e: print("  NO ", p, e); wrong = 1; continue
    b = Image.open(p); n += 1; d = a.tobytes(); e = b.tobytes(); raw = open(p[:-4] + ".png", "rb").read()
    # (PIL forgives a wrong sum at the end. So the parts are looked at here too)
    at = 8; sums = 1
    while at < len(raw):
        k = struct.unpack(">I", raw[at:at+4])[0]; sums &= zlib.crc32(raw[at+4:at+8+k]) == struct.unpack(">I", raw[at+8+k:at+12+k])[0]
        if raw[at+4:at+8] == b"IDAT": zlib.decompress(raw[at+8:at+8+k])
        at += 12 + k
    same = a.mode == "RGB" and a.size == b.size and sums and at == len(raw) and (d == e or ("-16" in p and len(d) == len(e) and max(abs(x - y) for x, y in zip(d, e)) <= 1))
    print("  %s  %s: %s, %d bytes (%d as plain dots)" % ("ok" if same else "NO", p[5:-4], "by".join(map(str, a.size)), len(raw), len(e))); wrong |= not same
if n != 9: print("  NO  only", n, "pictures"); wrong = 1
sys.exit(wrong)
P
    return $bad; }
if [ -n "$PLANT" ]; then
    blind=0
    # plant WHAT OLD NEW: a copy with this fault in it
    plant() { python3 - "$2" "$3" <<'P' || { echo "the place to plant isn't there: $1"; blind=1; return; }
import sys
t = open("clean.c").read(); assert t.count(sys.argv[1]) == 1, t.count(sys.argv[1]); open("mantle_all.c", "w").write(t.replace(sys.argv[1], sys.argv[2]))
P
        build || exit 1; if all 1 60 > log 2>&1; then echo "  NOT FOUND: $1"; blind=1; else echo "  found, as it must be: $1"; grep -m2 "  NO \|WRONG\|ERROR: Addr" log; fi; }
    plant "a line's place is believed as the room says it" "u64 at = picture_place(y); if (!at) continue;" "u64 at = picture_mem(picture_from + y * picture_line);"
    plant "the room's clock goes on meanwhile" "if (engine_on) time_stops();
    alarm_clock(180); shot_raw" "alarm_clock(180); shot_raw"
    plant "the picture isn't wiped" "if (shot_raw) fill(shot_raw, 0, shot_all);" ""
    plant "the sign for a long row is one too short" "if (n == 258) shot_letter(285);" "if (n == 258) shot_letter(284);"
    [ $blind = 0 ] && echo "SHOT PLANTS 1" || { echo "SHOT PLANTS 0"; exit 1; }; exit
fi
cp clean.c mantle_all.c; build || exit 1
if all "$1" "$2"; then echo "SHOT 1"; else echo "SHOT 0"; exit 1; fi
