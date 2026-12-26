# mend.py IMAGE: what the audit of 24 December found, tried on a pretend PC: a power cut in the middle of saving or updating, the same text open twice,
# the keys of the folder list, a file's name with a digit in it, narrow screens. IMAGE is a golem6.img (it's copied first). About four minutes.
import sys, os, subprocess, shutil, time
here = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, here); from pc import PC
W = os.environ.get("W", "/tmp/mend-pc"); shutil.rmtree(W, ignore_errors=True); os.makedirs(W); shutil.copy(sys.argv[1], W + "/m.img"); os.chdir(W); t0 = time.time()
sh = lambda c: subprocess.run(c, shell=True, capture_output=True).stdout
def put(n, t): open("f", "wb").write(t if isinstance(t, bytes) else t.encode()); sh('mcopy -o -i m.img@@1M f "::/%s"' % n)
def disk(n): return sh('mtype -i m.img@@1M "::/%s"' % n).decode("latin1")
def there(n): return bool(sh('mdir -b -i m.img@@1M "::/%s"' % n))
def say(x): print("%3.0f s  %s" % (time.time() - t0, x), flush=True)
def start(w, h): p = PC("m.img", extra=("-vga", "none", "-device", "VGA,edid=on,xres=%d,yres=%d" % (w, h))); p.wait("golem> ", 240); return p
def quiet(p, t=1.0, most=40):                             # until nothing new was written for so long
    e = time.time() + most; last = time.time(); n = len(p.buf)
    while time.time() < e and time.time() - last < t:
        p.pump(.1)
        if len(p.buf) != n: n = len(p.buf); last = time.time()
def keys(p, *k):
    for x in k: p.send([x], .05); quiet(p, .25, 5)
    quiet(p)
def fresh(p): quiet(p, .5); p.buf = b""
def picture(p, n): p.hand("screendump %s/%s.ppm" % (W, n))
DOWN, UP, ESC, RIGHT, LEFT = "\x1b[B", "\x1b[A", "\x1b", "\x1b[C", "\x1b[D"
def row(name, *more): return [DOWN] * sorted([x[:-2] for x in os.listdir(here + "/../needle/own")] + list(more)).index(name)
sh("mmd -i m.img@@1M ::/box ::/extensions"); put("golem/auto-off", "off\n")
put("box/a.txt.was", "the old one\n"); put("box/a.txt.new", "the new one\n"); put("box/b.txt.was", "mine, no trace\n"); put("box/c.txt.was", "c old\n"); put("box/c.txt.new", "c new\n")
put("notes 2.txt", "one\ntwo zebra\nthree\n"); put("u.txt", "start\n"); put("extensions/settings.txt", "tree.show = Ctrl+T\ngoto.go = none\nautosave.after = 300\n")
put("extensions/stamp.c", "// stamp: puts a word into the text\nvoid extension(u8 *words) { put_in_text((u8 *)\"STAMP\"); }\n")
sh("mcopy -o -i m.img@@1M ::/lantern/newest.efi l.efi ; mcopy -o -i m.img@@1M ::/eye/newest.efi e.efi")
put("lantern/halfway", str(int.from_bytes(open("l.efi", "rb").read()[-8:], "little"))); put("eye/halfway", "12345"); ground = disk("lantern/look/ground.c"); put("lantern/look/ground.c", "// an older one\n"); put("eye/letters.c", "// changed by hand\n")
p = start(1280, 800); fresh(p)
assert disk("lantern/look/ground.c") == ground and not there("lantern/halfway"); kept = [x for x in sh("mdir -b -i m.img@@1M ::/mine").decode().split() if "lantern_look_ground" in x]; assert kept and "older" in disk(kept[0][3:]), kept
assert disk("eye/letters.c") == "// changed by hand\n" and not there("eye/halfway"); say("an update that was cut off is finished at the start; a note of one that never got in changes nothing")
assert "the new one" in p.cmd("show box/a.txt") and disk("box/a.txt") == "the new one\n" and not there("box/a.txt.was") and not there("box/a.txt.new"); fresh(p)
keys(p, *"files box\r"); assert " c.txt" in p.text() and "b.txt.was" in p.text(), p.text()[-900:]; keys(p, ESC); assert disk("box/c.txt") == "c new\n" and disk("box/b.txt.was") == "mine, no trace\n" and not there("box/b.txt"); say("a save that was cut off: the file is back when it's read, or its folder looked at. A file that only has such a name stays")
fresh(p); t = p.cmd("report hello", "report: not sent", 60); assert "no photo goes along" in t, t; fresh(p); p.cmd("clear"); t = p.cmd("report hello", "report: not sent", 60); assert "no photo" not in t, t; say("your own text on the screen: no photo. After clear: with one")
fresh(p); keys(p, *"edit extensions/count.c\r"); p.wait("Ctrl+E: menu"); keys(p, "\x05"); keys(p, RIGHT); p.wait("Enter: on/off", 20); keys(p, *row("count", "stamp")); fresh(p); keys(p, "e"); p.wait("you have open already", 20); keys(p, *[DOWN] * (len(row("save", "stamp")) - len(row("count", "stamp"))), "e"); p.wait("save.c  line", 20); keys(p, ESC); say("the same text isn't opened twice, another one is")
keys(p, ESC); keys(p, ESC); fresh(p); keys(p, *"extensions\r"); keys(p, *row("stamp", "stamp"), "\r"); p.wait("stamp is on", 60); keys(p, ESC); fresh(p)
keys(p, *"edit u.txt\r"); p.wait("Ctrl+E: menu"); fresh(p); keys(p, "\x05", RIGHT, *row("stamp", "stamp"), "r", "\r"); keys(p, " "); keys(p, ESC); quiet(p, 2); assert "u.txt (changed)" in p.text(), p.text()[-900:]; keys(p, "\x13"); p.wait("saved"); quiet(p); assert disk("u.txt") == "STAMPstart\n", disk("u.txt"); say("what a command changed in the open text counts as not saved")
fresh(p); keys(p, "\x1a"); p.wait("taken back"); keys(p, "\x13"); quiet(p); assert disk("u.txt") == "start\n"; keys(p, "\x14"); quiet(p); assert "notes 2.txt" in p.text(); fresh(p); keys(p, "(", "{", "\x08", "q"); keys(p, ESC, "\x13"); quiet(p); assert disk("u.txt") == "start\n", disk("u.txt"); say("while the folder list has the keys, no ( ) lands in the text")
fresh(p); keys(p, "\x15"); keys(p, *"zebra\r"); p.wait("notes 2.txt 2", 60); keys(p, "\r"); p.wait("notes 2.txt  line 2", 30); keys(p, ESC); say("search opens a file with a digit in its name, at the right line")
fresh(p); keys(p, *"edit u.txt\r"); p.wait("Ctrl+E: menu"); keys(p, *"abc"); keys(p, "\x1a"); p.wait("taken back"); keys(p, ESC); keys(p, "n"); p.off(); say("undo still works in the next text")
put("extensions/settings.txt", "tree.show = Ctrl+T\ngoto.go = none\nautosave.after = 300\ntree.wide = 60\nbeside.wide = 100\nbeside.show = Ctrl+G\n"); p = start(640, 480); fresh(p); keys(p, *"edit u.txt\r"); p.wait("u.txt", 60); keys(p, "\x14"); keys(p, ESC, "\x14", "\x14"); fresh(p); keys(p, "\x07"); p.wait("Show which text", 20); keys(p, *"notes 2.txt\r"); keys(p, "\x14"); quiet(p, 2); picture(p, "narrow"); keys(p, "\x14"); keys(p, *"zz", "\x13"); p.wait("saved", 30); quiet(p); assert disk("u.txt") == "zzstart\n", disk("u.txt"); say("two panels on a narrow screen: the text stays, and it goes on")
keys(p, ESC); keys(p, ESC); quiet(p, 3); picture(p, "lantern"); p.off(); print("OK: mend")
