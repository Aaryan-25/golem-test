# compiler.py: Golem's own compiler. 1. It builds Golem, and that Golem builds itself, the same to the last byte.
# 2. Thousands of random sums and loops give the same as the ordinary compiler (clang). 3. Mistakes are found, on the right line.
import os, sys, random, ctypes, re, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import own
src = own.scripts("needle"); U = ctypes.c_uint64
h = own.load(src, True); first = h.program
b = ctypes.create_string_buffer(h.text, len(h.text) + 1); p = h("compile", b, len(h.text)); assert p, "the second one found a mistake"
second = ctypes.string_at(p, h.var("program_size")); assert first == second, "the second one is different"
real = own.compile_(h.first, src.encode()); assert isinstance(real, bytes), real; print("Golem built by Golem builds itself: the same %d bytes" % len(first))
for w in ["golem", "lantern", "eye", "spider", "mantle"]:  # ... and the other five too, or "build" on the laptop would refuse them (as it did with Golem 67 and 68)
    f = own.compile_(h.first, own.scripts(w).encode()); assert isinstance(f, bytes), (w, f)
print("it can build the other five programs too")
src = src.split("\n" + own.pack.MARK + "needle/own/")[0] + "\n"      # from here on without the extensions that come along behind Needle
R = random.Random(int(os.environ.get("SEED", "6")))
V = ["a", "b", "c", "x", "y", "far", "line_[a & 7]", "line_[3]", "bytes[b & 15]", "bytes[5]", "own_[c & 3]", "own_[2]", "*(place + (x & 7))", "small[y & 7]", "place[1]", "f(a, 3)", "low"]
V = [("(u64)" + v if v[:5] in ("bytes", "small") or v == "low" else v) for v in V]      # (in C, sums of only small bytes have rules of their own)
def num(): return R.choice([str(R.randrange(20)), hex(R.getrandbits(R.choice([8, 16, 31, 32, 33, 63, 64]))), "'%c'" % R.choice("aZ09")])
def ex(d):
    if d == 0 or R.random() < .15: return R.choice(V) if R.random() < .7 else "((u64)%s)" % num()
    k = R.random(); a, c = ex(d - 1), ex(d - 1)
    if k < .60: return "(%s %s %s)" % (a, R.choice(["+", "-", "*", "&", "|", "^", "+", "-"]), c)
    if k < .68: return "(%s %s (%s | 1))" % (a, R.choice("/%"), c)
    if k < .76: return "(%s %s (%s & 63))" % (a, R.choice(["<<", ">>"]), c)
    if k < .88: return "((u64)(%s %s %s))" % (a, R.choice(["<", ">", "<=", ">=", "==", "!="]), c)
    if k < .94: return "((u64)(%s %s %s))" % (a, R.choice(["&&", "||"]), c)
    return R.choice(["((u64)(u8)(%s))", "((u64)!(%s))", "(0 - (%s))"]) % a
def bare(d): return " ".join([R.choice(V)] + ["%s %s" % (R.choice(["+", "-", "*", "&", "|", "^"]), R.choice(V)) for _ in range(d)])      # no ( ): who goes first?
def st(d):
    k = R.random(); t = R.choice(["a", "b", "c", "x", "y", "far", "line_[a & 7]", "own_[b & 3]", "*(place + 2)"])
    if d == 0 or k < .4: return "%s = %s;" % (t, ex(2) if R.random() < .7 else bare(4))
    if k < .5: return "bytes[%s & 15] = (u8)(%s); small[%d] = (u8)%s;" % (ex(1), ex(1), R.randrange(8), R.choice(V))
    if k < .65: return "if (%s) { %s } else %s" % (ex(1), st(d - 1), st(d - 1))
    if k < .75: return "if (%s) %s" % (ex(1), st(d - 1))
    if k < .9: i = "i%d" % d; return "for (u64 %s = 0; %s < %d; %s++) { if (%s) continue; %s if (%s) break; %s }" % (i, i, R.randrange(1, 6), i, ex(1), st(d - 1), ex(1), st(d - 1))
    j = "j%d" % d; return "{ u64 %s = %d; while (%s > 0) { %s--; %s } }" % (j, R.randrange(1, 5), j, j, st(d - 1))
n = 400
fs = ["u64 far; u64 line_[8] = { 1, 2, 0xffffffffffffffff, 4 }; u8 bytes[16] = { 200, 100, 7 }; u64 late(u64 a);\nu64 f(u64 a, u64 b) { if (b == 0) return a; return f(a * 3 + b, b - 1) ^ late(b); }\nu64 late(u64 a) { return a + 17; }\n"]
for i in range(n): fs.append("u64 t%d(u64 a, u64 b, u64 c) { u64 own_[4]; u8 small[8]; u64 *place = line_; u8 low = (u8)a; u64 x = b; u64 y = c; for (u64 i = 0; i < 4; i++) own_[i] = i * a; for (u64 i = 0; i < 8; i++) { small[i] = (u8)(b + i); line_[i] = line_[i] + i; } x = %s; y = %s; %s return a ^ b * 3 ^ c * 5 ^ x * 7 ^ y * 11 ^ far ^ line_[1] ^ line_[a & 7] ^ bytes[b & 15] ^ own_[1] ^ small[2]; }\n" % (i, ex(3), bare(6), " ".join(st(2) for _ in range(4))))
# Places that are plain numbers, and rows with a big number behind them: each of these must be true
P = ["(u64)((u64 *)4096 + 1 + 1) == 4112", "(u64 *)64 - (u64 *)8 == 7", "(u64 *)8 - (u64 *)64 + 7 == 0", "zq - (zq + k1) == 0 - k1", "zq + 400000 == zq + k4", "&zq[400000] == zq + k4", "zz + 400000 - 400000 == zz", "(u64)zq + 0x1000000 == (u64)zq + (k1 << 24)", "(u64)zz + 0x100000000 == (u64)zz + (k1 << 32)", "(u8 *)4096 + 3 - (u8 *)4096 == 3", "&zq[1] - zq == 1"]
fs.append("u64 zq[2] = { 1, 2 }; u64 zz[2];\n" + "".join("u64 place%d(u64 k1, u64 k4) { return %s; }\n" % (i, x) for i, x in enumerate(P)))
text = src + "\n" + "".join(fs)
c, g = own.load(text, False), own.load(text, True); done = 0
for i in range(n):
    for a in [(0, 0, 0), (1, 2, 3), (2**64 - 1, 7, 2**63)] + [(R.getrandbits(64), R.getrandbits(R.choice([3, 32, 64])), R.getrandbits(8)) for _ in range(12)]:
        x, y = c("t%d" % i, *a), g("t%d" % i, *a); done += 1
        if x != y: print(fs[i + 1]); raise SystemExit("WRONG: t%d%s: clang %x, Golem %x" % (i, a, x, y))
print("%d random sums, loops and ifs: all the same as the ordinary compiler" % done)
for i, x in enumerate(P): assert g("place%d" % i, 1, 400000) == 1, x
print("%d sums with places: right" % len(P))
E0 = "u64 efi_main(u64 a, u64 b)\n{\n%s\n}\n"
for bad, line, word in [("    u64 x = 1\n    return x;", 4, "return"), ("    return y;", 3, "y"), ("    u64 x = (1 + 2;\n    return x;", 3, ";"), ("    efi_main(1);\n    return 0;", 3, "efi_main"), ("    if (a) {\n    return 0;", 0, ""), ("    u8 c = a;\n    return c;", 3, ";"),
        ("    a = \"text;\n    return 0;", 3, '"'), ("    u8 *p = a;\n    return 0;", 3, ";"), ("    break;\n    return 0;", 3, "break"), ("    return 12abc;", 3, "12a"), ("    return 010;", 3, "01"), ("    a + 1 = 2;\n    return 0;", 3, "="), ("    return 1 +;", 3, ";"), ("    }\n    return 0;", 4, "return")]:
    r = own.compile_(h.first, (E0 % bad).encode()); assert not isinstance(r, bytes), "not noticed: " + bad
    print("  line %d, at %-10s %s" % (r[0], '"' + r[1] + '":', r[2])); assert not line or (r[0] == line and r[1] == word), (bad, r)
for t in ["u64 x; u64 x;" + E0 % "return 0;", "u64 g(u64 a);" + E0 % "return g(1);", "u64 q;", "u64 a[3] = { 1, 2, 3, 4 };", "", "}", "((((", "u64 efi_main(", "enum { A = ", '"', "'", "u64 f(u64 a) {" + "{" * 50, "/"]: r = own.compile_(h.first, t.encode()); assert not isinstance(r, bytes), t
s = src.encode()
for i in range(400):                                      # rubbish and half files: never a crash, never an endless loop
    k = R.randrange(len(s)); t = R.choice([s[:k], s[:k] + bytes(R.choices(b"(){};,*&=u64 \"'abc[]", k=5)) + s[k:], s[:k] + s[k + R.randrange(1, 40):]]); own.compile_(h.first, t[:R.choice([3000, 20000, len(t)])])
print("OK: the compiler")
