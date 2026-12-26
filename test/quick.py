# quick.py: the one check before a version goes out, about a minute. Starts Golem on a pretend PC and uses it: Needle opens, edit, build
# (Needle without a restart, Golem with one), the idle look, and a Needle that freezes or is broken.
import sys, os, subprocess, shutil, time
here = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, here); from pc import PC; import own
W = os.environ.get("AT", "/tmp/quick"); SLOW = float(os.environ.get("SLOW", "1"))      # AT=/tmp/other: another folder. SLOW=3: on a busy computer: three times as patient
shutil.rmtree(W, ignore_errors=True); os.makedirs(W + "/code"); os.chdir(W); t0 = time.time()
sh = lambda c: subprocess.run(c, shell=True, capture_output=True).stdout
def make(out, golem=lambda s: s, needle=lambda s: s):
    open("code/golem.c", "w").write(golem(own.scripts()).replace("IDLE_FIRST = 10000, IDLE_AGAIN = 20000", "IDLE_FIRST = 3000, IDLE_AGAIN = 3000")); open("code/needle.c", "w").write(needle(own.scripts("needle"))); open("code/lantern.c", "w").write(own.scripts("lantern")); open("code/eye.c", "w").write(own.scripts("eye")); open("code/mantle.c", "w").write(own.scripts("mantle")); open("code/spider.c", "w").write(own.scripts("spider"))
    subprocess.check_call(["sh", here + "/../builder/build.sh", out], env=dict(os.environ, CODE="code"), stdout=subprocess.DEVNULL)
def start(w="golem> "): p = PC("q.img", extra=("-vga", "none", "-device", "VGA,edid=on,xres=1280,yres=800")); p.wait(w, 120); return p
def rest(p, t=1.5):                                     # let it finish what it is showing
    e = time.time() + t * SLOW
    while time.time() < e: p.pump(.1)
def told(p, x, t=3): rest(p, .3); p.buf = b""; p.send(x + "\r"); rest(p, t); return p.text()      # type it, and see what is there a moment later
def typing(p): p.wait("or just type", 120); rest(p, 3); p.buf = b""; p.send("needle\r"); p.wait("golem> ", 120); rest(p, 1); p.buf = b""      # after a start Lantern is there: its word needle opens the screen where you type
def say(x): print("%3.0f s  %s" % (time.time() - t0, x), flush=True)
LANTERN = not os.environ.get("NO_LANTERN")               # NO_LANTERN=1: leave out the lines about Lantern (since Lantern 5 its words are others: these lines need new ones)
make("out")
if len(sys.argv) > 1:                                    # an older golem6.img: update it from its update folder
    shutil.copy(sys.argv[1], "q.img"); sh("mcopy -o -i q.img@@1M out/golem.efi ::/update/golem.efi"); p = start(); p.cmd("update", "Type yes:"); assert "update: done" in p.cmd("yes"); p.off(); sh("mcopy -o -i q.img@@1M out/needle.efi ::/update/needle.efi")
    p = start("golem> "); t = p.text(); assert "Needle isn't here yet" in t and "update: needle " in t and "you changed" not in t, t[-900:]; say("came from the older Golem, and Needle put itself in")
else: shutil.copy("out/golem6.img", "q.img"); p = start()
t = p.cmd("info pc"); assert "needle, version" in t and "small command line" not in p.text(), t; t = p.cmd("help", "q: stop"); assert "edit FILE [LINE]" in t; p.buf = b""; p.send("q"); p.wait("golem> "); assert "newest.efi" in p.cmd("list needle"); assert "trying" not in p.cmd("list needle"); say("Needle opens, and passes on what Golem has to do")
assert "you changed nothing" in p.cmd("build"); rest(p, .5); p.buf = b""; p.send("hal"); p.wait("couldn't look: ", 30); time.sleep(5); p.send("f\r"); p.wait("half? Type help."); rest(p); say("idle: it looked, and the half-typed line was still there")
p.buf = b""; p.send("edit needle/commands.c 1\r"); p.wait("Esc: leave"); time.sleep(.8); p.send("// my own line\r"); p.send("\x13"); p.wait("saved"); p.send("\x1b"); time.sleep(.5); t = p.cmd("build", "This is the new needle", 60); assert "Building needle" in t and "Building golem" not in t; rest(p); assert "needle, version" in p.cmd("info pc"); assert "built" in p.cmd("list needle") and "trying" not in p.cmd("list needle"); say("edited Needle, built it here, and it opened without a restart")
rest(p); assert "build: done" in p.cmd("build golem", "Type restart to use", 60); rest(p); p.buf = b""; p.send("restart\r"); typing(p); assert "started as the newest" in p.cmd("info pc"); say("built Golem here, restarted into it"); assert "the one before it is used" not in p.cmd("check"); rest(p); p.cmd("auto off"); rest(p)      # (so that nothing comes in between from here on)
# the file manager, the menu, the info pages, an extension
DOWN, UP, ESC = "\x1b[B", "\x1b[A", "\x1b"
def keys(p, *k):
    for x in k: p.send([x], .07); p.pump(.05)
    rest(p, .4)
def picture(p, n): p.hand("screendump /tmp/quick/%s.ppm" % n) if os.environ.get("PICTURES") else 0
rest(p); p.buf = b""; keys(p, *"files\r"); p.wait("own files (", 30); rest(p, 2); assert "NAME" in p.text(), p.text()[-900:]; keys(p, *"nnotes.txt\r"); p.wait("Ctrl+E: menu"); keys(p, *"one two\rthree", "\x13", ESC); picture(p, "files")
keys(p, *"fbox\r"); keys(p, *"nold.txt\r"); p.wait("old.txt  line"); keys(p, *"abc", "\x13", ESC)
keys(p, ESC); rest(p); p.buf = b""; keys(p, *"files box\r"); p.wait("nothing in here", 30); rest(p, 2); assert "nothing in here" in p.text(); keys(p, ESC); rest(p); p.buf = b""; keys(p, *"files\r"); picture(p, "files2"); keys(p, ESC); rest(p)
t = told(p, "list"); assert "notes.txt" in t and "old.txt" in t and "box" in t, t; rest(p, .5); say("files: made two texts and a folder")
p.buf = b""; keys(p, *"files\r"); p.wait("own files (", 30); rest(p, 2); keys(p, *"nz.txt\r"); p.wait("z.txt  line"); keys(p, *"zz", "\x13", ESC); rest(p, 2); keys(p, "c"); rest(p, 1); keys(p, "v"); p.wait("it's here", 30); rest(p, 1); assert "it's here: copy-of-z.txt" in p.text(), p.text()[-600:]
keys(p, "r"); keys(p, *["\x08"] * 14, *"q.txt\r"); rest(p, 2); keys(p, "d"); rest(p, 1); keys(p, "n"); rest(p, 1); keys(p, "d"); rest(p, 1); keys(p, "y"); rest(p, 2); assert "in the bin: bin" in p.text(), p.text()[-900:]; keys(p, ESC); rest(p)
t = told(p, "list"); assert "z.txt" in t and "copy-of" not in t and "q.txt" not in t, t; rest(p, .5); say("copied, renamed, deleted")
p.buf = b""; keys(p, *"files EFI/BOOT\r"); p.wait("BOOTX64", 30); rest(p, 2); keys(p, "d"); rest(p, 1); assert "Golem needs this one" in p.text(); keys(p, "x"); rest(p, 1); keys(p, "r"); rest(p, 1); keys(p, "\x08"); rest(p, 1); keys(p, "d"); rest(p, 1); assert p.text().count("Golem needs") >= 4, p.text(); keys(p, ESC); rest(p); say("and it won't touch what Golem needs")
# (Needle's menu and the extensions: test/menu.py)
def fresh(p): rest(p, .3); p.buf = b""
assert "needle, version" in told(p, "info pc")
if LANTERN: p.buf = b""; keys(p, ESC); p.wait("or just type"); rest(p, 3); p.buf = b""; keys(p, *"list needle\r"); p.wait("newest.efi"); p.wait("Esc: back"); rest(p, 1); picture(p, "page"); assert "any key" not in p.text(); p.buf = b""; keys(p, ESC); p.wait("or just type"); rest(p, 1); p.buf = b""; keys(p, ESC); rest(p, 1); assert "golem> " not in p.text(); keys(p, *"files\r"); p.wait("own files (", 30); rest(p, 1); keys(p, ESC); rest(p)
if LANTERN: say("Lantern: Esc in Needle goes there, a command shows its page inside it, Esc stays in it, and Files opens in Needle")
if LANTERN:                                              # through every word of the menu: the light and all shadows move
    fresh(p)                                             # (Esc in Files went back to Lantern by itself, so it is open already, on the word NEEDLE)
    for x in ("whole pretend PCs", "updates, Wi-Fi, settings"): keys(p, DOWN); p.wait(x, 10)
    rest(p, 1); fresh(p); keys(p, DOWN); p.wait("who talks to whom", 10); keys(p, *"needle\r"); rest(p, 2); say("Lantern: up and down through the whole menu")
if LANTERN: p.buf = b""; p.send("build lantern\r"); p.wait("This is the new lantern", 60); rest(p); p.buf = b""; keys(p, *"lantern\r"); p.wait("or just type"); rest(p, 6); picture(p, "lantern"); keys(p, *"needle\r"); rest(p, 2); say("built Lantern here: " + told(p, "show lantern/speed.txt").split("txt")[-1].strip()[:110])
open("freeze.c", "w").write("// freeze: hangs\nvoid extension(u8 *words)\n{\n    while (words) { }\n}\n"); 
p.off(); sh("mcopy -o -i q.img@@1M freeze.c ::/extensions/freeze.c"); p = start(); p.buf = b""; keys(p, *"extensions freeze\r"); p.wait("about it", 30); keys(p, "\r"); p.wait("freeze is on", 30); keys(p, ESC, ESC); rest(p); p.send("freeze\r"); time.sleep(2); p.off(); p = start("or just type"); rest(p, 5); p.buf = b""; p.send("needle\r"); p.wait("freeze froze last time", 150); p.wait("golem> ", 30); rest(p); say("an extension that freezes is switched off at the next start")
p.off(); make("bad", needle=lambda s: s.replace("ext_check(); delete((u8 *)\"needle\\\\trying\");", "while (table) { } prompt(); delete((u8 *)\"needle\\\\trying\");")); assert "while (table) { } prompt" in open("code/needle.c").read()
sh("mcopy -o -i q.img@@1M bad/needle.efi ::/update/needle.efi"); p = start(); p.cmd("update", "Type yes:"); p.buf = b""; p.send("yes\r"); p.wait("No restart needed"); time.sleep(3); p.off()
p = start(); assert "newest needle didn't open" in p.text() and "needle, version" in p.cmd("info pc"); say("a Needle that freezes: after the restart, the one before opens")
p.off(); open("junk", "w").write("junk"); sh("mcopy -o -i q.img@@1M junk ::/needle/before.efi"); p = start(); assert "small command line" in p.text(); assert "golem.c" in p.cmd("list") and "part of Needle" in p.cmd("edit x"); p.off(); say("no Needle at all: Golem's own small command line"); print("OK: quick")
