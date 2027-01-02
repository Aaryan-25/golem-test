#!/bin/bash
# pond.sh FOLDER [WIDE HIGH]: the koi's pond on a pretend PC (lantern/avatar/pond.c): builds a Golem whose face is the koi, presses keys and takes pictures into FOLDER. ONLY A TRY: that build is never published, and your scripts stay as they are.
# It looks at the pictures: are they as big as the screen, does the pond move, and is Lantern still there after Needle? "POND 1" = yes. How it LOOKS, somebody has to see.
# ONLYBUILD=1: only FOLDER/golem6.img, for a test that needs a PC that can make rooms (test/rooms/lantern-real.py).
here=$(cd "$(dirname "$0")/.." && pwd); to=$(realpath -m "$1"); w=${2:-1360}; h=${3:-768}; mkdir -p "$to"; T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
tar -C "$here" --exclude=.git --exclude=./old --exclude=./out -cf - . | tar -C "$T" -xf -; L=$T/lantern/sets/list.c
sed -i 's/little-fish koi | as-it-fits |/little-fish koi | koi |/; s/| eye pig matsya | eye |/| eye pig matsya | matsya |/' "$L"
[ "$(grep -c 'little-fish koi | koi |' "$L")" = 1 ] && grep -q '| eye pig matsya | matsya |' "$L" || { echo "POND 0: the settings aren't where they were"; exit 1; }
sh "$T/builder/build.sh" "$to/out" > "$to/build.txt" 2>&1 || { tail -20 "$to/build.txt"; echo "POND 0: it wasn't built"; exit 1; }
[ -n "$ONLYBUILD" ] && { mv "$to/out/golem6.img" "$to/"; rm -rf "$to/out"; echo "built: $to/golem6.img"; exit 0; }
fast=; grep -q -E 'vmx|svm' /proc/cpuinfo && [ -w /dev/kvm ] && fast=1; rm -rf /tmp/look; sed -i 's/"host,+vmx"/"max"/' "$T/test/look.py"
FAST=$fast MEGA=1024 SCREEN="VGA,edid=on,vgamem_mb=64,xres=$w,yres=$h" python3 "$T/test/look.py" "$to/out/golem6.img" w:60 p:pond1 w:3 p:pond2 k:f5 w:1 p:ring1 w:2 p:ring2 t:needle w:1 k:ret w:6 p:needle t:lantern k:ret w:8 p:back w:3 p:back2 || { echo "POND 0: the pretend PC stopped"; exit 1; }
dd if=/tmp/look/i.img of="$T/part" bs=1M skip=1 status=none; MTOOLS_SKIP_CHECK=1 mcopy -n -i "$T/part" ::/lantern/speed.txt "$to/speed.txt" 2>/dev/null && cat "$to/speed.txt"
mv /tmp/look/*.png "$to/"; rm -rf "$to/out"
python3 - "$to" "$w" "$h" <<'P'
import sys
from PIL import Image
d, w, h = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]); I = {n: Image.open("%s/%s.png" % (d, n)).convert("L") for n in "pond1 pond2 ring1 ring2 needle back back2".split()}; fine = 1
def part(a, b): a, b = I[a].tobytes(), I[b].tobytes(); return sum(abs(x - y) > 80 for x, y in zip(a, b)) / len(a)
for n, i in I.items():
    b = i.tobytes(); W, H = i.size; side = [sum(x > 128 for x in i.crop((k * W // 3, 0, (k + 1) * W // 3, H)).tobytes()) for k in range(3)]
    print("%-7s %dx%d  white %.3f, in the three thirds from left to right: %s" % (n, W, H, sum(x > 128 for x in b) / len(b), side)); fine &= (W, H) == (w, h)
for a, b in (("pond1", "pond2"), ("ring1", "ring2"), ("back", "back2"), ("pond1", "needle")):
    p = part(a, b); print("%s and %s: %.4f of it is different" % (a, b, p)); fine &= p > .002
print("POND %d" % fine); sys.exit(not fine)
P
