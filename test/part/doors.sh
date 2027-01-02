#!/bin/bash
# doors.sh: three small doors (notes/AUDIT-1JAN.md): a new token after a room (K3), a Linux for the rooms that isn't ours (K5), a damaged locked token (K6). "DOORS 1" = all shut.
here=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; cd "$W"
python3 "$here/../../builder/pack.py" "$here/../.." golem.c golem_all.c tree
# (the keys, the files, the internet and GitHub are stand-ins; all the rest is Golem's own)
for f in "u64 key_within(u64 ms)" "u8 *read_file(u8 *name)" "u64 exists(u8 *name)" "u64 write_file(u8 *name, u8 *from, u64 n)" "u64 delete(u8 *name)" "u64 github(u8 *way, u8 *repo, u8 *path, u8 *kind, u8 *send, u64 send_size)" "u64 go_online(u64 loud)" "u64 page_yes()" "u64 stick_locked()"; do
    python3 - "$f" <<'P'
import re, sys
s = open("golem_all.c").read(); head = sys.argv[1]; name = re.search(r"(\w+)\(", head).group(1); args = ", ".join("u8 *" if "*" in a else "u64" for a in head.split("(")[1].rstrip(")").split(",") if a)
m = re.search(r"^" + re.escape(head.split("(")[0]) + r"\([^;{\n]*\)(?= *\{|\n\{| *//[^\n]*\n\{)", s, re.M)
if not m: raise SystemExit("Golem's scripts look different now: " + head)
open("golem_all.c", "w").write(s[:m.start()] + head.split("(")[0] + "(" + args + "); " + m.group(0).replace(name + "(", name + "_real(", 1) + s[m.end():])
P
    [ $? = 0 ] || exit 1
done
gcc -O1 -std=gnu11 -w -fno-strict-aliasing -fno-builtin -I. -DGOLEM_ALL='"golem_all.c"' "$here/doors.c" -o doors || exit 1
./doors "$here/../../mantle/linux/linux.bin" && echo "DOORS 1" || { echo "DOORS 0"; exit 1; }
