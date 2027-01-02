# film-real.py IMAGE linux.bin FOLDER: FILM on a pretend PC whose processor can really make rooms (an Intel computer with KVM): the real firmware, the real mantle.efi.
# A small Linux in a room shows a sentence for one second and wipes it, while keys are typed all the time. Then the whole memory of the pretend PC is saved from outside, and this script finds the film in it and takes it apart by itself: nobody believes Eye or Mantle that it's right. Once without and once with the second wall.
# Then Golem itself in a room with a big picture (GOLEMROOM=1): the film's last picture is laid beside a photo of the screen. At the end the page FILM of Eye is opened, and photographed.
# "FILM-REAL 1" = good. "SKIP" where the computer can't do it.
import os, re, shutil, struct, subprocess, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) + "/.."); from pc import PC
from PIL import Image
cpu = open("/proc/cpuinfo").read(); f = "/sys/module/kvm_intel/parameters/nested"; nested = os.path.exists(f) and open(f).read().strip() in ("Y", "1")
print("computer:", [l for l in cpu.split("\n") if "model name" in l][0].split(":")[1].strip(), flush=True)
if not (" vmx" in cpu and nested and os.access("/dev/kvm", os.W_OK)): print("SKIP: this computer can't make rooms"); sys.exit(0)
out = os.path.abspath(sys.argv[3]); os.makedirs(out, exist_ok=True); shutil.copy(sys.argv[1], "film.img"); D = "film.img@@1M"; bad = 0; MB = 1536; here = os.path.dirname(os.path.abspath(__file__))
def sh(*a): return subprocess.run(a, capture_output=True)
def put(name, text): open("put.txt", "w").write(text); assert not sh("mcopy", "-o", "-i", D, "put.txt", "::/" + name).returncode, name
def check(ok, t):
    global bad; print(("ok   " if ok else "NO   ") + t, flush=True); bad += not ok
assert not sh("mcopy", "-o", "-i", D, sys.argv[2], "::/mantle/linux.bin").returncode
for d in ("mantle/rooms", "golem"): subprocess.run(["mmd", "-D", "s", "-i", D, "::/" + d], stdin=subprocess.DEVNULL, capture_output=True)
put("golem/settings.txt", "set film-rooms on\n"); put("golem/auto-off", "off\n")
if os.environ.get("GOLEMROOM"): assert not sh("mcopy", "-o", "-i", D, here + "/../../mantle/uefi/ovmf.fd", "::/mantle/ovmf.fd").returncode; put("mantle/rooms/inner.txt", "disk golem\r\nmemory 256\r\nbig picture yes\r\n")
for name, more in (("open", ""), ("walled", "second wall yes\r\n")): put("mantle/rooms/" + name + ".txt", "disk linux\r\nmemory 64\r\n" + more)
p = PC("film.img", base=("-machine", "q35", "-m", str(MB), "-vga", "none", "-device", "VGA,xres=1360,yres=768"), stick=("-device", "ide-hd,drive=d,bootindex=0"))
def pump(t):
    e = time.time() + t
    while time.time() < e: p.pump(.2)
# film: find it in the PC's memory, and take it apart. [(time, kind, wide, high, bytes)], the film's clock, how many went early, the room's name
def film():
    dump = os.path.abspath("memory.bin"); p.hand("pmemsave 0 %d \"%s\"" % (MB << 20, dump)); want = MB << 20; e = time.time() + 120
    while time.time() < e and (not os.path.exists(dump) or os.path.getsize(dump) < want): p.pump(.5)
    pump(2); m = open(dump, "rb").read(); os.remove(dump); at = [i for i in range(0, len(m), 4096) if m[i:i+8] == b"FILM\0\0\0\0"]
    for a in at:
        q = lambda o: struct.unpack_from("<Q", m, a + o)[0]
        if not (319488 < q(8) < 1 << 28 and q(48) == q(8) - 319488 and q(24) <= 320 and q(32) < 320): continue
        r = []; now = (q(64), q(72), q(80)); buf = bytearray(m[a + 28672:a + 28672 + 290816]); long_ = lambda k, w: w * 2 if k == 1 else (w + 7) // 8
        if now[0]: r.append((q(88),) + now + (bytes(buf[:long_(now[0], now[1]) * now[2]]),))
        for i in range(q(24)):
            b = 256 + (q(32) + i) % 320 * 48; t, k, w, h, l, n = (q(b + j * 8) for j in range(6)); z = long_(k, w)
            if (k, w, h) != now: buf = bytearray(290816); now = (k, w, h)
            for o in range(l, l + n, z + 2): y = struct.unpack_from("<H", m, a + 319488 + o)[0]; buf[y * z:(y + 1) * z] = m[a + 319488 + o + 2:a + 319488 + o + 2 + z]
            r.append((t, k, w, h, bytes(buf[:z * h])))
        return r, q(16), q(56), m[a + 144:a + 174].split(b"\0")[0].decode()
    return [], 0, 0, ""
text = lambda f: "\n".join("".join(chr(c) if 32 <= c < 127 else " " for c in f[4][y * 160:(y + 1) * 160:2]).rstrip() for y in range(25)) if f[1] == 1 else ""
try:
    p.wait("golem> ", 200)
    for room in ("open", "walled"):
        p.buf = b""; p.send("mantle start " + room + "\r"); pump(45); p.send("clear\r", .05); pump(3)
        # the sentence is put together by the shell, so that what's typed isn't the sentence itself
        p.send("a=SHOWN; clear; echo $a-ONLY-$((6*7))-TIMES; sleep 1; clear\r", .05); pump(4)
        row = "".join("abcdefghijklmnopqrstuvwxyz"[i * 7 % 26] for i in range(60)); p.send("x=" + row + "; echo got ${#x} $x\r", .05); pump(4)
        for i in range(14): p.send("echo tick$((%d+1))\r" % i, .05); pump(4)
        t = time.time(); p.buf = b""; p.hand("sendkey f12"); pump(12); r, clock, early, who = film(); texts = [text(f) for f in r]; seen = [f for f, x in zip(r, texts) if "SHOWN-ONLY-42-TIMES" in x]
        print("     %s: %d pictures, the film's clock %.1f s, the oldest picture %.1f s before its end, %d went early" % (room, len(r), clock / 1000, (clock - r[0][0]) / 1000 if r else 0, early))
        check(len(r) > 20 and who == room, room + ": there's a film, and it's this room's"); check(any("got 60 " + row in x for x in texts), room + ": 60 letters typed while it was filmed: all arrived, in order")
        check(bool(r) and clock - r[0][0] >= 60000 and all(clock - f[0] <= 61000 for f in r[1:]), room + ": a whole minute is kept, and not more"); check("tick14" in (texts or [""])[-1], room + ": the last picture is the newest")
        if room == "open": first = r
        # (the sentence was more than a minute ago? Then only a shorter try can show it)
        p.buf = b""; p.send("mantle start " + room + "\r"); pump(4); p.send("a=AGAIN; clear; echo $a-ONLY-$((6*7))-TIMES; sleep 1; clear\r", .05); pump(5); p.hand("sendkey f12"); pump(12); r, clock, early, who = film(); texts = [text(f) for f in r]
        k = [i for i, x in enumerate(texts) if "AGAIN-ONLY-42-TIMES" in x]; check(bool(k) and "AGAIN-ONLY-42" not in texts[-1], room + ": what stood there for one second is on the film, and not on the last picture"); print("     it's on pictures", k, "of", len(r)); check(any("tick14" in x for x in texts), room + ": it waited and went on, and its film with it")
        if k: print("     it stood there for %.1f s" % ((r[min(k[-1] + 1, len(r) - 1)][0] - r[k[0]][0]) / 1000))
        p.buf = b""; p.send("\x1b"); pump(2); p.send("mantle room throw\r"); pump(8); said = p.text(); check("wiped, and gone" in said, room + " thrown away")
        if "wiped, and gone" not in said: print(said[-1200:])
    check(bool(film()[0]), "the room is gone, and its film is still there")
    if os.environ.get("GOLEMROOM"):
        p.buf = b""; p.send("mantle start inner\r"); pump(150); p.hand("screendump now.ppm"); pump(1); mine = Image.open("now.ppm").convert("L"); mine.save(out + "/golem-in-a-room.png"); p.hand("sendkey f12"); pump(20); r, clock, early, who = film(); big = [f for f in r if f[1] == 2]
        check(who == "inner" and len(big) > 30, "Golem in a room with a big picture: %d pictures, %s, %d went early" % (len(big), sorted({f[2:4] for f in big}), early))
        if big:
            steps = sorted(b[0] - a[0] for a, b in zip(big, big[1:])); print("     from one picture to the next: %d thousandths of a second mostly, %d at the most" % (steps[len(steps) // 2], steps[-1]))
            f = big[-1]; i = Image.frombytes("1", (f[2], f[3]), bytes(int("{:08b}".format(c)[::-1], 2) for c in f[4])).convert("L"); i.save(out + "/film-last.png"); a, b = (x.resize((85, 48), Image.BOX) for x in (i, mine)); like = sum(abs(x - y) < 60 for x, y in zip(a.getdata(), b.getdata())) / (85 * 48); check(like > .9 and i.getextrema()[1] == 255, "its last picture is like the photo of our screen: %.3f" % like)
    p.send("\x1b"); pump(2); p.send("\x1b"); pump(2); p.buf = b""; p.send("eye\r"); pump(15)
    for i in range(4): p.hand("sendkey tab"); pump(2)
    for n in ("page", "left", "home", "spc"):
        if n != "page": p.hand("sendkey " + n); pump(3)
        p.hand("screendump now.ppm"); pump(1); Image.open("now.ppm").save(out + "/eye-%s.png" % n)
    p.hand("sendkey esc"); pump(4); p.buf = b""; p.send("\r"); p.wait("golem> ", 60); check(True, "the page FILM was opened (look at the pictures), and Golem goes on")
except AssertionError as e: print("NO   the PC stopped, or said something else:", str(e)[-1500:]); bad += 1
p.off(); print("FILM-REAL 0" if bad else "FILM-REAL 1"); sys.exit(bad != 0)
