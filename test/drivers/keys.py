# keys.py: does drivers/keys/bytes.c understand the bytes of the keyboard's controller? No PC needed. Both compilers: the ordinary one, and Golem's own.
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) + "/.."); import own
UP, AGAIN, SHIFT, CTRL, ALT, CAPS = 256, 512, 1, 2, 4, 8
def ev(k, l=0, w=0, f=0): return k | f | (ord(l) if isinstance(l, str) else l) << 16 | w << 24
TESTS = [("a letter", [0x1e, 0x9e], [ev(30, "a"), ev(30, "a", 0, UP)], []),
    ("it repeats itself", [0x1e, 0x1e], [ev(30, "a"), ev(30, "a", 0, AGAIN)], [30]),
    ("Shift and a, and Shift comes up first", [0x2a, 0x1e, 0xaa, 0x9e], [ev(42, 0, SHIFT), ev(30, "A", SHIFT), ev(42, 0, 0, UP), ev(30, "a", 0, UP)], []),
    ("three keys down at once", [0x11, 0x1e, 0x39], [ev(17, "w"), ev(30, "a"), ev(57, " ")], [17, 30, 57]),
    ("arrow, with a pretended Shift around it", [0xe0, 0x2a, 0xe0, 0x4b, 0xe0, 0xcb, 0xe0, 0xaa], [ev(203), ev(203, 0, 0, UP)], []),
    ("both Ctrl", [0x1d, 0xe0, 0x1d, 0x9d], [ev(29, 0, CTRL), ev(157, 0, CTRL), ev(29, 0, CTRL, UP)], [157]),
    ("right Alt", [0xe0, 0x38, 0xe0, 0xb8], [ev(184, 0, ALT), ev(184, 0, 0, UP)], []),
    ("Caps Lock turns letters, not numbers", [0x3a, 0xba, 0x1e, 0x02, 0x2a, 0x1f], [ev(58, 0, CAPS), ev(58, 0, CAPS, UP), ev(30, "A", CAPS), ev(2, "1", CAPS), ev(42, 0, CAPS | SHIFT), ev(31, "s", CAPS | SHIFT)], [30, 2, 42, 31]),
    ("Pause is left out", [0xe1, 0x1d, 0x45, 0xe1, 0x9d, 0xc5, 0x10], [ev(16, "q")], [16]),
    ("a key that was down before us comes up", [0x9c, 0x10], [ev(16, "q")], [16]),
    ("the keyboard lost some: everything comes up", [0x1e, 0xe0, 0x48, 0xff], [ev(30, "a"), ev(200), ev(30, 0, 0, UP), ev(200, 0, 0, UP)], []),
    ("answers to orders are no keys", [0xfa, 0xfe, 0xee], [], [])]
PLAIN = {2: "1234567890-=", 16: "qwertyuiop[]", 30: "asdfghjkl;'`", 43: "\\zxcvbnm,./", 55: "*", 71: "789-456+1230."}
BIG = {2: "!@#$%^&*()_+", 16: "QWERTYUIOP{}", 30: 'ASDFGHJKL:"~', 43: "|ZXCVBNM<>?", 55: "*", 71: "789-456+1230."}
def by_own():                                             # golem.c, made by Golem's own compiler (which is a part of Needle), and put into memory
    c = own.clang(own.memory(own.scripts("needle"))); src = own.memory(own.scripts("golem")); text = src.encode(); c.g.keep_text = own.ctypes.create_string_buffer(text, len(text) + 1)
    p = c("compile", c.g.keep_text, len(text)); assert p, "Golem's compiler doesn't take it: python3 test/drivers/builds.py"
    return own.run_program(own.ctypes.string_at(p, own.U.in_dll(c.g, "g_program_size").value), own.names_of(c, src, None))
bad = 0
for golem in (False, True):
    f = by_own() if golem else own.clang(own.memory(own.scripts("golem")))
    def row(rows, w):
        want = {k + i: ord(c) for k, t in rows.items() for i, c in enumerate(t)}; want.update({1: 27, 14: 8, 15: 9, 28: 13, 156: 13, 57: 32, 181: 47})
        return [(k, f("keys_letter_of", k, w), want.get(k, 0)) for k in range(256) if f("keys_letter_of", k, w) != want.get(k, 0)]
    for name, w, rows in (("every letter", 0, PLAIN), ("every letter with Shift", 1, BIG)):
        r = row(rows, w); bad += bool(r); print("own  " if golem else "clang", "WRONG" if r else "ok", name, r or "")
    for name, sent, want, down in TESTS:
        f("keys_forget"); (own.U.in_dll(f.g, "g_keys_caps") if f.g else own.U.from_address(f.at("keys_caps"))).value = 0
        for b in sent: f("keys_understand", b)
        got = []
        while len(got) < 99:
            e = f("keys_next")
            if not e: break
            got.append(e)
        held = [k for k in range(256) if f("keys_held", k)]; ok = got == want and held == sorted(down); bad += not ok
        print("own  " if golem else "clang", "ok" if ok else "WRONG", name, "" if ok else ([hex(x) for x in got], [hex(x) for x in want], held))
    f("keys_forget")                                       # too many for the ring: the newest are lost, and it says so. And the ring goes round
    for i in range(100): f("keys_understand", 0x1e)
    n = 0
    while f("keys_next"): n += 1
    ok = n == 64; bad += not ok; print("own  " if golem else "clang", "ok" if ok else "WRONG", "the ring holds 64:", n)
sys.exit(bad != 0)
