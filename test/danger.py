# danger.py: danger mode's own pendrive, started on a pretend PC (which can't make rooms itself: that's test/rooms/danger.sh). Does it start, wipe, and refuse when something of his is plugged in?
import os, sys, subprocess, shutil, time
here = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, here); from pc import PC
W = os.environ.get("AT", "/tmp/danger-test"); shutil.rmtree(W, ignore_errors=True); os.makedirs(W); os.chdir(W)
sh = lambda c: subprocess.run(c, shell=True, check=True, capture_output=True).stdout
sh("bash %s/../builder/build.sh %s/out" % (here, W)); bad = 0
def pen(name, folder=None, files={}):                    # a pendrive as Windows would make it: FAT32, one part
    sh("truncate -s 64M p; mkfs.fat -F 32 -s 1 p; truncate -s 66M %s; printf 'label: gpt\nstart=2048, size=131072, type=EBD0A0A2-B9E5-4433-87C0-68B6B72699C7\n' | sfdisk -q %s" % (name, name))
    if folder: sh("MTOOLS_SKIP_CHECK=1 mcopy -s -i p %s/* ::/" % folder)
    for n, t in files.items():
        for d in [n[:i] for i in range(len(n)) if n[i] == "/"]: subprocess.run("mmd -i p ::/" + d, shell=True, capture_output=True)
        open("f", "wb").write(t); sh("mcopy -o -i p f ::/" + n)
    sh("dd if=p of=%s bs=1M seek=1 conv=notrunc; rm p" % name)
second = ("-drive", "if=none,id=e,format=raw,file=second.img", "-device", "usb-storage,drive=e,bus=x.0")
def ok(what, yes):
    global bad; print(("  ok    " if yes else "  NO    ") + what, flush=True); bad += not yes
# (without the processor's room maker, also where the computer has one: the lines below want to hear "this PC can't". Otherwise the room really starts, and the test waits for ever)
def start(extra=()): p = PC("d.img", extra=("-cpu", "max,vmx=off", *extra)); p.wait("danger> ", 200); return p, p.text()
NO, CLEAN = "NO ROOM STARTS", "Nothing of yours is on any disk"
pen("d.img", "out/danger"); p, t = start()
ok("it starts, says what it is, and wipes the memory", "DANGER MODE" in t and "Wiping the memory" in t and " MB." in t and int(t.split("Wiping the memory ... ")[1].split(" ")[0]) > 200)
ok("its own fingerprint is right, and nothing of yours is there", CLEAN in t and NO not in t and "ISN'T AS IT WAS BUILT" not in t)
t = p.cmd("new test linux", "danger> "); ok("a new room", "Made: mantle\\rooms\\test.txt" in t); t = p.cmd("rooms", "danger> "); ok("it's in the list", "1  test" in t)
t = p.cmd("1", "danger> "); ok("this pretend PC can't make rooms, and it says so and goes on", "danger> " in t and len(t) > 30); print("        " + " / ".join(x for x in t.split("\n") if x.strip())[:300])
t = p.cmd("help", "danger> "); ok("help", "switchoff" in "".join(t.split()))      # (a long line goes on below, in the middle of a word)
for w in ("walls", "net test", "browser", "linux", "update", "go", "throw", "99", "start nobody", "x" * 200): t = p.cmd(w, "danger> ")
ok("words it doesn't know, or that make no sense now: it goes on", "danger> " in t)
p.buf = b""; p.send("off\r"); end = time.time() + 90
while p.p.poll() is None and time.time() < end:
    try: p.pump(.3)
    except (AssertionError, OSError): break
time.sleep(1); ok("off: it wipes, and the PC is off", p.p.poll() is not None and "Switching off" in p.text()); p.off()
pen("d.img", "out/danger", {"mantle/rooms/v.txt": b"disk linux\r\nvirus room yes\r\n", "mantle/trying": b"trying mantle walls\n"}); p, t = start()
ok("it says that the PC stopped the last time", "stopped in the middle of: trying mantle walls" in t); t = p.cmd("start v", "danger> "); ok("the virus room is locked", "is locked, here too" in t); p.off()
for n in ("token.txt", "golem/token-wifi.txt", "needle/newest.efi"):
    pen("d.img", "out/danger", {n: b"x", "mantle/rooms/r.txt": b"disk linux\r\n"}); p, t = start(); u = p.cmd("start r", "danger> "); p.off()
    ok("on its own pendrive: %s: refused, at the start and before a room" % n, NO in t and NO in u and "on this pendrive" in t and CLEAN not in t)
pen("d.img", "out/danger", {"golem/wifi-last.txt": b"x"}); p, t = start(); p.off()
ok("golem/wifi-last.txt may be there: no name and no password is in it", CLEAN in t and NO not in t)
pen("d.img", "out/danger", {"mantle/rooms/r.txt": b"disk linux\r\n"})
pen("second.img", None, {"token.txt": b"x"}); p, t = start(second); u = p.cmd("start r", "danger> "); p.off(); ok("on another pendrive: token.txt: refused", NO in t and NO in u and "another disk" in t)
shutil.copy("out/golem6.img", "second.img"); p, t = start(second); u = p.cmd("start r", "danger> "); p.off(); ok("everyday Golem's pendrive is plugged in too: refused", NO in t and NO in u)
pen("second.img", None, {"letters.txt": b"x"}); p, t = start(second); ok("another disk with nothing of his: fine, and it says there's one", CLEAN in t and "Other disks in this PC: 1" in t and NO not in t); p.off()
shutil.copy("out/golem6.img", "second.img"); p, t = start(); p.hand("drive_add 0 if=none,id=e,format=raw,file=%s/second.img" % W); p.hand("device_add usb-storage,drive=e,id=late,bus=x.0"); time.sleep(8); u = p.cmd("start r", "danger> ", 120); ok("Golem's pendrive plugged in later, while danger mode runs: refused before a room", CLEAN in t and NO in u)
p.hand("device_del late"); time.sleep(8); u = p.cmd("start r", "danger> ", 120); ok("pulled out again: rooms may start again", NO not in u); p.off()
f = bytearray(open("out/danger/EFI/BOOT/BOOTX64.EFI", "rb").read()); f[-200] ^= 1; shutil.copytree("out/danger", "hurt"); open("hurt/EFI/BOOT/BOOTX64.EFI", "wb").write(f)
pen("d.img", "hurt", {"mantle/rooms/r.txt": b"disk linux\r\n"}); p, t = start(); u = p.cmd("start r", "danger> "); p.off(); ok("one bit of the program is wrong: no room starts", "ISN'T AS IT WAS BUILT" in t and "damaged: no room" in u)
print("DANGER", int(not bad)); sys.exit(bad > 0)           # (a NO makes the test fail: before, it only said DANGER 0, and nobody noticed)
