# shot-real.py IMAGE linux.bin FOLDER: PICTURE on a pretend PC whose processor can really make rooms (an Intel computer with KVM): the real firmware, the real mantle.efi, a small Linux in a room, and F7 pressed on a real keyboard's chip.
# It starts a room with "picture key yes", types two lines into it, presses F7, and reads the finished PNG off the pendrive. The first line has every letter once, so it teaches this script the shapes; with them it reads the second line out of the picture. So nobody believes Mantle that the picture is right.
# While that happens, a small program in the room looks at its clock without a break, and says the longest gap it saw. Then the same with the second wall, half and full, and a room without the setting: there F7 makes no picture.
# "SHOT-REAL 1" = good. It ends with "SKIP" where the computer can't do it, and never stops without one of the two words.
import io, os, subprocess, sys, time, shutil
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) + "/.."); from pc import PC
from PIL import Image
cpu = open("/proc/cpuinfo").read(); f = "/sys/module/kvm_intel/parameters/nested"; nested = os.path.exists(f) and open(f).read().strip() in ("Y", "1")
print("computer:", [l for l in cpu.split("\n") if "model name" in l][0].split(":")[1].strip(), flush=True)
if not (" vmx" in cpu and nested and os.access("/dev/kvm", os.W_OK)): print("SKIP: this computer can't make rooms"); sys.exit(0)
out = sys.argv[3]; os.makedirs(out, exist_ok=True); shutil.copy(sys.argv[1], "shot.img"); D = "shot.img@@1M"; bad = 0
def sh(*a): return subprocess.run(a, capture_output=True)
def put(name, text): open("put.txt", "w").write(text); assert not sh("mcopy", "-o", "-i", D, "put.txt", "::/" + name).returncode, name
def pictures(): return sorted(x.decode().split("/")[-1] for x in sh("mdir", "-b", "-i", D, "::/mantle/pictures").stdout.split(b"\n") if x.strip())
def check(good, t):
    global bad; print(("ok   " if good else "NO   ") + t, flush=True); bad += not good
assert not sh("mcopy", "-o", "-i", D, sys.argv[2], "::/mantle/linux.bin").returncode
sh("mmd", "-i", D, "::/mantle/rooms")
for name, more in (("shown", "picture key yes\r\n"), ("walled", "picture key yes\r\nsecond wall yes\r\n"), ("fully", "picture key yes\r\nsecond wall full\r\n"), ("silent", "picture key no\r\n")): put("mantle/rooms/" + name + ".txt", "disk linux\r\nmemory 64\r\n" + more)
EVERY = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789.,-_"; SAYS = "No room can forbid this picture, 2027."
# read_: the letters of a picture of 80 by 25, as text. Shapes only, whatever the colours are.
def read_(i):
    cell = lambda x, y: (lambda c: tuple(p != c[0] for p in c))(list(i.crop((x * 8, y * 19, x * 8 + 8, y * 19 + 19)).convert("RGB").getdata()))
    rows = [[cell(x, y) for x in range(80)] for y in range(25)]; empty = tuple([False] * 152); best = {}
    for r in rows:
        if len(set(r[:len(EVERY)])) == len(EVERY) and empty not in r[:len(EVERY)] and r[len(EVERY)] == empty: best = dict(zip(r, EVERY))
    best[empty] = " "; return ["".join(best.get(c, "?") for c in r).rstrip() for r in rows] if len(best) > 1 else []
p = PC("shot.img", base=("-machine", "q35", "-m", "1536"), stick=("-device", "ide-hd,drive=d,bootindex=0"))
def pump(t):
    e = time.time() + t
    while time.time() < e: p.pump(.2)
try:
    p.wait("golem> ", 200); p.cmd("auto off")
    for room in ("shown", "walled", "fully", "silent"):
        had = pictures(); p.buf = b""; p.send("mantle start " + room + "\r"); pump(45)
        p.send("clear; echo " + EVERY + "; echo '" + SAYS + "'\r", .08); pump(4)
        # (only what the shell itself can do: no program is started in between, so the gaps are the clock's)
        p.send("g=0; n=0; read o x </proc/uptime; o=${o%.*}${o#*.}; while [ $n -lt 60000 ]; do read t x </proc/uptime; t=${t%.*}${t#*.}; d=$((t-o)); [ $d -gt $g ] && g=$d; o=$t; n=$((n+1)); done; echo GAP $g\r", .08); pump(1)
        p.hand("sendkey f7"); pump(6); p.hand("sendkey f7"); pump(25); p.hand("screendump after-%s.ppm" % room); Image.open("after-%s.ppm" % room).save("%s/%s-our-screen.png" % (out, room))
        p.hand("sendkey f7"); pump(6)
        p.hand("sendkey f12"); pump(15); p.send("\x1b"); pump(2); new = [x for x in pictures() if x not in had]
        print("    ", room, new); t = []
        for n in new: open(out + "/" + n, "wb").write(sh("mtype", "-i", D, "::/mantle/pictures/" + n).stdout); i = Image.open(out + "/" + n); i.load(); t.append(read_(i)); check(i.size == (640, 475) and i.mode == "RGB", "%s: a whole PNG, %s" % (n, i.size))
        if room == "silent": check(not new, "a room without the setting: F7 makes no picture")
        else:
            check(len(new) == 3, room + ": three times F7, three pictures"); check(t and SAYS in t[0], room + ": read out of the first picture: " + "|".join(t[0] if t else [])[:200])
            gap = [l for l in (t[-1] if t else []) if l.startswith("GAP ")]; print("     the longest gap that the room saw on its clock, in hundredths of a second, with two pictures meanwhile:", gap)
            check(len(gap) == 1, room + ": the program in the room went on to its end")
        p.buf = b""; p.send("mantle room throw\r"); pump(6); said = p.text(); check("wiped, and gone" in said, room + " thrown away"); 
        if "wiped, and gone" not in said: print(said[-1500:])
except AssertionError as e: print("NO   the PC stopped, or said something else:", str(e)[-1500:]); bad += 1
p.off(); print("SHOT-REAL 0" if bad else "SHOT-REAL 1"); sys.exit(bad != 0)
