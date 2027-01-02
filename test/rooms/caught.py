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
