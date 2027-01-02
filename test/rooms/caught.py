#!/usr/bin/env python3
# caught.py OUT: a copy of Mantle's code in the folder OUT, with faults planted into it on purpose (test/rooms/caught.c). ONLY FOR TESTS: that Mantle is never published. Commands in it: mantle attack caught 1 100, and mantle attack circles (that one restarts the PC).
import os, shutil, sys
here = os.path.dirname(os.path.abspath(__file__)); top = os.path.abspath(here + "/../.."); out = os.path.abspath(sys.argv[1]); assert not out.startswith(top + "/mantle")
shutil.copytree(top, out, dirs_exist_ok=True, ignore=shutil.ignore_patterns(".git", "notes", "old", "guides", "out"))
def put(p, a, b):
    t = open(out + "/" + p).read(); assert t.count(a) == 1, (p, a); open(out + "/" + p, "w").write(t.replace(a, b))
os.remove(out + "/danger.c")      # (danger mode has no such commands)
shutil.copy(here + "/caught.c", out + "/mantle/trials/caught.c")
put("mantle.c", '#include "mantle/trials/parts.c"', '#include "mantle/trials/caught.c"\n#include "mantle/trials/parts.c"')
put("mantle/chips/parts.c", "void port_out(u64 port, u64 value, u64 bytes)\n{\n", "void port_out(u64 port, u64 value, u64 bytes)\n{\n    if (port == 0x5e5) { plant(value); return; }\n")
put("mantle/chips/parts.c", "u64 port_in(u64 port, u64 bytes)\n{\n", "void plant(u64 v); u64 plant_says();\nu64 port_in(u64 port, u64 bytes)\n{\n    if (port == 0x5e5) return plant_says() & 0xffffffff;\n")
put("mantle/trials/caught.c", "// plant_wild: a", "u64 plant_says() { return plant_bad; }\n// plant_wild: a")
put("mantle/start.c", '            if (starts(words, (u8 *)"attack all"))', '            if (starts(words, (u8 *)"attack caught")) { if (many > 5000) many = 100; caught_test(seed, many); }\n            else if (starts(words, (u8 *)"attack circles")) circles_test();\n            else if (starts(words, (u8 *)"attack loud")) loud_test();\n            else if (starts(words, (u8 *)"attack all"))')
put("test/rooms/fake.c", "#ifndef WHAT\n#define WHAT 0", "static u64 f12_(u64 a,u64 to,u64 c,u64 d,u64 e,u64 f,u64 g,u64 h,u64 i,u64 j){static u64 n;if(n)return 1;n=1;put16(to,22);put16(to+2,0);return 0;}\n#ifndef WHAT\n#define WHAT 0")
put("test/rooms/fake.c", "if(WHAT==3)r=walls_test();", "if(WHAT==12)r=caught_test(ATTACK,ROOMS);else if(WHAT==13)r=circles_test();else if(WHAT==14)r=loud_test();else if(WHAT==15){K[1]=(u64)f12_;r=deaf_test();}else if(WHAT==3)r=walls_test();")
# Foreign orders (test/rooms/foreign.c): mantle attack foreign 1 300. WHAT=16 ATTACK=1 ROOMS=300 run.sh.   WALL=2 with WHAT=12 to 15: the same faults with the full second wall (mantle/walls/porter.c).
import subprocess
subprocess.check_call(["nasm", "-f", "bin", here + "/foreign.asm", "-o", out + "/foreign.bin"]); b = open(out + "/foreign.bin", "rb").read(); t = open(here + "/foreign.c").read(); a = "u8 o_foreign[1] = {\n};"; assert a in t and len(b) == 48 * 64
open(out + "/mantle/trials/foreign.c", "w").write(t.replace(a, "u8 o_foreign[%d] = {\n%s\n};" % (len(b), ",\n".join(", ".join("0x%02x" % x for x in b[i:i + 20]) for i in range(0, len(b), 20)))))
put("mantle.c", '#include "mantle/trials/parts.c"', '#include "mantle/trials/foreign.c"\n#include "mantle/trials/parts.c"')
put("mantle/walls/second.c", "if (!second_program(0)) return 0;", "if (!second_program(0)) return 0; foreign_shows();")
put("mantle/walls/second.c", "u64 second_lists()\n", "void foreign_shows();\nu64 second_lists()\n")
put("mantle/walls/asked.c", "    if (what == ASK_MOMENT) {", "    if (what == ASK_MOMENT) foreign_marks(a);\n    if (what == ASK_MOMENT) {")
put("mantle/walls/asked.c", "u64 asked_wrong; ", "void foreign_marks(u64 a); u64 asked_wrong; ")
put("mantle/trials/caught.c", "void plant(u64 v)\n{\n", "void foreign_runs(u64 v);\nvoid plant(u64 v)\n{\n    if (v >= 1000) { foreign_runs(v); return; }\n")
put("mantle/start.c", '            if (starts(words, (u8 *)"attack caught"))', '            if (starts(words, (u8 *)"attack foreign")) { if (many > 5000) many = 100; foreign_test(seed, many); }\n            else if (starts(words, (u8 *)"attack caught"))')
put("test/rooms/fake.c", "if(WHAT==12)r=caught_test(ATTACK,ROOMS);", "if(WHAT==16)r=foreign_test(ATTACK,ROOMS);else if(WHAT==12)r=caught_test(ATTACK,ROOMS);")
put("test/rooms/fake.c", "static u64 f12_(", "static u64 fill_(u64 a,u64 n,u64 v,u64 d,u64 e,u64 f,u64 g,u64 h,u64 i,u64 j){fill((u8*)a,v,n);return 0;}\nstatic u64 f12_(")
t = open(out + "/test/rooms/fake.c").read(); assert t.count("B[31]=(u64)stall;") == 1; open(out + "/test/rooms/fake.c", "w").write(t.replace("B[31]=(u64)stall;", "B[31]=(u64)stall; B[45]=(u64)fill_;").replace("if(WHAT==12||WHAT==13)B[32]", "if(WHAT==12||WHAT==13||WHAT==16)B[32]"))
t = open(out + "/mantle/trials/caught.c").read(); n = "u64 plant_wall = %d;" % int(os.environ.get("WALL", "1"))
t = t.replace("u64 plant_secret,", n + "\nu64 plant_secret,", 1).replace("second_always = wall_;", "second_always = wall_ * plant_wall;").replace("second_always = 1;", "second_always = plant_wall;"); open(out + "/mantle/trials/caught.c", "w").write(t)
# LEAK=line, LEAK=door: the PORTER himself is broken on purpose, so that "FOREIGN 1" is worth something (test/rooms/foreign.c). line: one line too many stands in his table (4006, which mishaps of a page stop the room: harmless for the PC). door: he doesn't ask his table at all. "mantle attack foreign" must then say that a line wasn't refused, and never FOREIGN 1.
leak = os.environ.get("LEAK", "")
if leak == "line": put("mantle/walls/second.c", "void small_lines_()\n{\n", "void small_lines_()\n{\n    small_line(0x4006);\n")
if leak == "door":
    import re
    t = open(out + "/mantle/walls/porter.c").read(); m = re.search(r"u8 o_porter\[\d+\] = \{(.*?)\};", t, re.S); b = bytes(int(x, 16) for x in re.findall(r"0x[0-9a-f]{2}", m[1]))
    # test rax,r9; jnz .no (porter.asm, lines_): the jump goes away
    w = bytes([0x4c, 0x85, 0xc8, 0x0f, 0x85]); assert b.count(w) == 1; i = b.index(w) + 3; b = b[:i] + b"\x90" * 6 + b[i + 6:]
    open(out + "/mantle/walls/porter.c", "w").write(t[:m.start(1)] + ", ".join("0x%02x" % x for x in b) + t[m.end(1):])
if leak: print("PLANTED: the porter has a hole (%s)" % leak)
