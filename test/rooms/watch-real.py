# watch-real.py IMAGE FOLDER: WATCH in a real room (mantle/watch/): a program in the room writes onto its disk, and what Golem says afterwards is held beside what was really written. On a computer whose processor can really make rooms; SKIP elsewhere. Needs to be root (it makes the disk by mounting it).
# The disk is an NTFS as Windows has it, made and changed by test/part/watch.py; replay.asm in the room writes the changes, sector by sector, through the room's own BIOS. FOLDER gets pictures of the page in Eye. "WATCH-REAL 1" = good.
import os, re, shutil, struct, subprocess, sys, time
here = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, here + "/.."); sys.path.insert(0, here + "/../part")
cpu = open("/proc/cpuinfo").read(); f = "/sys/module/kvm_intel/parameters/nested"; nested = os.path.exists(f) and open(f).read().strip() in ("Y", "1"); make_only = os.environ.get("MAKE")
if not make_only and not (" vmx" in cpu and nested and os.access("/dev/kvm", os.W_OK)): print("SKIP: this computer can't make rooms"); sys.exit(0)
img, out = sys.argv[1:3]; out = os.path.abspath(out); os.makedirs(out, exist_ok=True); sys.argv = ["watch.py", out, "1"]; import watch as T; from pc import PC
good = 1
def say(ok, x):
    global good; print("  ok  " if ok else "  NO  ", x, flush=True); good &= bool(ok)
# 1. The disk before, and what will be written
S = 512; d = T.build("ntfs", int(os.environ.get("SEED", "3")), 24, 63); d.umount(); before, now = out + "/before.img", out + "/now.img"
code = open(subprocess.check_output(["sh", "-c", "nasm -f bin -o %s/replay.bin %s/replay.asm && echo %s/replay.bin" % (out, here, out)], text=True).strip(), "rb").read()
d.whole(before, code); was = dict(d.files); d.mount(); T.program(d, 60); want = T.truth(d, was, d.files); d.umount(); d.extra = [(5, b"behind the first sector")]; d.whole(now, code)
a, b = open(before, "rb").read(), open(now, "rb").read(); change = [i for i in range(len(a) // S) if a[i * S:i * S + S] != b[i * S:i * S + S]]; tabs = (len(change) * 4 + S - 1) // S; assert 0 < len(change) < 8000 and 0 not in change
lst = len(a) // S; code = code[:424] + struct.pack("<IHH", lst, tabs, len(change)); more = b"".join(struct.pack("<I", i) for i in change).ljust(tabs * S, b"\0") + b"".join(b[i * S:i * S + S] for i in change)
def whole(x): return code + x[len(code):] + more
open(before, "wb").write(whole(a)); open(now, "wb").write(whole(b)); print("  the program will write %d sectors, for %d things that are different" % (len(change), len(want)), flush=True)
if make_only: sys.exit(0)
# 2. The room
shutil.copy(img, "watch.img"); part = "watch.img@@1M"
def put(name, text): open("put.tmp", "w").write(text); subprocess.check_call(["mcopy", "-o", "-i", part, "put.tmp", "::/" + name])
for x in ("golem", "mantle", "mantle/rooms", "mantle/disks"): subprocess.run(["mmd", "-D", "s", "-i", part, "::/" + x], stdin=subprocess.DEVNULL, capture_output=True)
subprocess.check_call(["mcopy", "-o", "-i", part, before, "::/mantle/disks/x.img"]); put("golem/auto-off", "off\n"); put("golem/settings.txt", "set watch-rooms on\n"); put("mantle/rooms/tried.txt", "disk x.img\nmemory 64\ndisk stays yes\n")
p = PC("watch.img", base=("-machine", "q35", "-m", "1536", "-vga", "none", "-device", "VGA,xres=1360,yres=768"), stick=("-device", "ide-hd,drive=d,bootindex=0", "-device", "qemu-xhci,id=x"))
def pump(t):
    e = time.time() + t
    while time.time() < e: p.pump(.1)
def shot(name):
    p.hand("screendump %s/x.ppm" % out); time.sleep(1); from PIL import Image; Image.open(out + "/x.ppm").save("%s/%s.png" % (out, name)); os.remove(out + "/x.ppm")
def bare(t): return re.sub(r"\s", "", t)
def look(name):
    t = p.cmd("mantle watch", t=120); pump(1); print(t[-6000:], flush=True); b = bare(t); miss = [w for w in want if bare(w[0] + w[1]) not in b]
    say(not miss, "%s: everything that was done stands there (%d things)%s" % (name, len(want), "" if not miss else ", but not: %s" % miss[:5]))
    n = [int(x) for x in re.findall(r"(?:ATTHESTARTOFTHEPC|PROGRAMS|OTHERFILES):(\d+)", b)]; m = re.search(r"Differentonthedisk:(\d+)piecesof512bytes\.Infiles:(\d+),inthelistsofthefilesystem:(\d+),atthestart:(\d+),innofile:(\d+)", b)
    say(sum(n) == len(want) + 3, "%s: and nothing else: %s rows are %d, two started programs and the gap" % (name, n, len(want))); say(m and int(m[1]) == len(change), "%s: as many pieces as the program wrote: %s of %d" % (name, m and m[1], len(change)))
    say(m and sum(int(x) for x in m.groups()[1:]) == int(m[1]) and "DON'TFIT" not in b, "%s: the sums fit" % name); say("startedEVIL.EXE" in b and "startedCALC.EXE" in b, "%s: which programs were started" % name); say("APROGRAMTHATCALLSITSELFSOMETHINGELSE" in b, "%s: the program that says it's a picture" % name)
try:
    p.wait("golem> ", 120); p.buf = b""; p.send("mantle start tried\r"); pump(30); shot("the-room"); p.buf = b""; p.hand("sendkey f12"); pump(12); p.wait("golem> ", 60); pump(1)
    look("while it waits")
    p.send("eye\r"); pump(8)
    for i in range(4): p.hand("sendkey tab"); pump(1.5)
    shot("watch"); p.hand("sendkey right"); pump(1.5); p.hand("sendkey down"); pump(1); p.hand("sendkey down"); pump(1.5); shot("watch-start"); p.hand("sendkey ret"); pump(12); shot("watch-again"); p.hand("sendkey esc"); pump(4)
    # the room goes on, and ends. It's looked at once more, and then what it wrote goes into its disk
    p.buf = b""; p.send("\r"); p.wait("golem> ", 60); p.cmd("mantle room throw tried", t=120); pump(1)
    t = p.cmd("mantle watch", t=60); say("No room waits" in t.replace("\n", ""), "afterwards no room waits")
    p.send("eye\r"); pump(8)
    for i in range(4): p.hand("sendkey tab"); pump(1.5)
    shot("watch-ended"); p.hand("sendkey esc"); pump(3)
except AssertionError as x: say(0, "THE PC STOPPED, or a word never came: " + str(x)[-1500:])
p.off(); subprocess.check_call(["mcopy", "-o", "-i", part, "::/mantle/disks/x.img", out + "/after.img"]); c = open(out + "/after.img", "rb").read()
if os.environ.get("STAYS"): say(c == whole(b), "and the disk has exactly what the program wrote, nothing more")
else: say(c in (whole(a), whole(b)), "the disk's file is whole: %s" % ("as before" if c == whole(a) else "with what the program wrote"))
for x in ("before.img", "now.img", "after.img", "fs.img"): os.path.exists(out + "/" + x) and os.remove(out + "/" + x)
os.remove("watch.img"); print("WATCH-REAL %d" % good); sys.exit(not good)
