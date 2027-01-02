# film-page.py IMAGE FOLDER: the page FILM in Eye on a pretend PC that can't make rooms: off as it comes; on, without a film; and on a small screen beside TRAFFIC and WATCH. FOLDER gets the pictures. "FILM-PAGE 1" = good.
# MADE=1: IMAGE comes from a copy of the code in which Eye makes up a film for itself (test/film-made.sh): then the keys of the page are pressed too. (A real film of a real room: test/rooms/film-real.py)
import os, shutil, subprocess, sys, time
here = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, here); from pc import PC
from PIL import Image, ImageChops
img, out = sys.argv[1], os.path.abspath(sys.argv[2]); os.makedirs(out, exist_ok=True); good = 1; made = os.environ.get("MADE")
def say(ok, x):
    global good; print("  ok  " if ok else "  NO  ", x, flush=True); good &= bool(ok)
def go(name, settings, size, tabs, keys):
    shutil.copy(img, "film.img"); open("put.tmp", "w").write(settings); subprocess.run(["mmd", "-D", "s", "-i", "film.img@@1M", "::/golem"], stdin=subprocess.DEVNULL, capture_output=True)
    subprocess.check_call(["mcopy", "-o", "-i", "film.img@@1M", "put.tmp", "::/golem/settings.txt"]); open("put.tmp", "w").write("off\n"); subprocess.check_call(["mcopy", "-o", "-i", "film.img@@1M", "put.tmp", "::/golem/auto-off"])
    p = PC("film.img", base=("-machine", "q35", "-m", "768", "-vga", "none", "-device", "VGA,xres=%d,yres=%d" % size)); shots = {}
    def pump(t):
        e = time.time() + t
        while time.time() < e: p.pump(.1)
    def shot(n): p.hand("screendump %s/x.ppm" % out); time.sleep(1); i = Image.open(out + "/x.ppm").convert("L"); i.load(); i.save("%s/%s-%s.png" % (out, name, n)); os.remove(out + "/x.ppm"); shots[n] = i.crop((0, 44, size[0] - 100, size[1] - 150))
    p.wait("golem> ", 120); pump(1); p.buf = b""; p.send("eye\r"); pump(20 if size[0] > 1000 else 14)
    for i in range(tabs): p.hand("sendkey tab"); pump(3)
    shot("page")
    for k in keys: p.hand("sendkey " + k); pump(4); shot(k)
    p.hand("sendkey esc"); pump(5); p.buf = b""; p.send("\r"); alive = "golem> " in p.wait("golem> ", 60); p.off(); os.remove("film.img"); return shots, alive
# (the CRT's static makes any two photos a little different. So only dots that went from dark to bright or back count, and there must be a good many, or nearly none)
much = lambda a, b: sum(ImageChops.difference(a, b).histogram()[90:]) * 1000 / (a.width * a.height)
differ = lambda a, b: much(a, b) > .5
if not made:
    a, alive = go("off", "set lines 4\n", (1360, 768), 4, []); say(alive, "as it comes: off, and Golem goes on")
    b, alive = go("on", "set film-rooms on\n", (1360, 768), 4, ["left", "spc", "ret", "delete"]); say(alive and differ(a["page"], b["page"]), "on: one page more, and it says that there's no film yet")
    c, alive = go("all", "set film-rooms on\nset watch-rooms on\nset traffic 1\n", (800, 600), 6, []); say(alive, "with TRAFFIC and WATCH beside it, on a small screen")
else:
    b, alive = go("made", "set film-rooms on\n", (1360, 768), 4, ["left", "home", "spc", "end", "ret", "down", "pgup", "delete"])
    say(alive, "the keys, and Golem goes on"); say(differ(b["page"], b["left"]) and differ(b["left"], b["home"]), "left and Home show other pictures"); say(differ(b["home"], b["spc"]), "Space: it plays"); say(much(b["end"], b["page"]) < .2, "End: the newest again, exactly the same"); say(differ(b["end"], b["ret"]), "Enter: dot for dot"); say(differ(b["ret"], b["down"]), "down moves it"); say(differ(b["pgup"], b["delete"]), "Delete: it's gone")
print("FILM-PAGE %d" % good); sys.exit(not good)
