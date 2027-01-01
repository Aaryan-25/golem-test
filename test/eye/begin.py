# begin.py: Eye on Linux, without a PC: its own code, with small stand-ins for the pendrive and the memory (stand.c). test/eye.py uses it.
import ctypes, os, re, subprocess, sys, tempfile, shutil, glob
R = os.path.dirname(os.path.abspath(__file__)) + "/../.."; sys.path.insert(0, R + "/builder"); import pack
U = ctypes.c_uint64; HERE = os.path.dirname(os.path.abspath(__file__))
PROGRAMS = ["golem", "needle", "lantern", "eye", "spider", "mantle"]
STAND = "take give read_file write_file exists delete make_folder open close next_in ear_now add_date".split()
def without(src, names):                                  # take the inside of these functions away: only their first line stays
    for n in names:
        m = re.search(r"^(?:u64|u8|void) \**%s\([^;{]*\)\s*(?://[^\n]*)?\n?\s*\{" % n, src, re.M); assert m, n
        i = m.end(); deep = 1; quote = None
        while deep:
            c = src[i]
            if quote:
                if c == "\\": i += 1
                elif c == quote: quote = None
            elif c in "\"'": quote = c
            elif src.startswith("//", i): i = src.index("\n", i)
            elif c == "{": deep += 1
            elif c == "}": deep -= 1
            i += 1
        src = src[:m.end() - 1].rstrip() + ";" + src[i:]
    return src
def tree(to, code=R):                                     # a pendrive: every script, as builder/build.sh puts it there, and what Needle gave him
    shutil.rmtree(to, ignore_errors=True); os.makedirs(to)
    for p in PROGRAMS + ["danger"]: pack.unpack(pack.pack(code, p + ".c"), to)
    os.makedirs(to + "/extensions/given")
    for f in glob.glob(to + "/needle/own/*.c"): shutil.copy(f, to + "/extensions/"); shutil.copy(f, to + "/extensions/given/")
class Eye:
    def __init__(s, folder, who="eye", below=False, code=R):
        src = without(pack.pack(code, who + ".c").split("\n" + pack.MARK + "needle/own/")[0] + "\n", STAND); T = tempfile.mkdtemp(); s.T = T
        open(T + "/e.c", "w").write(src); f = ["clang", "-O1", "-fno-builtin", "-fPIC", "-w", "-c"]
        subprocess.check_call(f + ["-ffreestanding"] + (["-fsanitize=unsigned-integer-overflow", "-fsanitize-trap=all"] if below else []) + [T + "/e.c", "-o", T + "/e.o"])
        subprocess.check_call(["objcopy", "--prefix-symbols=g_", T + "/e.o"]); subprocess.check_call(["clang", "-O1", "-fPIC", "-w", "-c", HERE + "/stand.c", "-o", T + "/s.o"])
        subprocess.check_call(["clang", "-shared", "-o", T + "/e.so", T + "/e.o", T + "/s.o"]); s.g = ctypes.CDLL(T + "/e.so"); s.mem = {}
        ctypes.memmove(ctypes.addressof(ctypes.c_char.in_dll(s.g, "W")), folder.encode() + b"\0", len(folder) + 1); s.folder = folder
        s.ears = ctypes.create_string_buffer(1024 + 4096 * 128 + 64); s.set("ears", ctypes.addressof(s.ears)); s.numbers = dict(s.enums(src))
    def enums(s, src):
        for b in re.findall(r"\benum \{(.*?)\};", re.sub(r"//[^\n]*", "", src), re.S):
            for n, v in re.findall(r"([A-Z_0-9]+)\s*=\s*(0x[0-9a-fA-F]+|\d+)\s*(?=[,}]|$)", b): yield n, int(v, 0)
    def __call__(s, name, *a):
        f = getattr(s.g, "g_" + name); f.restype = U; return f(*[ctypes.c_char_p(x) if isinstance(x, bytes) else U(x) for x in a])
    def var(s, n, own="g_"): return U.in_dll(s.g, own + n).value
    def set(s, n, v, own="g_"): U.in_dll(s.g, own + n).value = v
    def text(s, at, most=2000): return ctypes.string_at(at, most).split(b"\0")[0].decode("latin1")
    def row(s, n): return ctypes.addressof(ctypes.c_char.in_dll(s.g, "g_" + n))      # where a row (u8 t[..]) lies
    def u64(s, at): return U.from_address(at).value
    # ---- what Eye knows, as Python has it
    def read(s): assert s("room_start"); s("read_code"); s("room_keep"); s.load()
    def load(s):
        n = s.var("def_count"); size = s.numbers["DEF_SIZE"]; code = ctypes.string_at(s.var("code"), s.var("code_used") + 8); s.code = code
        d = (U * (n * size)).from_address(s.var("defs")); s.defs = [tuple(d[i * size:i * size + 9]) for i in range(n)]
        s.scripts = [s.text(s("script_at", i), 100) for i in range(s.var("script_count"))]; s.names = [code[x[1]:x[1] + x[2]].decode() for x in s.defs]
        t = (U * (s.var("tie_count") * 3)).from_address(s.var("ties")); s.ties = [(t[i], t[i + 1]) for i in range(0, len(t), 3)]
    def find(s, name, script=None, kind=None): return [i for i, x in enumerate(s.defs) if s.names[i] == name and (kind is None or x[0] == kind) and (script is None or (x[0] != 6 and s.scripts[x[3]] == script))]
