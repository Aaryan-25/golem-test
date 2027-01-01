#!/bin/sh
# pieces.sh NAME IMAGE [OUT]: cuts a disk into pieces of 3 MB, for "mantle get NAME" (carapace/github/get.c says how it lies there). It makes the folder OUT/NAME (OUT: "disks", here), and pushes nothing.
# On GitHub it belongs on the branch "disks" of golem6, as disks/NAME. A piece of zeros is only noted in list.txt.
set -eu
python3 - "$1" "$2" "${3:-disks}" <<'P'
import sys, os, re, hashlib
name, image, out = sys.argv[1:]; P = 3 << 20; size = os.path.getsize(image); file = name + os.path.splitext(image)[1]
assert re.fullmatch(r"[A-Za-z0-9_-][A-Za-z0-9_.-]{0,39}", name) and re.fullmatch(r"[A-Za-z0-9_.-]{1,40}", file), "a name may have letters, digits, - _ . and 40 of them"
assert 0 < size < 4095 << 20, "empty, or too big for FAT32"
to = out + "/" + name; os.makedirs(to); n = (size + P - 1) // P; lines = [file, str(size), str(n)]; kept = 0      # (a folder that is there already isn't touched)
with open(image, "rb") as f:
    for i in range(n):
        b = f.read(P); z = not any(b); lines.append(hashlib.sha256(b).hexdigest() + (" zeros" if z else ""))
        if not z: open("%s/%02d" % (to, i), "wb").write(b); kept += 1
open(to + "/list.txt", "w", newline="\n").write("\n".join(lines) + "\n"); print("%s: %s, %d bytes, %d pieces, %d of them only zeros" % (to, file, size, n, n - kept))
P
