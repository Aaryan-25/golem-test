# rename-real.py IMAGE FOLDER: a room gets another name while it waits, and then everything of it must still go on: its last moment, after the PC was off too, and a save that F5 made under the OLD name. On a computer whose processor can really make rooms.
# (The room has 128 MB: a save that no room belongs to may only have 64. So if the old name were forgotten, that save would be refused.) "RENAME-REAL 1" = all of it went. Made with the tools of lantern-real.py.
import os, re, subprocess, sys, time, shutil, socket
here = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, here + "/.."); from pc import PC
img, out = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2]); os.makedirs(out, exist_ok=True); only = None
cpu = open("/proc/cpuinfo").read(); f = "/sys/module/kvm_intel/parameters/nested"; nested = os.path.exists(f) and open(f).read().strip() in ("Y", "1")
if not only and not (" vmx" in cpu and nested and os.access("/dev/kvm", os.W_OK)): print("SKIP: this computer can't make rooms"); sys.exit(0)
def sh(*a): return subprocess.run(a, capture_output=True, text=True)
# A bigger disk than builder/build.sh makes: the room's own disk has to fit too.
W = out + "/work"; shutil.rmtree(W, ignore_errors=True); os.makedirs(W + "/all"); big = W + "/big.img"; part = big + "@@1M"
sh("mcopy", "-s", "-n", "-i", img + "@@1M", "::/*", W + "/all/"); shutil.rmtree(W + "/all/tasks", ignore_errors=True)
for d in ("mantle/disks", "golem"): os.makedirs(W + "/all/" + d, exist_ok=True)
shutil.copy(here + "/../../mantle/linux/linux.bin", W + "/all/mantle/linux.bin"); open(W + "/all/golem/auto-off", "w").write("off")
os.makedirs(W + "/all/mantle/rooms", exist_ok=True); open(W + "/all/mantle/rooms/first.txt", "w").write("disk linux\r\nmemory 128\r\n")
sh("truncate", "-s", "1026M", big); subprocess.run(["sfdisk", "-q", big], input="label: gpt\nstart=2048, size=2097152, type=EBD0A0A2-B9E5-4433-87C0-68B6B72699C7, name=\"GOLEM6\"\n", text=True, check=True)
sh("truncate", "-s", "1024M", W + "/p"); r = sh("mkfs.fat", "-F", "32", "-n", "GOLEM6", W + "/p"); assert not r.returncode, r.stderr
r = subprocess.run("mcopy -s -i %s/p %s/all/* ::/" % (W, W), shell=True, capture_output=True, text=True); assert not r.returncode, r.stderr
subprocess.run(["dd", "if=" + W + "/p", "of=" + big, "bs=1M", "seek=1", "conv=notrunc,sparse", "status=none"], check=True); os.remove(W + "/p")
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
def says(name, t): print("     [%s] %s" % (name, re.sub(r"\s+", " ", t)[-420:]), flush=True)
def home():
    for i in range(6):
        t = press(ESC, t=2)
        if has(t, "or just type a command"): return
def in_rooms():                                          # MANTLE OF LIES is open afterwards
    home(); t = press(DOWN, t=2)
    if not has(t, "whole pretend PCs"): t = press(UP, t=2); go("whole pretend PCs", t)
    return press("\r", t=2)

def typed(line, t=3):
    home(); return press(*line, "\r", t=t)
def start():
    global p
    p = PC(big, base=("-machine", "q35", "-m", "2048", "-vga", "none", "-device", "VGA,xres=1360,yres=768"), stick=("-device", "ide-hd,drive=d,bootindex=0")); p.wait("or just type", 400); pump(3)
def inside(): key("f12"); pump(12)
V, R = "mantle/saves", "mantle/rooms"
p.wait("or just type", 400); pump(3); home(); p.buf = b""; press(*"mantle linux go first", t=1); p.send("\r"); pump(45); a = shot("linux"); check(white(a) > .005, "the room FIRST runs", p.text())
for c in "echo one": key({" ": "spc"}.get(c, c))
key("ret"); pump(3); key("f5"); pump(20); old = [x for x in files(V) if x.startswith("first.2") and x.endswith(".room")]; check(len(old) == 1, "F5 wrote a save under the old name: %s" % old); saved = shot("saved")
for c in "echo two": key({" ": "spc"}.get(c, c))
key("ret"); pump(3); two = shot("two"); inside(); check("first.last" in files(V), "F12: its last moment is written: %s" % files(V), p.text())
t = typed("mantle room name first second one", 4); check("is called second one now" in t and "F5 saves too" in t, "another name, while it waits", t)
n = files(V); check("second one.last" in n and not [x for x in n if x.startswith("first.")] and files(R) == ["second one.txt"], "all its files have the new name: %s %s" % (n, files(R)))
p.buf = b""; typed("mantle room go second one"); pump(8); b = shot("went-on"); check(same_picture(two, b) > .97, "it goes on where it was (%.3f)" % same_picture(two, b), p.text())
for c in "echo three": key({" ": "spc"}.get(c, c))
key("ret"); pump(3); three = shot("three"); inside(); n = files(V); check("first.last" not in n and "second one.last" in n, "its next last moment goes to the new name: %s" % n)
p.off(); start(); typed("mantle room go second one"); pump(25); c_ = shot("after-the-PC-was-off"); check(same_picture(three, c_) > .97, "the PC was off: it goes on from its last moment (%.3f)" % same_picture(three, c_), p.text())
for c in "echo four": key({" ": "spc"}.get(c, c))
key("ret"); pump(3); inside(); n = files(V); check("first.last" not in n, "and still nothing is written under the old name: %s" % n)
s = [x for x in files(V) if x.endswith(".room")][0][:-5]; check(s.startswith("second-one.2"), "the F5 save has the new name: " + s)
typed("mantle save load " + s); pump(25); d = shot("old-save"); check(same_picture(saved, d) > .9, "the save that F5 made under the OLD name goes on (%.3f)" % same_picture(saved, d), p.text())
key("ret"); pump(2); inside(); n = files(V); check("first.last" not in n and files(R) == ["second one.txt"], "and that room is called by its new name: %s" % n)
p.off(); shutil.rmtree(W, ignore_errors=True); print("RENAME-REAL 1")
