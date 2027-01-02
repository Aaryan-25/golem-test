# ubuntu-real.py OUT NAME=IMAGE:DISK ...: how far does a Linux from this disk come in a room, on a real Intel? Only pictures.
import os, sys, time, shutil, subprocess
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) + "/.."); from pc import PC; from PIL import Image
cpu = open("/proc/cpuinfo").read()
if " vmx" not in cpu: print("SKIP"); sys.exit(0)
print([l for l in cpu.split("\n") if "model name" in l][0]); out = sys.argv[1]; os.makedirs(out, exist_ok=True)
for a in sys.argv[2:]:
    name, x = a.split("="); img, disk = x.split(":"); shutil.copy(img, "u.img"); part = "u.img@@1M"
    for d in ("golem", "mantle", "mantle/disks", "mantle/rooms"): subprocess.run(["mmd", "-D", "s", "-i", part, "::/" + d], stdin=subprocess.DEVNULL, capture_output=True)
    open("t", "w").write("off"); subprocess.check_call(["mcopy", "-o", "-i", part, "t", "::/golem/auto-off"]); open("t", "w").write("disk player.img\nmemory 256\n" + ("real sound yes\n" if "sound" in name else "")); subprocess.check_call(["mcopy", "-o", "-i", part, "t", "::/mantle/rooms/player.txt"]); subprocess.check_call(["mcopy", "-o", "-i", part, disk, "::/mantle/disks/player.img"])
    p = PC("u.img", base=("-machine", "q35", "-m", "1536"), stick=("-device", "ide-hd,drive=d,bootindex=0")); p.wait("golem> ", 120); p.pump(1); p.send("mantle start player\r"); e = time.time() + 40
    while time.time() < e: p.pump(.5)
    p.hand("screendump %s/x.ppm" % os.path.abspath(out)); time.sleep(1); Image.open(out + "/x.ppm").convert("L").save(out + "/" + name + ".png"); print("seen", name, flush=True); p.off()
