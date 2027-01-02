#!/usr/bin/env python3
# bridge.py: are the bytes of the bridge in mantle/walls/second.c (o_bridge, o_careful) the ones that bridge.asm gives, and the porter's in mantle/walls/porter.c (o_porter, o_asks, and where his ways begin) the ones of porter.asm? "OK: bridge" = yes. bridge.py write: put them there.
import re, struct, subprocess, sys, os, tempfile
here = os.path.dirname(os.path.abspath(__file__)); fine = 1
def made(what, *more):
    with tempfile.TemporaryDirectory() as d:
        subprocess.check_call(["nasm", "-f", "bin", *more, os.path.join(here, what), "-o", d + "/b"]); return open(d + "/b", "rb").read()
# the last 224 little calls are made by second_bridge itself: all of them lead to the same place
def little_calls(b, calls, to):
    assert len(b) == calls + 224 * 5
    for i in range(224): assert b[calls + i * 5] == 0xe8 and int.from_bytes(b[calls + i * 5 + 1:][:4], "little") == (to - calls - i * 5 - 5) & 0xffffffff
def script(name, rows_, numbers):
    global fine
    p = os.path.join(here, "../../mantle/walls", name); was = s = open(p).read()
    for n, v in numbers.items(): s, k = re.subn(r"\b%s = \d+" % n, "%s = %d" % (n, v), s); assert k == 1, n
    for n, b in rows_:
        rows = [", ".join("0x%02x" % x for x in b[i:i + 20]) for i in range(0, len(b), 20)]; t = "u8 %s[%d] = {\n    %s\n};" % (n, len(b), ",\n    ".join(rows))
        m = re.search(r"u8 %s\[\d+\] = \{.*?\};" % n, s, re.S); s = s[:m.start()] + t + s[m.end():]
    if s != was: fine = 0; print("not the same:", name)
    if sys.argv[1:] == ["write"]: open(p, "w").write(s)
b = made("bridge.asm"); to = b.index(bytes([0x48, 0x87, 0x04, 0x24])); little_calls(b, 1216, to)
script("second.c", [("o_bridge", b[:1216]), ("o_careful", made("bridge.asm", "-DORDERS"))], {"BRIDGE_CARRY": to})
b = made("porter.asm"); door, wake, nmi, mishaps, carry, calls = struct.unpack("<6I", b[-24:]); b = b[:-24]; little_calls(b, calls, carry); assert len(b) <= 4096
a = made("porter.asm", "-DSTUBS"); back = struct.unpack("<I", a[-4:])[0]; a = a[:-4]
script("porter.c", [("o_porter", b[:calls]), ("o_asks", a)], {"PORTER_DOOR": door, "PORTER_WAKE": wake, "PORTER_NMI": nmi, "PORTER_MISHAPS": mishaps, "PORTER_CARRY": carry, "PORTER_CALLS": calls, "ASKS_BACK": back, "ASKS_LONG": len(a)})
if sys.argv[1:] == ["write"]: print("written")
else: print("OK: bridge" if fine else "THE BYTES IN mantle/walls AREN'T THOSE OF THE .asm FILES"); sys.exit(not fine)
