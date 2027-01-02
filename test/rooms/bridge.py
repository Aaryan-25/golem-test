#!/usr/bin/env python3
# bridge.py: are the bytes of the bridge in mantle/walls/second.c (o_bridge, o_careful) the ones that bridge.asm gives? "OK: bridge" = yes. bridge.py write: put them there.
import re, subprocess, sys, os, tempfile
here = os.path.dirname(os.path.abspath(__file__)); c = os.path.join(here, "../../mantle/walls/second.c"); s = open(c).read()
def made(*more):
    with tempfile.TemporaryDirectory() as d:
        subprocess.check_call(["nasm", "-f", "bin", *more, os.path.join(here, "bridge.asm"), "-o", d + "/b"]); return open(d + "/b", "rb").read()
b = made(); calls = 1216; assert len(b) == calls + 224 * 5
# (the last 224 little calls are made by second_bridge itself: all of them lead to the same place)
to = b.index(bytes([0x48, 0x87, 0x04, 0x24]))
for i in range(224): assert b[calls + i * 5] == 0xe8 and int.from_bytes(b[calls + i * 5 + 1:][:4], "little") == (to - calls - i * 5 - 5) & 0xffffffff
assert "BRIDGE_CARRY = %d," % to in s, "BRIDGE_CARRY must be %d" % to
fine = 1
for name, bytes_ in (("o_bridge", b[:calls]), ("o_careful", made("-DORDERS"))):
    rows = [", ".join("0x%02x" % x for x in bytes_[i:i + 20]) for i in range(0, len(bytes_), 20)]
    t = "u8 %s[%d] = {\n    %s\n};" % (name, len(bytes_), ",\n    ".join(rows)); m = re.search(r"u8 %s\[\d+\] = \{.*?\};" % name, s, re.S)
    if m.group(0) != t: fine = 0; s = s[:m.start()] + t + s[m.end():]
if sys.argv[1:] == ["write"]: open(c, "w").write(s); print("written")
else: print("OK: bridge" if fine else "THE BYTES IN second.c AREN'T THOSE OF bridge.asm"); sys.exit(not fine)
