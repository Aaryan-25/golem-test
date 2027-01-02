# traffic-real.py IMAGE linux.bin FOLDER: a Linux in a room goes to the real internet, and the table of the traffic (golem/traffic.c) is held beside what the pretend PC's cable wrote down. On a computer whose processor can really make rooms; SKIP elsewhere.
# The room fetches a big file from one place and a small one from another: the big one must stand on top, with its name. That's "where does this video come from". FOLDER gets pictures of the page in Eye. "TRAFFIC-REAL 1" = good.
import os, re, struct, sys, time, shutil, subprocess
here = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, here + "/.."); from pc import PC
cpu = open("/proc/cpuinfo").read(); f = "/sys/module/kvm_intel/parameters/nested"; nested = os.path.exists(f) and open(f).read().strip() in ("Y", "1")
if not (" vmx" in cpu and nested and os.access("/dev/kvm", os.W_OK)): print("SKIP: this computer can't make rooms"); sys.exit(0)
img, linux, out = sys.argv[1:4]; os.makedirs(out, exist_ok=True); cable = out + "/cable.pcap"; shutil.copy(img, "traffic.img"); part = "traffic.img@@1M"
def put(name, text): open("put.tmp", "w").write(text); subprocess.check_call(["mcopy", "-o", "-i", part, "put.tmp", "::/" + name])
for d in ("golem", "mantle", "mantle/rooms"): subprocess.run(["mmd", "-D", "s", "-i", part, "::/" + d], stdin=subprocess.DEVNULL, capture_output=True)
subprocess.check_call(["mcopy", "-o", "-i", part, linux, "::/mantle/linux.bin"]); put("golem/auto-off", "off\n"); put("golem/settings.txt", "set traffic 1\n"); put("mantle/rooms/films.txt", "disk linux\nmemory 64\ninternet yes\n")
p = PC("traffic.img", phone=True, base=("-machine", "q35", "-m", "1536", "-vga", "none", "-device", "VGA,xres=1360,yres=768"), stick=("-device", "ide-hd,drive=d,bootindex=0", "-device", "qemu-xhci,id=x"), extra=("-object", "filter-dump,id=f,netdev=n,file=" + cable))
good = 1
def say(ok, x):
    global good; print("  ok  " if ok else "  NO  ", x, flush=True); good &= bool(ok)
def pump(t):
    e = time.time() + t
    while time.time() < e: p.pump(.1)
def shot(name):
    p.hand("screendump %s/x.ppm" % out); time.sleep(1); from PIL import Image; Image.open(out + "/x.ppm").save("%s/%s.png" % (out, name)); os.remove(out + "/x.ppm")
def packets():
    b = open(cable, "rb").read(); i = 24; l = []
    while i + 16 <= len(b): n = struct.unpack("<I", b[i + 8:i + 12])[0]; l.append(b[i + 16:i + 16 + n]); i += 16 + n
    return l
BIG, SMALL = "archive.ubuntu.com", "example.com"
try:
    p.wait("golem> ", 120); p.cmd("net " + SMALL, t=120); p.buf = b""; p.send("mantle start films\r")
    pump(50); shot("linux")        # (the room draws on the screen itself: the serial line hears nothing of it. So: wait, and look at the cable afterwards)
    p.send("wget -O /tmp/a http://%s/ubuntu/dists/noble/Contents-amd64.gz & sleep 12; kill $!; ls -l /tmp\r" % BIG, .05); pump(25)
    p.send("wget -O /tmp/b http://%s/; wget -T 3 -O /tmp/c http://%s:81/; echo SMA''LL\r" % (SMALL, SMALL), .05); pump(20); shot("the-room")
    p.buf = b""; p.hand("sendkey f12"); pump(12); p.wait("golem> ", 60); pump(1)           # (F12 is Esc held down: Lantern comes, and the room waits)
    t = p.cmd("traffic", t=60); pump(1); print(t); rows = []
    for l in t.split("\n"):
        x = re.match(r"\s*(\d+)\s+(\d+)  (.{18})(.{15})(\S.*?)(?:/(\d+))?(  \(.*\))?\s*$", l)
        if x: rows.append((x[3].strip(), x[5], int(x[6] or 0), int(x[1]), int(x[2])))
    m = re.search(r"Left this PC: (\d+) bytes in (\d+) packets\. Came in: (\d+) bytes in (\d+) packets", t.replace("\n", " ").replace("  ", " ")); s = [int(a) for a in m.groups()]
    l = packets(); host = b"\x52\x55"; o = [e for e in l if e[6:8] != host]; n = [e for e in l if e[6:8] == host]; got = n[:s[3]]
    print("  at the cable: %d bytes in %d packets out, %d in %d in, and %d more that nobody has read. Golem says: %s" % (sum(map(len, o)), len(o), sum(map(len, got)), len(got), len(n) - len(got), s))
    say([sum(map(len, o)), len(o), sum(map(len, got)), len(got)] == s and "agree, to the byte" in t, "all that left and all that came in, the room's too: the same as at the cable, to the byte")
    def from_port(port, more): return sum(len(e) for e in got if e[12:14] == b"\x08\x00" and e[23] == 6 and struct.unpack(">H", e[34:36])[0] == port and len(e) > more)
    say(from_port(80, 0) > 500000, "the cable says it too: the room really fetched something big (%d bytes from web servers)" % from_port(80, 0))
    room = [r for r in rows if r[0] == "room films"]; say(room and room[0][1] == BIG and room[0][2] == 80 and room[0][4] > 500000, "the place that the big file came from stands on top, with its name: %s" % (room[:1],))
    say([r for r in room if r[1] == SMALL and r[2] == 80] and [r for r in rows if r[0] == "net" and r[1] == SMALL], "the small one too, once for the room and once for Golem's own net")
    say([r for r in room if r[2] == 81 and r[3] > 0], "and the call at the closed door")
    who = {r[0] for r in rows}; say(who <= {"room films", "net", "mantle", "nobody asked"}, "nobody else is there: %s" % sorted(who))
    p.buf = b""; p.send("eye\r"); pump(8)
    for i in range(4): p.hand("sendkey tab"); pump(1.5)
    shot("traffic"); p.hand("sendkey right"); pump(1); p.hand("sendkey right"); pump(2); shot("traffic-rooms")
except AssertionError as x: say(0, "THE PC STOPPED, or a word never came: " + str(x)[-1500:])
p.off(); os.remove("traffic.img"); os.remove(cable); print("TRAFFIC-REAL %d" % good); sys.exit(not good)
