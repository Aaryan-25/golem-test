# saves-page.py IMAGE: what Lantern has for Mantle's saves, disks, permissions and tests, tried by pressing keys on a pretend PC (no rooms needed: Mantle only copies here).
# It reads the text (a serial line, 100 letters wide), and each time it's looked at on the disk what really happened. Pictures as wide as the Dell's screen: test/look.py.
# (The key Delete doesn't come through such a line: that one is tried with test/look.py, k:delete.)
import os, re, struct, subprocess, sys, time, shutil, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); from pc import PC
W = tempfile.mkdtemp(); ESC, UP, DOWN = "\x1b", "\x1b[A", "\x1b[B"
def sh(*a): return subprocess.run(a, capture_output=True, text=True)
def put(img, name, data):
    f = W + "/put"; open(f, "wb").write(data); p = ""
    for d in name.split("/")[:-1]: p += "/" + d; sh("mmd", "-D", "s", "-i", img + "@@1M", "::" + p)
    r = sh("mcopy", "-o", "-i", img + "@@1M", f, "::/" + name); assert not r.returncode, r.stderr
def names(img, folder): return sorted(x.split("/")[-1] for x in sh("mdir", "-b", "-i", img + "@@1M", "::/" + folder).stdout.split("\n") if x)
def get(img, name):
    f = W + "/got"; r = sh("mcopy", "-o", "-n", "-i", img + "@@1M", "::/" + name, f); return open(f, "rb").read() if not r.returncode else None
# save: a save as F5 writes it: the note, two pages, the fingerprint
def save(date=b"2026-12-30_2105-11", disk=b"winxp.img", cd=b"", kind=2, mark=b"GOLEMROOM-2"):
    n = bytearray(4096); n[0:len(mark)] = mark; struct.pack_into("<QQ", n, 24, 2 << 20, kind); n[1536 + 32:1536 + 32 + len(disk)] = disk; n[1536 + 352:1536 + 352 + len(cd)] = cd; n[2016:2016 + len(date)] = date
    b = bytes(n) + struct.pack("<Q", 0x1000) + b"x" * 4096 + struct.pack("<Q", 0x2000) + b"y" * 4096; h = 0xcbf29ce484222325
    for c in b: h = ((h ^ c) * 0x100000001b3) & (1 << 64) - 1
    return b + struct.pack("<Q", h)
def fresh(img, out): shutil.copy(img, out); return out
NASTY = save(b"2026\n  y: yes\r\b", b"a.img\n  Delete   y: yes     n: no\x1b[2J|", b"c d.iso")
def fill_(img, saves):
    for n, d in saves.items(): put(img, "mantle/saves/" + n, d)
FEW = {"winxp.2026-12-30_2105-11.room": save(), "winxp.before-the-update.room": save(b"2026-12-28_0911-02"), "debian.2026-12-31_2340-50.room": save(b"2026-12-31_2340-50", b"debian.img", b"debian-12.iso"),
       "2026-12-26_1705-33.room": save(b"2026-12-26_1705-33", b"", b"", 1), "hand.room": NASTY, "cut.room": save()[:-700], "odd name, longer than Mantle allows for any save at all.room": save(b"2026-12-20_0800-00")}
ROOM = b"disk winxp.img\r\nmemory 256\r\ninternet no\r\nshared no\r\nsound no\r\ndisk stays yes\r\n"
NET = b"".join(b"2026-12-31_21%02d-07  www.example%d.org  93.184.216.%d  port 443  sent %d  got %d  in 2 s\r\n" % (i % 60, i, i % 250, 300 + i, 9000 + i * 77) for i in range(120))
def start(img, extra=()):
    p = PC(img); p.wait("or just type", 150); time.sleep(2); return p
def keys(p, *ks, slow=.35):
    for k in ks: p.send(k, 0 if k[0] == ESC and len(k) > 1 else .05); e = time.time() + slow
    while time.time() < e: p.pump(.1)
def now(p, t=1.5):                                        # what comes on the screen from here on
    p.buf = b""; e = time.time() + t
    while time.time() < e: p.pump(.1)
    return p.text()
def press(p, *ks, t=1.5):
    p.buf = b""; 
    for k in ks: keys(p, k)
    e = time.time() + t
    while time.time() < e: p.pump(.1)
    return p.text()
done = []
def say(t): done.append(t); print("ok   ", t, flush=True)
def into(p):                                              # MANTLE OF LIES, SAVES, its last words
    press(p, DOWN, t=.5); press(p, "\r", t=2)
def check(good, t, seen=""):
    if not good: print("NO   ", t, "\n", seen[-1500:], names(img, S)); sys.exit(1)
    say(t)
def open_saves(p):                                        # MANTLE OF LIES, SAVES, SAVED WITH F5 (behind the one room)
    press(p, DOWN, "\r", t=2); press(p, "\r", t=2); press(p, DOWN); return press(p, "\r", t=4)
def wait(p, w, t=60):
    e = time.time() + t
    while time.time() < e and w not in p.text(): p.pump(.3)
    return p.text()
S = "mantle/saves"
if __name__ == "__main__":
    img = fresh(sys.argv[1], W + "/a.img"); put(img, "mantle/rooms/winxp.txt", ROOM); fill_(img, FEW)
    p = start(img); t = open_saves(p)
    check("2026-12-30 21:05" in t and "disk debian.img + CD debian-12.iso" in t, "the page shows the saves, when, and what ran in them", t)
    check("\x08" not in t and "\n  Delete" not in t, "a name with a line end in it stays inside its own line", t)
    t = press(p, "\r"); check("Go on" in t and "Rename" in t and "Copy" in t and "Delete" in t, "Enter opens one: four things to do", t)
    t = press(p, "\r"); check("Go on from it?" in t, "going on asks first", t)
    press(p, "n", DOWN); t = press(p, "\r"); check("name: " in t, "rename: the name stands there, to change it", t)
    press(p, *["\x08"] * 18); press(p, *"new/ "); t = press(p, "\r", t=3); check("debian.new.room" in names(img, S) and len(names(img, S)) == 7, "renamed, without the letters that aren't allowed", t)
    press(p, "\r", DOWN, "\r"); press(p, *["\x08"] * 20); t = press(p, "\r"); check("needs a letter" in t and len(names(img, S)) == 7, "an empty name isn't taken", t)
    press(p, *"cut"); t = press(p, "\r"); check("already" in t and len(names(img, S)) == 7, "a name that is there already isn't taken", t)
    press(p, *"x" * 50); t = press(p, "\r", t=3); check("cut" + "x" * 42 + ".room" in names(img, S), "the longest name: 45 letters", t)
    press(p, "\r", DOWN, DOWN, DOWN); t = press(p, "\r"); check("Delete this save for good?" in t, "deleting asks first", t)
    press(p, "n"); check(len(names(img, S)) == 7, "n: it stays")
    press(p, "\r"); t = press(p, "y", t=3); check(len(names(img, S)) == 6 and not [n for n in names(img, S) if "xxx" in n], "y: it's gone, and only that one", t)
    # (on a screen as narrow as this, Done. comes as a page: the first Enter closes it)
    first = get(img, S + "/winxp.2026-12-30_2105-11.room"); press(p, "\r", DOWN, DOWN, "\r"); press(p, "\r", t=2); t = wait(p, "Done.")
    check(get(img, S + "/winxp.2026-12-30_2105-11-2.room") == first, "a copy, the same to the last byte", t)
    # the last one of the list is the damaged one
    now(p, 5); press(p, "\r", t=3); t = press(p, "\r", t=5); check("05-11-2" in t, "back at the word; the page has the copy too", t); press(p, UP); t = press(p, "\r"); check("Rename" in t and "Go on" not in t and "Delete" in t, "a damaged save: only Rename and Delete", t)
    p.off(); print("SAVES-PAGE 1")
