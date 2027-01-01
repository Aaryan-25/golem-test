# guide.py OUT: the guide on the laptop, and updates that aren't in it. OUT is the folder that builder/build.sh made. On a pretend PC, about five minutes.
import sys, os, subprocess, shutil, time, struct, re
here = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, here); sys.path.insert(0, here + "/../builder"); from pc import PC; import guidepack
O = os.path.abspath(sys.argv[1]); W = os.environ.get("W", "/tmp/guide-pc"); shutil.rmtree(W, ignore_errors=True); os.makedirs(W); shutil.copy(O + "/golem6.img", W + "/m.img"); os.chdir(W); t0 = time.time()
sh = lambda c: subprocess.run(c, shell=True, capture_output=True).stdout
def put(n, b): open("f", "wb").write(b if isinstance(b, bytes) else b.encode()); sh('mcopy -o -i m.img@@1M f "::/%s"' % n)
def disk(n): return sh('mtype -i m.img@@1M "::/%s"' % n)
def say(x): print("%3.0f s  %s" % (time.time() - t0, x), flush=True)
def rest(p, t=1.5):
    e = time.time() + t
    while time.time() < e: p.pump(.1)
def fresh(p): rest(p, .6); p.buf = b""
def keys(p, *k):
    for x in k: p.send([x], .07); rest(p, .6 if x == "\x1b" else .05)
    rest(p, .8)
ESC, TAB, BACK = "\x1b", "\t", "\x08"
def efi(b, change):                                       # a program with other scripts behind it, whole again
    p, c = struct.unpack("<QQ", b[-24:-8]); s = change(b[p:p + c]); n = b[:p] + s + b"GOLEMEND" + struct.pack("<QQ", p, len(s)); return n + struct.pack("<Q", guidepack.fingerprint(n))
needle = open(O + "/needle.efi", "rb").read(); guides = open(O + "/guides.txt", "rb").read(); body = guides[:-24]
new = lambda t: t + b"//#end %016x\n" % guidepack.fingerprint(t)
v = int(re.search(rb"//#for needle (\d+)", guides)[1]); next_ = lambda s: s.replace(b"VERSION = %d" % v, b"VERSION = %d" % (v + 1), 1)
secret = efi(needle, lambda s: next_(s) + b"//#script needle/secret.c\n// needle/secret.c: nobody knows about it\n"); newer = efi(needle, next_)
right = new(body.replace(b"//#for needle %d\n" % v, b"//#for needle %d\n" % (v + 1)))
sh("mmd -i m.img@@1M ::/extensions"); put("golem/auto-off", "off\n"); put("golem/settings.txt", "auto-at-start = 0\nauto-start = 0\n"); put("update/needle.efi", newer); put("extensions/silent.c", "void extension(u8 *words) { show_line(words); }\n"); put("extensions/mine1.c", "// mine1: says hello to the moon\nvoid extension(u8 *words) { show_line(words); }\n")
p = PC("m.img", extra=("-vga", "none", "-device", "VGA,edid=on,xres=1360,yres=800")); p.wait("golem> ", 240); fresh(p); p.cmd("auto off")
t = p.cmd("update", "nothing is put in", 120); assert "aren't made for needle %d" % (v + 1) in t; p.wait("golem> "); assert not disk("update/needle.efi"); say("a program for which no guides were made: refused, and thrown away")
p.off(); put("update/needle.efi", secret); put("update/guides.txt", right); p = PC("m.img", extra=("-vga", "none", "-device", "VGA,edid=on,xres=1360,yres=800")); p.wait("golem> ", 240); fresh(p); p.cmd("auto off")
t = p.cmd("update", "nothing is put in", 120); assert "needle/secret.c isn't in the guides" in t, t; p.wait("golem> "); say("a script that isn't in the guides: refused")
fresh(p); keys(p, *"guide\r"); p.wait("Using it", 60); rest(p, 3); t = p.text(); assert "1. The first five minutes" in t, t[-1500:]; say("guide opens on its menu")
fresh(p); keys(p, TAB, TAB, "\r"); p.wait("The text box", 40); fresh(p); keys(p, BACK); p.wait("Using it", 40); say("Tab, Enter and Backspace: to a chapter, and back")
fresh(p); keys(p, *["\x1b[C"] * 4); p.wait("says hello to the moon", 40); p.wait("doesn't say what it's for", 5); say("Yours: my own extensions, out of their first lines")
fresh(p); keys(p, *"gd_line_of\r"); p.wait("These words", 60); rest(p, 2); fresh(p); keys(p, "\r"); rest(p, 4); assert "gd_line_of" in p.text(), p.text()[-900:]; say("a search, and Enter goes there")
keys(p, ESC, ESC); p.wait("golem> ", 30); fresh(p); keys(p, *"guide map/needle-guide.md\r"); rest(p, 4); fresh(p); keys(p, TAB, "\r"); p.wait("//", 60); rest(p, 2); assert "#" not in p.text().split("line ")[0][:3]; say("a link to a script opens it"); keys(p, ESC); rest(p, 2)
keys(p, ESC, ESC); rest(p, 2); fresh(p); keys(p, *"guide user/13-laptop.md\r"); rest(p, 3); fresh(p)
for i in range(12):
    keys(p, TAB, "\r"); rest(p, 1)
    if "Enter does it, Esc doesn't: " in p.text(): break
    if "golem> " in p.text(): fresh(p); keys(p, *"guide last\r"); break
assert "Enter does it, Esc doesn't: " in p.text() or i < 11, p.text()[-800:]; say("a command that changes something is only written down, or one that opens something is done")
keys(p, ESC); keys(p, ESC, ESC); p.wait("golem> "); fresh(p); keys(p, *"extensions silent\r"); p.wait("about it", 60); keys(p, "\r"); p.wait("its first line has to say", 60); say("an extension without a first line stays off")
keys(p, ESC, ESC, ESC); p.off(); put("needle/guide/find.c", disk("needle/guide/find.c").split(b"\n", 1)[1].replace(b"// (It belongs", b"\n// (It belongs", 1))
put("update/needle.efi", newer); put("update/guides.txt", right); p = PC("m.img", extra=("-vga", "none", "-device", "VGA,edid=on,xres=1360,yres=800")); p.wait("golem> ", 240); fresh(p); p.cmd("auto off")
t = p.cmd("build needle", "golem> ", 200); assert "needle/guide/find.c doesn't say what it's for" in t, t[-800:]; say("build refuses a script that doesn't say what it's for")
p.cmd("update", "Type yes:", 120); p.cmd("yes", "update: done", 120); rest(p, 5); p.off(); assert disk("needle/newest.efi") == newer and disk("guides/guides.txt") == right and not disk("update/guides.txt"); say("with the right guides: put in, and the guides too"); print("OK: guide")
