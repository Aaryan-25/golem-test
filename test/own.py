# own.py: runs single functions of golem.c on the building computer, made by the ordinary compiler (clang) or by Golem's own.
import ctypes, mmap, os, re, struct, subprocess, sys, tempfile
U = ctypes.c_uint64
BUILDER = os.path.dirname(os.path.abspath(__file__)) + "/../builder"; sys.path.insert(0, BUILDER); import pack
def scripts(who="golem"): return pack.pack(BUILDER + "/..", who + ".c")          # all scripts in one text, as the compiler gets them
def script(text, name): return text.split(pack.MARK + name + "\n")[1].split("\n" + pack.MARK)[0].encode()          # one of them
def memory(src):                                          # there's no firmware here: "take" gives from a big shelf instead
    i = src.index("u8 *take(u64 size)\n{"); j = src.index("void give(u8 *p)"); k = src.index("\n", j)
    return src[:i] + "u8 *shelf; u64 shelf_at;\nu8 *take(u64 size) { u8 *p = shelf + shelf_at; shelf_at = shelf_at + (size + 23) / 16 * 16; fill(p, 0, size + 8); return p; }\nvoid give(u8 *p) { if (!p) shelf_at = 0; }" + src[k:]
def clang(src):
    src = src.split("\n" + pack.MARK + "needle/own/")[0] + "\n"      # (what comes along behind Needle isn't part of it)
    T = tempfile.mkdtemp(); open(T + "/g.c", "w").write(src)
    subprocess.check_call(["clang", "-O1", "-ffreestanding", "-fno-builtin", "-fPIC", "-c", T + "/g.c", "-o", T + "/g.o", "-w"])
    subprocess.check_call(["objcopy", "--prefix-symbols=g_", T + "/g.o"]); subprocess.check_call(["clang", "-shared", "-nostdlib", "-o", T + "/g.so", T + "/g.o"])
    g = ctypes.CDLL(T + "/g.so"); shelf = ctypes.create_string_buffer(64 << 20); g.keep = shelf
    U.in_dll(g, "g_shelf").value = ctypes.addressof(shelf)
    def f(name, *a): fn = getattr(g, "g_" + name); fn.restype = U; return fn(*[U(x) if isinstance(x, int) else x for x in a])
    f.g = g; return f
def compile_(f, text, var=None):                          # -> the program, or (line, word, what's wrong)
    var = var or (lambda n: U.in_dll(f.g, "g_" + n).value); b = ctypes.create_string_buffer(text, len(text) + 1); f("give", 0); p = f("compile", b, len(text))
    if p: return ctypes.string_at(p, var("program_size"))
    return var("mistake_line"), ctypes.string_at(var("mistake_word") if f.g is None else ctypes.addressof(ctypes.c_char.in_dll(f.g, "g_mistake_word"))).decode(), ctypes.string_at(var("mistake")).decode()
libc = ctypes.CDLL(None); libc.mmap.restype = ctypes.c_void_p; libc.mmap.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_long]
def run_program(p, places):                               # put a program from Golem's compiler into memory, and call its functions
    h = 64 + 24; size = struct.unpack_from("<I", p, h + 56)[0]; m = libc.mmap(None, size + 4096, 7, 0x22, -1, 0)
    for i in range(3):
        _, at, n, frm = struct.unpack_from("<IIII", p, 328 + i * 40 + 8); ctypes.memmove(m + at, p[frm:frm + n], n)
    bridges = {}
    def bridge(n):                                        # from the way Linux calls a function to the way Golem does: everything on the pile
        # rdi = the function, rsi = the list of what it's given
        c = b"\x55\x48\x89\xe5\x41\x54" + b"".join(b"\xff\xb6" + struct.pack("<I", i * 8) for i in range(n)) + b"\xff\xd7\x41\x5c\x5d\xc3"
        q = libc.mmap(None, 4096, 7, 0x22, -1, 0); ctypes.memmove(q, c, len(c)); return ctypes.CFUNCTYPE(U, U, U)(q)
    def f(name, *a):
        v = []; keep = []
        for x in a:
            if isinstance(x, bytes): x = ctypes.create_string_buffer(x, len(x) + 1)
            keep.append(x); v.append(x if isinstance(x, int) else ctypes.addressof(x))
        kind, at, n = places[name]; assert kind == 6 and n == len(a), name
        l = (U * max(len(v), 1))(*[x & (2**64 - 1) for x in v]); bridges.setdefault(n, None) or bridges.__setitem__(n, bridge(n)); return bridges[n](m + 4096 + at, ctypes.addressof(l))
    f.g = None; f.at = lambda name: m + places[name][1]; f.var = lambda name: U.from_address(f.at(name)).value; return f
def names_of(f, src, p):                                  # where every function and shared variable is: ask the compiler's own list
    g = f.g; at = U.in_dll(g, "g_names").value; n = U.in_dll(g, "g_names_count").value; T = ctypes.addressof(g.keep_text); out = {}
    code, data, zero = [U.in_dll(g, "g_" + x).value for x in ("orders_size", "stock_size", "far_size")]
    up = lambda x, k: (x + k - 1) // k * k; data_at = 4096 + up(code, 4096); zero_at = data_at + up(data, 16)
    for i in range(n):
        a, l, what, typ, num, things = struct.unpack("<6Q", ctypes.string_at(at + i * 48, 48)); name = ctypes.string_at(a, l).decode()
        out[name] = (what, num if what == 6 else (num - 2097152 + zero_at if num >= 2097152 else num + data_at), things)
    return out
def load(src, golem):
    f = clang(memory(src))
    if not golem: return f
    text = memory(src).encode(); f.g.keep_text = ctypes.create_string_buffer(text, len(text) + 1); f("give", 0); p = f("compile", f.g.keep_text, len(text))
    if not p: raise SystemExit("Golem's compiler: line %d, %s: %s" % (U.in_dll(f.g, "g_mistake_line").value, ctypes.string_at(ctypes.addressof(ctypes.c_char.in_dll(f.g, "g_mistake_word"))), ctypes.string_at(U.in_dll(f.g, "g_mistake").value)))
    p = ctypes.string_at(p, U.in_dll(f.g, "g_program_size").value); h = run_program(p, names_of(f, src, p)); h.program = p; h.text = text; h.first = f
    h.shelf = ctypes.create_string_buffer(64 << 20); U.from_address(h.at("shelf")).value = ctypes.addressof(h.shelf); return h
def efi(f, src):                                          # golem.efi, made by Golem's own compiler (as "build" does it)
    p = compile_(f, src.encode()); assert isinstance(p, bytes), p
    b = p + src.encode() + b"GOLEMEND" + struct.pack("<QQ", len(p), len(src.encode())); h = 0xcbf29ce484222325
    for x in b: h = (h ^ x) * 0x100000001b3 & (2**64 - 1)
    return b + struct.pack("<Q", h)
if __name__ == "__main__":                                # own.py IMAGE: put a Golem made by Golem's own compiler into it
    import sys
    s = scripts(); open("own.efi", "wb").write(efi(load(scripts("needle"), False), s))
    raise SystemExit(os.system("mcopy -o -i %s@@1M own.efi ::/EFI/BOOT/BOOTX64.EFI; rm own.efi" % sys.argv[1]))
