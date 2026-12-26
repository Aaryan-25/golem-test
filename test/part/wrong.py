# wrong.py IMAGE [ONLY]: everything that can be wrong with a pendrive. part make has to say no and write nothing outside Golem's part, and never touch another disk.
import sys, os, time, hashlib, tempfile, shutil; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); from stick import *
img = os.path.abspath(sys.argv[1]); W = tempfile.mkdtemp(dir="/tmp", prefix="part-wrong."); only = sys.argv[2] if len(sys.argv) > 2 else ""; bad = 0
def h(f): return subprocess.check_output(["sha256sum", f])[:64]
def around(f):                                            # everything but Golem's own part
    x = hashlib.sha256(); b = open(f, "rb"); x.update(b.read(1 << 20)); b.seek(65 << 20)
    while True:
        d = b.read(1 << 22)
        if not d: return x.hexdigest()
        x.update(d)
def poke(f, at, d): x = open(f, "r+b"); x.seek(at); x.write(d); x.close()
def resum(f, at):                                         # make the checksums right again after a change (at: the block of the head)
    x = open(f, "r+b"); x.seek(at * 512); hd = bytearray(x.read(512)); x.seek(struct.unpack_from("<Q", hd, 72)[0] * 512); l = x.read(16384)
    struct.pack_into("<I", hd, 88, zlib.crc32(l)); struct.pack_into("<I", hd, 16, 0); struct.pack_into("<I", hd, 16, zlib.crc32(hd[:92])); x.seek(at * 512); x.write(hd); x.close()
def sumonly(f):
    x = open(f, "r+b"); x.seek(512); hd = bytearray(x.read(512)); struct.pack_into("<I", hd, 16, 0); struct.pack_into("<I", hd, 16, zlib.crc32(hd[:92])); x.seek(512); x.write(hd); x.close()
def go(name, says, mb=1200, change=None, made=False, other=None, answer="yes", lantern=False, **k):
    global bad
    if only not in name: return
    s = big(img, W + "/s.img", mb); 
    if change: change(s)
    a = around(s); o = h(other) if other else None; e = []; t = ""
    p = start(s, **k)
    try:
        if lantern:                                       # (Golem can't note anything there, so it begins with a page about that)
            p.wait("last text", 60); time.sleep(4); p.send("\x1b"); time.sleep(3); p.send("needle\r")
        p.wait("golem> "); t = p.cmd("part look"); p.buf = b""; p.send("part make\r"); end = time.time() + 60
        while time.time() < end and "Type yes" not in p.text() and "golem> " not in p.text().split("part make")[-1]: p.pump(.3)
        t += p.text()
        if "Type yes" in p.text(): t += p.cmd(answer, "golem> ", 200)
    except AssertionError as x: e.append("STOPPED " + str(x)[-500:])
    finally: p.off()
    if says not in t: e.append("it didn't say: " + says + "\n" + t)
    if made:
        j = judge(s); e += j
    elif around(s) != a: e.append("something outside Golem's part was written")
    if other and h(other) != o: e.append("ANOTHER DISK WAS WRITTEN")
    print("  ok   " if not e else "  BAD  ", name, "|", [l for l in t.split("\n") if says[:20] in l][:1], *e, flush=True); bad += bool(e)
LAST = 1200 * 2048 - 1; HEAD2 = LAST if LAYOUT else 135167; LIST2 = HEAD2 - 32      # where the second head and its list are
go("no", "nothing was written", answer="no"); go("an empty answer", "nothing was written", answer="y")

if not LAYOUT: go("no free room at all", "There's no room", mb=66)
go("too little room", "There's no room", mb=500)
def part2(name="DATA", start=300000, size=400000):
    return lambda s: subprocess.check_call("sgdisk -e %s >/dev/null; sgdisk -n 2:%d:%d -c 2:%s %s >/dev/null" % (s, start, start + size, name, s), shell=True)
go("somebody else's second part", "another part on it already", change=part2())
go("a list with its end moved already (sgdisk -e)", "Done.", made=True, change=lambda s: subprocess.check_call("sgdisk -e %s >/dev/null" % s, shell=True))
def damage(at, d=b"\xff" * 16): return lambda s: poke(s, at, d)
go("the spare list is damaged", "", change=damage((LIST2 + 15) * 512), made=os.environ.get("MENDED", "1") == "1")      # (this firmware mends it by itself at the start, before Golem comes)
def renamed(s): poke(s, FRONT * 512 + 56, b"X\0"); poke(s, LIST2 * 512 + 56, b"X\0"); resum(s, 1); resum(s, HEAD2)
go("Golem's row has another name", "isn't as expected", change=renamed)
def mbr(s): poke(s, 446 + 16, bytes([0, 1, 1, 0, 12, 1, 1, 0]) + struct.pack("<II", 200000, 5000))
go("a mixed old and new list", "names more parts", change=mbr)
# The first list at places where it can't be, or may not be; the spare one at an odd place. And two odd but good ones.
def laid(front, spare=None, room=None, damage_=None):
    def f(s):
        import stick; lay(s, front, spare)
        for b in (1, LAST) if room else ():
            poke(s, b * 512 + 40, struct.pack("<Q", room)); resum(s, b)
        if damage_: damage_(s)
    return f
odd = "of a kind this doesn't know"
if LAYOUT:
    # (A first list at 0, 1, inside Golem's part or past the end: this firmware mends that from the spare one before Golem comes, or doesn't start. So that's tried in desk.sh.)
    go("a part could lie where the first list is", odd, change=laid(2016, room=2040))
    go("the spare list says it's inside Golem's part", "the spare head", change=laid(2016, spare=100000))
    go("the lists say different things", "both lists say the same 0", change=lambda s: (poke(s, LIST2 * 512 + 56, b"X\0"), resum(s, HEAD2)))
    go("the spare list lies further in front", "Done.", made=True, change=laid(2016, spare=LAST - 100))
clone = W + "/clone.img"
if only in "a clone": big(img, clone, 1200)
go("a disk inside, an exact copy of the pendrive", "Done.", made=True, other=clone, extra=("-drive", "if=none,id=w,format=raw,file=" + clone, "-device", "ide-hd,drive=w"))
go("an NVMe disk inside, an exact copy", "Done.", made=True, other=clone, extra=("-drive", "if=none,id=w,format=raw,file=" + clone, "-device", "nvme,serial=1,drive=w"))
go("a second pendrive, an exact copy", "Done.", made=True, other=clone, extra=("-drive", "if=none,id=w,format=raw,file=" + clone, "-device", "usb-storage,drive=w,bus=x.0,removable=on"))
go("a disk that can't be pulled out", "can't be pulled out", removable="off")
go("write-protected", "can't be written to", readonly=True, lantern=True)
def err(sector): return "driver=blkdebug,inject-error.0.event=none,inject-error.0.iotype=write,inject-error.0.errno=5,inject-error.0.sector=%d,image.driver=file,image.filename=%s"
import stick
def failing(name, sector, says):
    global bad
    if only not in name: return
    s = big(img, W + "/s.img", 1200); a = open(s, "rb").read(34 * 512); blank = W + "/b.img"; open(blank, "wb").write(bytes(1 << 20))
    p = PC(blank, stick=("-blockdev", err(sector) % (sector, s) + ",node-name=dl", "-device", "qemu-xhci,id=x", "-device", "usb-storage,drive=dl,bus=x.0,bootindex=0,removable=on"))
    try: p.wait("golem> "); p.cmd("part make", "Type yes"); t = p.cmd("yes", "golem> ", 200)
    finally: p.off()
    e = [] if says in t else [t]; e += judge(s, done=False)
    p = start(s)
    try: p.wait("golem> "); u = p.cmd("part look")
    finally: p.off()
    print("  ok   " if not e else "  BAD  ", name, "|", [l for l in t.split("\n") if "It stopped" in l], [l for l in u.split("\n") if "second part" in l], *e, flush=True); bad += bool(e)
L = LAST
failing("a block of the new part can't be written", 135168 + 2048, "list of parts wasn't changed"); failing("the new spare head can't be written", L, "It stopped"); failing("the copy of the list can't be written", 133125, "It stopped"); failing("block 1 can't be written", 1, "It stopped"); failing("the first list can't be written", FRONT, "It stopped")
if only in "a disk inside is all there is":
    s = big(img, W + "/s.img", 1200); a = around(s); p = PC(s, stick=("-device", "ide-hd,drive=d,bootindex=0"))
    try: p.wait("golem> "); t = p.cmd("part look") + p.cmd("part make")
    finally: p.off()
    ok = "USB socket" in t and around(s) == a; print("  ok   " if ok else "  BAD  ", "Golem started from a disk inside |", [l for l in t.split("\n") if "USB" in l][:1]); bad += not ok
shutil.rmtree(W); print("WRONG CASES, bad:", bad)
