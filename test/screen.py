# screen.py IMAGE: the bottom lines (where the Dell's screen has a dent) must stay empty, whatever is shown. Takes a picture too.
import sys, os, shutil, time, pyte
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pc import PC
shutil.copy(sys.argv[1], "/tmp/s.img"); p = PC("/tmp/s.img", extra=("-vga", "std")); scr = pyte.Screen(100, 31); st = pyte.ByteStream(scr); fed = [0]; worst = [0]
def look(what):
    if os.environ.get("TELL"): print("at", what, flush=True)
    st.feed(bytes(p.buf[fed[0]:])); fed[0] = len(p.buf); low = [i for i, l in enumerate(scr.display) if l.strip()]; worst[0] = max(worst[0], low[-1] if low else 0)
    assert not low or low[-1] < 27, "%s: line %d isn't empty: %r" % (what, low[-1], scr.display[low[-1]])
def go(x, w="golem> "): n = len(p.buf); p.send(x); e = time.time() + 60
def wait(w, frm):
    e = time.time() + 60
    while w.encode() not in p.buf[frm:] and time.time() < e: p.pump(.2); 
    if w.encode() not in p.buf[frm:]: r = bytes(p.buf[frm:][-600:]); p.off(); raise SystemExit("MISSING %s: %r" % (w, r))
p.wait("golem> ", 120); look("start")
for c, w in [("list mantle", "golem> ")] * 5 + [("list", "golem> ")] * 4 + [("info", "golem> ")] * 3 + [("x" * 240, "Type help")] * 4: n = len(p.buf); p.send(c + "\r", .01); wait(w, n); p.pump(.3); look(c[:9])
p.hand("screendump /tmp/screen1.ppm")
n = len(p.buf); p.send("show golem/screen.c\r"); wait("any key", n); p.pump(.3); look("show")
for i in range(6): n = len(p.buf); p.send(" "); wait("any key", n); p.pump(.2); look("show, page %d" % i)
n = len(p.buf); p.send("q"); wait("golem> ", n); n = len(p.buf); p.send("edit needle/compiler/outer.c 100\r"); wait("Esc: leave", n); p.pump(.5); look("edit")
for k in ["\x1b[B"] * 40 + ["\x1b[A"] * 10: p.send([k], .05); p.pump(.05); look("edit, moving")
for k in ["pgdn"] * 4 + ["pgup", "end"]: p.hand("sendkey " + k); p.pump(.5); look("edit, " + k)
p.hand("screendump /tmp/screen2.ppm"); n = len(p.buf); time.sleep(.5); p.send(["\x1b"], .5); wait("golem> ", n); p.pump(.3); look("after edit"); assert worst[0] == 26, "the screen isn't used up to the empty lines: %d" % worst[0]
last = [l for l in scr.display if l.strip()][-1]; assert last.startswith("golem>"), last
p.off(); print("OK: the lowest 4 lines stay empty")
