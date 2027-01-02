# lantern-real.py IMAGE FOLDER: the pages of Lantern that start rooms, pressed key by key on a pretend PC whose processor can really make rooms (an Intel computer with KVM).
# The disk of the room is another Golem that only starts with a UEFI. So one way through shows all of it: NEW ROOM; UEFI switched on under MORE; BIG PICTURE on; START; Lantern inside the room; F5; out; SAVED WITH F5, go on from it; a self-test from SETTINGS.
# It reads the text, looks on the disk what happened, and puts pictures of the screen into FOLDER. "LANTERN-REAL 1" = all of it went. ONLYKEYS=1: only the keys up to START, on any computer (no room can start there).
import os, re, subprocess, sys, time, shutil, socket
here = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, here + "/.."); from pc import PC
img, out = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2]); os.makedirs(out, exist_ok=True); only = os.environ.get("ONLYKEYS")
cpu = open("/proc/cpuinfo").read(); f = "/sys/module/kvm_intel/parameters/nested"; nested = os.path.exists(f) and open(f).read().strip() in ("Y", "1")
if not only and not (" vmx" in cpu and nested and os.access("/dev/kvm", os.W_OK)): print("SKIP: this computer can't make rooms"); sys.exit(0)
def sh(*a): return subprocess.run(a, capture_output=True, text=True)
# A bigger disk than builder/build.sh makes: the room's own disk has to fit too.
W = out + "/work"; shutil.rmtree(W, ignore_errors=True); os.makedirs(W + "/all"); big = W + "/big.img"; part = big + "@@1M"
sh("mcopy", "-s", "-n", "-i", img + "@@1M", "::/*", W + "/all/"); shutil.rmtree(W + "/all/tasks", ignore_errors=True)
for d in ("mantle/disks", "golem"): os.makedirs(W + "/all/" + d, exist_ok=True)
shutil.copy(here + "/../../mantle/uefi/ovmf.fd", W + "/all/mantle/ovmf.fd"); shutil.copy(here + "/../../mantle/linux/linux.bin", W + "/all/mantle/linux.bin"); open(W + "/all/golem/auto-off", "w").write("off")
inner = W + "/all/mantle/disks/inner.img"; shutil.copy(img, inner); open(W + "/off", "w").write("off"); sh("mdeltree", "-i", inner + "@@1M", "::/tasks"); sh("mcopy", "-o", "-i", inner + "@@1M", W + "/off", "::/golem/auto-off")
sh("truncate", "-s", "1026M", big); subprocess.run(["sfdisk", "-q", big], input="label: gpt\nstart=2048, size=2097152, type=EBD0A0A2-B9E5-4433-87C0-68B6B72699C7, name=\"GOLEM6\"\n", text=True, check=True)
sh("truncate", "-s", "1024M", W + "/p"); r = sh("mkfs.fat", "-F", "32", "-n", "GOLEM6", W + "/p"); assert not r.returncode, r.stderr
r = subprocess.run("mcopy -s -i %s/p %s/all/* ::/" % (W, W), shell=True, capture_output=True, text=True); assert not r.returncode, r.stderr
subprocess.run(["dd", "if=" + W + "/p", "of=" + big, "bs=1M", "seek=1", "conv=notrunc,sparse", "status=none"], check=True); os.remove(W + "/p")
def sh_raw(*a): return subprocess.run(a, capture_output=True).stdout
def files(folder): return sorted(x.split("/")[-1] for x in sh("mdir", "-b", "-i", part, "::/" + folder).stdout.split("\n") if x)
def text_of(name): return sh("mtype", "-i", part, "::/" + name).stdout
ESC, UP, DOWN = "\x1b", "\x1b[A", "\x1b[B"; shots = 0; SLOW = 1 if not only else 2.5
p = PC(big, base=("-machine", "q35", "-m", "2048", "-vga", "none", "-device", "VGA,xres=1360,yres=768"), stick=("-device", "ide-hd,drive=d,bootindex=0"))
def pump(t):
    e = time.time() + t
    while time.time() < e: p.pump(.1)
def press(*ks, t=1.5):                                   # press keys, and wait until nothing new is written for t seconds (a slow computer shows a page late)
    p.buf = b""
    for k in ks: p.send(k, 0 if k[0] == ESC and len(k) > 1 else .05); pump(.4)
    end = time.time() + 30; n = -1; since = time.time()
    while time.time() < end and time.time() < since + t:
        p.pump(.1)
        if len(p.buf) != n: n = len(p.buf); since = time.time()
    return p.text()
def shot(name):
    global shots
    p.hand("screendump %s/x.ppm" % W); time.sleep(1); from PIL import Image
    i = Image.open(W + "/x.ppm").convert("RGB"); i.save("%s/%02d-%s.png" % (out, shots, name)); shots += 1; return i
def check(good, t, seen=""):
    print(("ok   " if good else "NO   ") + t, flush=True)
    if not good: shot("no"); print(seen[-2500:] or p.text()[-2500:]); p.off(); shutil.rmtree(W, ignore_errors=True); sys.exit(1)
# go: down from word to word, until what stands under the word says this. (A line of it may end in the middle, so the spaces don't count.)
def has(t, says): return re.sub(r"\s", "", says) in re.sub(r"\s", "", t)
def go(says, t="", most=16):
    for i in range(most):
        if has(t, says): return t
        t = press(DOWN, t=SLOW)
    check(False, "a word that says: " + says, t)
def key(k): p.hand("sendkey " + k)
def same_picture(a, b):                                   # how much of two pictures is the same (the sand and the eye move)
    a, b = a.resize((340, 192)).tobytes(), b.resize((340, 192)).tobytes(); return sum(abs(x - y) < 40 for x, y in zip(a, b)) / len(a)
def white(i): return sum(x > 128 for x in i.convert("L").tobytes()) / (i.width * i.height)
# ---- a new room, from the pages
p.wait("or just type", 400); pump(3); go("whole pretend PCs", press(DOWN)); t = press("\r", t=2); go("choose a system, decide what it may do", t); t = press("\r", t=3)
go("your disk: the room starts from it", t); t = press("\r", t=4); S = "mantle/rooms/inner.txt"
check(files("mantle/rooms") == ["inner.txt"] and "big picture yes" in text_of(S) and "uefi" not in text_of(S), "NEW ROOM made the room's settings: BIG PICTURE on, no UEFI yet", t)
check("second wall full" in text_of(S), "and the whole second wall, unasked", t)
if os.environ.get("MEM"):                                # MEM=1024: the room gets so much memory first
    go("A save with more than this", t)
    for i in range(6):
        if "memory " + os.environ["MEM"] in text_of(S): break
        t = press("\r", t=3)
    check("memory " + os.environ["MEM"] in text_of(S), "MEMORY: %s MB" % os.environ["MEM"], t)
shot("permissions"); go("its picture, sound, its clock", t); t = press("\r", t=3); shot("more")
go("from a small room, without any rights", t); shot("wall-full"); t = press("\r", t=3); check("second wall no" in text_of(S) and has(t, "can reach all of the PC"), "SECOND WALL can be switched off", t); t = press("\r", t=3); check("second wall yes" in text_of(S), "Enter: half of it", t); t = press("\r", t=3); check("second wall full" in text_of(S), "Enter: the whole again", t); t = press(UP, t=3)
go("it starts as an older PC does, with a BIOS", t); t = press("\r", t=3); shot("uefi-on")
check(has(t, "it starts as a new PC does") and "uefi yes" in text_of(S) and "big picture yes" in text_of(S), "UEFI is on, and BIG PICTURE still is", t)
go("its picture card has 16 MB"); t = press("\r", t=3); check("big picture no" in text_of(S) and "uefi yes" in text_of(S), "BIG PICTURE switched off: UEFI doesn't change with it", t)
t = press("\r", t=3); check("big picture yes" in text_of(S) and "uefi yes" in text_of(S), "and on again", t)
go("F7 is the room's own key", t); t = press("\r", t=3); shot("picture-key-on"); check(has(t, "F7 takes a picture of it, from outside") and "picture key yes" in text_of(S) and "big picture yes" in text_of(S) and "uefi yes" in text_of(S), "PICTURE KEY switched on, and nothing else changed", t)
t = press(ESC, t=3)
if only: shot("end"); p.off(); shutil.rmtree(W, ignore_errors=True); print("LANTERN-REAL keys 1"); sys.exit(0)
# ---- start it, and look at Lantern inside of it
def says(name, t): print("     [%s] %s" % (name, re.sub(r"\s+", " ", t)[-420:]), flush=True)
def home():
    for i in range(6):
        t = press(ESC, t=2)
        if has(t, "or just type a command"): return
def in_rooms():                                          # MANTLE OF LIES is open afterwards
    home(); t = press(DOWN, t=2)
    if not has(t, "whole pretend PCs"): t = press(UP, t=2); go("whole pretend PCs", t)
    return press("\r", t=2)
t = press(ESC, t=2); t = press(ESC, t=2); go("switched off: it starts from its disk", t); t = press("\r", t=2); go("switch it on: it starts from its disk", t); shot("start"); p.buf = b""; p.send("\r")
for i in range(20):
    pump(9); seen = shot("room-%02d" % i)
    if i > 6 and white(seen) > .01: break
says("while it started", p.text()); check(white(seen) > .01, "something stands in the room's picture (look at it: is it Lantern?)")
# ---- F5, out of the room, and back from the page with the saves
key("f5"); pump(25); before = shot("after-f5"); n = [x for x in files("mantle/saves") if x.endswith(".room")]; check(len(n) == 1, "F5 wrote a save: " + " ".join(n))
# F7: the picture of the room, read off the pendrive, beside a picture of our whole screen (there it's stretched, so only alike)
from PIL import Image
pump(8); ours = shot("before-f7"); key("f7"); pump(8); n = files("mantle/pictures"); check(len(n) == 1 and n[0].startswith("inner_") and n[0].endswith(".png"), "F7 wrote a picture of the room: " + " ".join(n))
open(out + "/F7-" + n[0], "wb").write(sh_raw("mtype", "-i", part, "::/mantle/pictures/" + n[0])); its = Image.open(out + "/F7-" + n[0]); its.load(); its = its.convert("RGB")
print("     it is %d by %d, %d colours, like our screen: %.3f" % (its.width, its.height, len(its.getcolors(9999999)), same_picture(its, ours.crop(ours.convert("L").getbbox() or (0, 0, 1, 1))))); check(its.width >= 640 and its.height >= 480 and white(its) > .01, "a whole PNG of a room that draws pictures, and something is on it")
key("down"); pump(4); key("ret"); pump(8); other = shot("room-went-on"); print("     the picture of the save and the one a step later are the same by %.3f" % same_picture(before, other))
p.buf = b""; key("f12"); pump(15); shot("out"); says("out", p.text())
if os.environ.get("WALL"): check(text_of("mantle/wall.txt").strip() == os.environ["WALL"], "the wall that really stood around it: " + text_of("mantle/wall.txt").strip())      # (WALL=full: this Mantle is a test copy that writes down which wall it built)
t = in_rooms(); shot("rooms"); says("rooms", t)
go("your rooms: go on in one", t); t = press("\r", t=2); says("saves", t); go("go on from one, rename it, copy it", t); t = press("\r", t=3); shot("saved-with-f5"); check(has(t, "inner.img"), "the page SAVED WITH F5 shows the save, and what ran in it", t)
t = press("\r", t=2); check(has(t, "Go on"), "Enter opens it", t); t = press("\r", t=2); check(has(t, "Go on from it?"), "it asks first", t); shot("go-on")
p.buf = b""; p.send("y"); pump(30); says("after y", p.text()); after = shot("went-on"); like = same_picture(before, after); print("     like the picture when it was saved: %.3f, like the one a step later: %.3f" % (like, same_picture(other, after)))
check(like > .9 and white(after) > .01, "the room goes on from the save"); key("down"); pump(4); key("ret"); pump(8); shot("it-lives"); moved = same_picture(after, shot("it-lives-2")); print("     after two keys: %.3f" % moved)
p.buf = b""; key("f12"); pump(15); says("out again", p.text())
# ---- a self-test from its page
home(); press(*"settings", t=2); t = press("\r", t=3)
for i in range(8):
    if has(t, "Every room"): break
    t = press("e", t=2)
t = go("Makes a room, types in it", t); shot("tests"); p.buf = b""; p.send("\r"); pump(40); t = p.text(); shot("test-done"); says("the test", t)
check("NO " not in t and len(t) > 60, "the test A ROOM ran from its page (read above what it said)", t); print("the end:", t[-3000:])
p.off(); shutil.rmtree(W, ignore_errors=True); print("LANTERN-REAL 1")
