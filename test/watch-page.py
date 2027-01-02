# watch-page.py IMAGE FOLDER: the page WATCH in Eye, and the command, on a pretend PC that can't make rooms: switched off as it comes, then on, then on a small screen. FOLDER gets the pictures. "WATCH-PAGE 1" = good. (What stands on it after a look: test/rooms/watch-real.py)
import os, shutil, subprocess, sys, time
here = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, here); from pc import PC
img, out = sys.argv[1], os.path.abspath(sys.argv[2]); os.makedirs(out, exist_ok=True); good = 1
def say(ok, x):
    global good; print("  ok  " if ok else "  NO  ", x, flush=True); good &= bool(ok)
def go(name, settings, size, tabs):
    shutil.copy(img, "page.img"); open("put.tmp", "w").write(settings); subprocess.run(["mmd", "-D", "s", "-i", "page.img@@1M", "::/golem"], stdin=subprocess.DEVNULL, capture_output=True)
    subprocess.check_call(["mcopy", "-o", "-i", "page.img@@1M", "put.tmp", "::/golem/settings.txt"]); open("put.tmp", "w").write("off\n"); subprocess.check_call(["mcopy", "-o", "-i", "page.img@@1M", "put.tmp", "::/golem/auto-off"])
    p = PC("page.img", base=("-machine", "q35", "-m", "768", "-vga", "none", "-device", "VGA,xres=%d,yres=%d" % size))
    def pump(t):
        e = time.time() + t
        while time.time() < e: p.pump(.1)
    def shot(n): p.hand("screendump %s/x.ppm" % out); time.sleep(1); from PIL import Image; Image.open(out + "/x.ppm").save("%s/%s-%s.png" % (out, name, n)); b = open(out + "/x.ppm", "rb").read(); os.remove(out + "/x.ppm"); return b
    p.wait("golem> ", 120); t = p.cmd("mantle watch", t=90).replace("\n", ""); pump(1); p.buf = b""; p.send("eye\r"); pump(20 if size[0] > 1000 else 14); first = shot("live")
    for i in range(tabs): p.hand("sendkey tab"); pump(3)
    last = shot("page"); p.hand("sendkey ret"); pump(25); shot("enter"); p.hand("sendkey esc"); pump(5); p.buf = b""; p.send("\r"); alive = "golem> " in p.wait("golem> ", 60); p.off(); os.remove("page.img"); return t, alive
t, alive = go("off", "set lines 4\n", (1360, 768), 4); say("it's off" in t, "as it comes: off, and the command says how to switch it on"); say(alive, "Golem goes on")
t, alive = go("on", "set watch-rooms on\n", (1360, 768), 4); say("No room waits" in t, "on: no room waits, and it says so"); say(alive, "Enter on the page, and Golem goes on")
t, alive = go("both", "set watch-rooms on\nset traffic 1\n", (800, 600), 5); say(alive, "with TRAFFIC beside it, on a small screen")
print("WATCH-PAGE %d" % good); sys.exit(not good)
