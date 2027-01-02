# watch.py FOLDER DICE [KIND ...]: makes disks with Linux' own tools, lets a "program" change them, and compares what WATCH says (the program "good" that watch.sh built) with what was really done.
# The truth is kept by this script itself while it changes things: every file has a number of its own, so "renamed" and "a new one with the old name" can't be mixed up.
import os, random, shutil, struct, subprocess, sys
W, DICE = sys.argv[1], int(sys.argv[2]); KINDS = sys.argv[3:] or ["ntfs", "fat16", "fat32", "ext4", "two"]; M = W + "/m"; os.makedirs(M, exist_ok=True)
S = 512; bad = 0; subprocess.run(["umount", "-q", M])      # (an earlier try may have stopped in the middle)
def no(t): global bad; bad += 1; print("  NO   " + t, flush=True)
def sh(*a, **k): return subprocess.run(a, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, **k)
class Disk:
    """a disk with one partition; the file system lies in a file of its own while it's changed"""
    def __init__(self, kind, mb, first, seed):
        self.kind, self.first, self.n = kind, first, mb * 2048; self.fs = W + "/fs.img"; self.r = random.Random(seed); self.files = {}; self.dirs = {""}; self.next = 1; self.extra = []; self.clock = 1700000000
        open(self.fs, "wb").truncate(self.n * S)
        if kind == "ntfs": sh("mkntfs", "-F", "-q", "-s", "512", "-p", str(first), "-H", "16", "-S", "63", *(["-c", str(self.r.choice([512, 1024, 4096, 4096, 65536] if mb > 50 else [512, 1024, 4096]))]), self.fs)
        elif kind == "ext4": sh(self.r.choice(["mkfs.ext4", "mkfs.ext4", "mkfs.ext3", "mkfs.ext2"]), "-q", "-F", "-b", str(self.r.choice([1024, 4096])), "-I", str(self.r.choice([128, 256])), self.fs)
        else: sh("mkfs.fat", "-F", kind[3:], "-s", "1" if kind == "fat32" else "4", self.fs)
    def mount(self):
        if self.kind == "ntfs": sh("ntfs-3g", "-o", "streams_interface=windows,noatime", self.fs, M)
        elif self.kind == "ext4": sh("mount", "-o", "loop,noatime", self.fs, M)
    def umount(self):
        if not self.kind.startswith("fat"): sh("umount", M)
    def whole(self, to, boot=b"\xfa\x33"):                    # the whole disk: first sector, a gap, the partition, a little more
        with open(to, "wb") as f:
            m = bytearray(512); m[:len(boot)] = boot; k = {"ntfs": 7, "ext4": 0x83, "fat16": 6, "fat32": 12}[self.kind]; m[446:462] = struct.pack("<BBBBBBBBII", 128, 0, 0, 0, k, 0, 0, 0, self.first, self.n); m[510:512] = b"\x55\xaa"
            f.write(m); f.truncate((self.first + self.n + 100) * S); f.seek(self.first * S); shutil.copyfileobj(open(self.fs, "rb"), f, 1 << 20)
        for at, b in self.extra: g = open(to, "r+b"); g.seek(at * S); g.write(b); g.close()
    # what a program can do. "data": what's in the file
    def data(self, n=None): return self.r.randbytes(self.r.choice([0, 3, 100, 600, 700, 1500, 5000, 30000, 200000]) if n is None else n)
    def put(self, p, d, uid=None):
        if self.kind.startswith("fat"):
            t = W + "/one"; open(t, "wb").write(d); self.clock += 4; os.utime(t, (self.clock, self.clock)); sh("mcopy", "-o", "-m", "-i", self.fs, t, "::/" + p, env=dict(os.environ, MTOOLS_SKIP_CHECK="1"))
        else: open(M + "/" + p, "r+b" if p in self.files and uid else "wb").write(d)
        if not uid: uid = self.next; self.next += 1
        self.files[p] = (uid, d)
    def make(self, p, d=None): self.put(p, self.data() if d is None else d)
    def folder(self, p):
        if self.kind.startswith("fat"): sh("mmd", "-i", self.fs, "::/" + p)
        else: os.mkdir(M + "/" + p)
        self.dirs.add(p); self.files[p] = (self.next, None); self.next += 1
    def delete(self, p):
        if self.kind.startswith("fat"): sh("mdel", "-i", self.fs, "::/" + p)
        else: os.unlink(M + "/" + p)
        del self.files[p]
    def move(self, p, q):
        if self.kind.startswith("fat"): sh("mren" if p.rpartition("/")[0] == q.rpartition("/")[0] else "mmove", "-i", self.fs, "::/" + p, "::/" + q)
        else: os.rename(M + "/" + p, M + "/" + q)
        for x in [x for x in self.files if x == p or x.startswith(p + "/")]: self.files[q + x[len(p):]] = self.files.pop(x)
        for x in [x for x in self.dirs if x == p or x.startswith(p + "/")]: self.dirs.add(q + x[len(p):]); self.dirs.remove(x)
    def inside(self, p, at, d):                               # write into the middle of a file, it stays as long as it is
        u, o = self.files[p]; n = bytearray(o); n[at:at + len(d)] = d
        if self.kind.startswith("fat"): self.put(p, bytes(n), u); return
        f = open(M + "/" + p, "r+b"); f.seek(at); f.write(d); f.close(); self.files[p] = (u, bytes(n))
def run(disk, before, *more, prog="good"):
    P = W + "/pen"; os.makedirs(P + "/mantle/disks", exist_ok=True); os.makedirs(P + "/mantle/saves", exist_ok=True); os.makedirs(P + "/golem", exist_ok=True); open(P + "/golem/settings.txt", "w").write("set watch-rooms on\n")
    if os.path.exists(P + "/mantle/disks/x.img"): os.unlink(P + "/mantle/disks/x.img")
    os.link(before, P + "/mantle/disks/x.img"); return subprocess.run([W + "/" + prog, P, disk, *more], capture_output=True, text=True, errors="replace", timeout=1200)
def read(out):
    rows = []; f = {}
    for l in out.split("\n"):
        q = l.split("|")
        if q[0] == "ROW": rows.append(dict(shelf=int(q[1]), did=q[2], flags=int(q[3]), was=int(q[4]), now=int(q[5]), wrote=int(q[6]), path=q[7], old=q[8]))
        elif len(q) > 1: f[q[0]] = q[1:]
    return rows, f
def path(d, p): return ("/" + p) if d.kind == "ext4" else "\\" + p.replace("/", "\\")
def ask(x, d=None): return "".join(c if " " <= c <= "~" else "?" if not d or d.kind != "ext4" else "?" * len(c.encode()) for c in x)      # (Linux keeps a strange letter as two bytes or more)
def truth(d, was, now):
    """what must stand there: (what, path, path before)"""
    a = {u: (p, c) for p, (u, c) in was.items()}; b = {u: (p, c) for p, (u, c) in now.items()}; out = set()
    byname = d.kind.startswith("fat")
    if byname:
        # FAT has no number for a file: the same name in the same folder is the same file; else one that is gone, with the same first cluster, length and dates (so: nobody wrote in it since)
        key = lambda t, p: (t[p.rpartition("/")[0]][0] if "/" in p else 0, p.rpartition("/")[2].lower()); old = {key(was, p): p for p in was}; left = set(was); new = []
        for p, (u, c) in now.items():
            o = old.get(key(now, p))
            if o is None: new.append(p); continue
            left.discard(o)
            if c != was[o][1]: out.add(("changed", path(d, p), ""))
        for p in new:
            u, c = now[p]; o = a[u][0] if u in a else None
            if o in left and a[u][1] == c and c != b"": left.discard(o); out.add(("renamed", path(d, p), path(d, o)))
            else: out.add(("new", path(d, p), ""))
        return out | {("gone", path(d, p), "") for p in left}
    for u, (p, c) in b.items():
        if u not in a: out.add(("new", path(d, p), "")); continue
        o, oc = a[u]; up, ou = p.rpartition("/")[0], o.rpartition("/")[0]
        same_folder = (now[up][0] if up else 0) == (was[ou][0] if ou else 0) and p.rpartition("/")[2] == o.rpartition("/")[2]
        if not same_folder: out.add(("renamed", path(d, p), path(d, o)))
        elif c != oc: out.add(("changed", path(d, p), ""))
    for u, (p, c) in a.items():
        if u not in b: out.add(("gone", path(d, p), ""))
    return out
WIN = ["WINDOWS", "WINDOWS/system32", "WINDOWS/system32/config", "WINDOWS/system32/drivers", "WINDOWS/Prefetch", "WINDOWS/Tasks", "Documents", "Documents/Start Menu", "Documents/Start Menu/Programs", "Documents/Start Menu/Programs/Startup", "many", "deep"]
LIN = ["etc", "etc/init.d", "etc/cron.d", "home", "home/he", "home/he/.ssh", "boot", "usr", "usr/bin", "many", "deep"]
def build(kind, seed, mb, first):
    d = Disk(kind, mb, first, seed); r = d.r; d.mount()
    for p in (LIN if kind == "ext4" else WIN): d.folder(p)
    up = "deep"
    for i in range(r.randrange(3, 12)): up += "/f%d-%s" % (i, "x" * r.randrange(1, 12)); d.folder(up)
    many = 40 if kind.startswith("fat") else 400
    for i in range(many): d.make("many/file number %d.dat" % i)
    for i in range(30): d.make(r.choice(sorted(d.dirs - {""})) + "/old%d.%s" % (i, r.choice(["txt", "exe", "dll", "log", "a long ending"])))
    if kind != "ext4": d.make("WINDOWS/system32/config/software", d.data(70000)); d.make("WINDOWS/Prefetch/CALC.EXE-02CD573A.pf", d.data(7000)); d.make("boot.ini", b"[boot loader]")
    else: d.make("etc/crontab", b"# nothing\n"); d.make("etc/passwd", b"root:x:0:0\n")
    d.make("many/small.dat", d.data(120)); d.make("many/file dated.dat", d.data(560))                # (it lies in its record itself, and across the end of a sector)
    if kind == "ext4":                                        # two files that grow in turns: each lies in many pieces
        a, b = bytearray(), bytearray()
        for i in range(14):
            for n, x in (("usr/one", a), ("usr/two", b)): f = open(M + "/" + n, "ab"); y = d.data(5000); f.write(y); f.flush(); os.fsync(f.fileno()); f.close(); x += y
        for n, x in (("usr/one", a), ("usr/two", b)): d.files[n] = (d.next, bytes(x)); d.next += 1
    if not kind.startswith("fat"): d.make("gap\u00e9.txt", d.data(700))
    return d
def program(d, n):
    """the harmless program: it does a little of everything, and says what"""
    r = d.r; L = d.kind == "ext4"
    d.inside("many/small.dat", 7, b"CHANGED")
    if L: d.inside("usr/one", 66000, b"CHANGED")
    if L: d.make("etc/cron.d/evil", b"* * * * * root /usr/bin/evil\n"); d.make("usr/bin/evil", b"\x7fELF" + d.data(9000)); d.inside("etc/crontab", 2, b"EVIL")
    else:
        d.make("Documents/Start Menu/Programs/Startup/evil.lnk", d.data(900)); d.make("WINDOWS/system32/drivers/evil.sys", b"MZ" + d.data(20000)); d.make("WINDOWS/Prefetch/EVIL.EXE-1234ABCD.pf", d.data(5000))
        d.make("Documents/holiday.jpg", b"MZ\x90\0" + d.data(3000)); d.inside("WINDOWS/system32/config/software", 33000, b"Run=evil.exe"); d.inside("WINDOWS/Prefetch/CALC.EXE-02CD573A.pf", 600, b"again")
    for i in range(n):
        fs = sorted(p for p, (u, c) in d.files.items() if c is not None and "evil" not in p and "config" not in p and "Prefetch" not in p and "holiday" not in p and "dated" not in p and "small" not in p and "crontab" not in p and not p.startswith("usr/")); what = r.randrange(7); p = r.choice(fs)
        if what == 0: d.make(r.choice(sorted(d.dirs - {""})) + "/new%d.%s" % (i, r.choice(["txt", "exe", "tmp"])))
        elif what == 1: d.delete(p)
        elif what == 2: d.move(p, r.choice(sorted(d.dirs - {""})) + "/moved%d.txt" % i)
        elif what == 3 and len(d.files[p][1]) > 20: d.inside(p, r.randrange(len(d.files[p][1]) - 10), b"CHANGED!" + bytes([i % 256, i // 256]))
        elif what == 4: d.put(p, d.files[p][1] + d.data(3000), d.files[p][0])
        elif what == 5: d.delete(p); d.make(p, d.data(4000))   # the same name, another file
        elif what == 6 and i % 3 == 0: d.folder("many/dir%d" % i); d.make("many/dir%d/in it" % i)
    x = next(p for p in sorted(d.dirs) if p.startswith("deep/") and p.count("/") == 1); d.move(x, "deep/another name"); d.inside  # a folder deep below gets another name
def check(name, d, before, now, out, r, want, streams=()):
    rows, f = read(out.stdout); n0 = bad
    if out.returncode or "END" not in out.stdout and "NO " in out.stdout: no(name + ": " + (out.stdout[-600:] if "NO  " in out.stdout else "") + out.stderr[:1500])
    have = {(x["did"], x["path"], x["old"]) for x in rows if x["did"] in ("new", "gone", "changed", "renamed")}; want = {(a, ask(b, d), ask(c, d)) for a, b, c in want}
    if d.kind.startswith("fat"): have = {(a, b.lower(), c.lower()) for a, b, c in have}; want = {(a, b.lower(), c.lower()) for a, b, c in want}      # (mtools writes some names big)
    for x in sorted(want - have)[:6]: no("%s: done, and WATCH doesn't say it: %s" % (name, x))
    for x in sorted(have - want)[:6]: no("%s: WATCH says it, and nobody did it: %s" % (name, x))
    if len(have) != len([x for x in rows if x["did"] in ("new", "gone", "changed", "renamed")]): no(name + ": a row stands there twice")
    return rows, f, bad == n0
def by(rows, end, did=None): return [x for x in rows if x["path"].endswith(end) and (not did or x["did"] == did)]
def scene(kind, seed, big):
    r = random.Random(seed * 7 + 1); first = r.choice([63, 2048]); mb = {"ntfs": r.choice([24, 90]), "ext4": r.choice([24, 90]), "fat16": 24, "fat32": 40}[kind]
    d = build(kind, seed, mb, first); d.umount(); before, now = W + "/before.img", W + "/now.img"; d.whole(before); was = dict(d.files)
    d.mount(); program(d, 30 if kind.startswith("fat") else r.choice([10, 150])); dated = None; hidden = None
    if kind in ("ntfs", "ext4"):
        dated = "many/file dated.dat"; os.utime(M + "/" + dated, (1e9, 1e9))
    want = truth(d, was, d.files)
    if kind == "ext4":
        ours = [p for p in sorted(d.files) if p.startswith("many/file") and d.files[p] == was.get(p) and p != dated]; os.chmod(M + "/" + ours[0], 0o4755); os.link(M + "/" + ours[1], M + "/etc/cron.d/second name"); want.add(("new", "/etc/cron.d/second name", ""))
    if kind == "ntfs":
        hidden = next(p for p in sorted(d.files, reverse=True) if p.startswith("many/file") and d.files[p] == was.get(p)); open(M + "/" + hidden + ":evil.exe", "wb").write(b"MZ" + d.data(5000)); want.add(("changed", path(d, hidden), ""))
    d.umount(); d.extra = [(5, b"behind the first sector"), (first + d.n + 50, b"behind the last partition")]; d.whole(now, b"\xfa\x34"); name = "%s %d%s (%d MB, from sector %d)" % (kind, seed, " big" if big else "", mb, first)
    rows, f, fine = check(name, d, before, now, run(now, before, *(["big"] if big else [])), r, want)
    def must(t, is_):
        nonlocal fine
        if not is_: fine = False; no("%s: %s" % (name, t))
    S_ = f.get("SUMS", ["0"] * 5); starts = [x for x in rows if x["did"] == "start"]
    must("the first sector", any("first sector" in x["path"] and x["wrote"] == 1 for x in starts)); must("the gap before the partition", any("between the start" in x["path"] and x["wrote"] == 1 for x in starts)); must("behind the partition", any("behind a partition" in x["path"] and x["wrote"] == 1 for x in starts))
    must("the partition's own start, which nobody touched", not any("this partition" in x["path"] for x in starts)); must("nothing odd on a disk that's whole: " + str(f.get("ODD")), f.get("ODD") == ["0"])
    if dated: must("only its dates: " + dated, by(rows, path(d, dated), "dates"))
    if hidden: must("something hangs on " + hidden, [x for x in by(rows, path(d, hidden), "changed") if x["flags"] & 4])
    if kind == "ext4": must("who may run it: " + ours[0], by(rows, path(d, ours[0]), "rights"))
    if kind == "ext4": must("at the start", all(x["shelf"] == 0 for x in by(rows, "/etc/cron.d/evil") + by(rows, "/etc/crontab")) and by(rows, "/etc/crontab")); must("a program", by(rows, "/usr/bin/evil")[0]["shelf"] == 1)
    else:
        must("at the start", all(len(by(rows, x)) == 1 and by(rows, x)[0]["shelf"] == 0 for x in ("evil.lnk", "evil.sys", "config\\software"))); must("the started programs", {x["path"] for x in rows if x["did"] == "ran"} == {"EVIL.EXE", "CALC.EXE"})
        must("a program that says it's a picture", by(rows, "holiday.jpg") and by(rows, "holiday.jpg")[0]["flags"] & 18 == 18)
    for x in rows:
        if x["did"] in ("new", "changed") and not x["flags"] & 8:
            p = next((p for p in d.files if ask(path(d, p), d) == x["path"]), None)
            if p: must("%s is %d long, not %d" % (x["path"], len(d.files[p][1]), x["now"]), x["now"] == len(d.files[p][1]))
    print("  %s %s: %d rows, %s pieces are different (files %s, lists %s, start %s, no file %s), %s s" % ("ok  " if fine else "    ", name, len(rows), S_[4], S_[0], S_[1], S_[2], S_[3], f.get("TIME", ["?"])[0]), flush=True)
    return before, now
def spoil(kind, before, now, many):
    for i in range(1, many + 1):
        for big in ((), ("big",)) if i % 4 == 0 else ((),):
            o = run(now, before, *big, "dice", str(i))
            if o.returncode: no("%s, spoiled with the dice %d %s: %s %s" % (kind, i, big, o.stdout[-300:] if "NO  " in o.stdout else "", o.stderr[:1200])); return
    if kind == "ext4":                                        # a folder's list, spoiled by hand where it hurts: the last line of a block says that its name is 255 letters long, or that the next line is here, or far away
        x = bytearray(open(now, "rb").read()); places = []
        for fs in range(0, len(x) - 4096, S):      # (the journal has older copies of such a block: all of them are spoiled)
            if x[fs + 8:fs + 20] == b"file number ":
                e = last = fs
                while e < fs + 1024: last = e; e += max(8, struct.unpack_from("<H", x, e + 4)[0])
                places.append(last)
        for how, (o, v) in {"a name of 255 letters": (6, b"\xff"), "no step": (4, b"\0\0"), "a step of 65532": (4, b"\xfc\xff")}.items():
            y = bytearray(x)
            for last in places: y[last + o:last + o + len(v)] = v
            open(W + "/odd.img", "wb").write(y); o_ = run(W + "/odd.img", before, "odd")
            if not places or o_.returncode or read(o_.stdout)[1].get("ODD") == ["0"]: no("ext4, a folder's list with %s (%d places): %s %s" % (how, len(places), o_.stdout[-200:], o_.stderr[:900]))
    print("  ok   %s: %d spoiled disks: nothing breaks, and the sums fit" % (kind, many), flush=True)
def two(seed):
    """a disk as a new PC has it: the longer list of partitions (GPT), or a chain of them, with two different file systems. The second one's paths begin with 2:"""
    chain = seed % 2 == 0; a = build("fat16", seed, 24, 2048); one = W + "/a0"; shutil.copy(a.fs, one); wa = dict(a.files); program(a, 10); ta = truth(a, wa, a.files); shutil.copy(a.fs, W + "/a1")
    b = build("ntfs", seed, 24, 2048); b.umount(); shutil.copy(b.fs, W + "/b0"); wb = dict(b.files); b.mount(); program(b, 40); tb = truth(b, wb, b.files); b.umount(); shutil.copy(b.fs, W + "/b1")
    first, second = 2048, 2048 + a.n + 2048; end = second + b.n; imgs = []
    for k in "01":
        t = W + "/two" + k; f = open(t, "wb"); m = bytearray(512); m[510:512] = b"\x55\xaa"
        if chain:
            m[446:462] = struct.pack("<4xB3xII", 6, first, a.n); m[462:478] = struct.pack("<4xB3xII", 15, second - 63, b.n + 63); f.write(m)
            e = bytearray(512); e[510:512] = b"\x55\xaa"; e[446:462] = struct.pack("<4xB3xII", 7, 63, b.n); f.seek((second - 63) * S); f.write(e)
        else:
            m[446:462] = struct.pack("<4xB3xII", 0xee, 1, end + 100); f.write(m); h = bytearray(512); h[:8] = b"EFI PART"; struct.pack_into("<QII", h, 72, 2, 128, 128); f.write(h)
            for i, (x, n) in enumerate(((first, a.n), (second, b.n))): f.seek(2 * S + i * 128); f.write(b"K" * 16 + b"U" * 16 + struct.pack("<QQ", x, x + n - 1))
        f.truncate((end + 200) * S); f.seek(first * S); f.write(open(W + "/a" + k, "rb").read()); f.seek(second * S); f.write(open(W + "/b" + k, "rb").read()); f.close(); imgs.append(t)
    want = {(x, y.lower(), z.lower()) for x, y, z in ta} | {(x, ask("2:" + y).lower(), ask("2:" + z if z else "").lower()) for x, y, z in tb}
    o = run(imgs[1], imgs[0]); rows, f = read(o.stdout); have = {(x["did"], x["path"].lower(), x["old"].lower()) for x in rows if x["did"] in ("new", "gone", "changed", "renamed")}; name = "two partitions, %s" % ("a chain" if chain else "GPT")
    if o.returncode or have != want or f.get("ODD") != ["0"]: no("%s: missing %s, too many %s, odd %s %s" % (name, sorted(want - have)[:4], sorted(have - want)[:4], f.get("ODD"), (o.stdout[-200:] + o.stderr)[:900]))
    else: print("  ok   %s: %d rows" % (name, len(rows)), flush=True)
if __name__ == "__main__":
    for k in KINDS:
        if k == "two": two(1); two(2); continue
        for s in range(1, DICE + 1): b, n = scene(k, s, s % 2 == 0)
        spoil(k, b, n, DICE * 20)
    print("FILES %d" % (not bad)); sys.exit(bad > 0)
