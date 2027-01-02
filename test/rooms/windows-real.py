# windows-real.py IMAGE CDFOLDER PICTURES MINUTES: the real Windows 10 installs itself in a room, restarts, and goes on, on a pretend PC whose processor can really make rooms (an Intel computer with KVM): the real firmware, the real mantle.efi.
# CDFOLDER: what windows-cd.sh made (the same UEFI=1 for both, if the room shall have a UEFI). MORE="second wall yes": more lines for the room's settings. TELLS=1: IMAGE was built from a copy changed by tells.py, and what that Mantle says goes into PICTURES/tells.txt. PLAIN=1: the same CD on an ordinary QEMU, without Golem: does the CD work at all, and how long does it take?
# Nobody believes the screen: when Windows has switched itself off, its disk is put together from Golem's files and opened with Linux' own NTFS, and what Windows wrote there is read: FIRST START, STARTED AGAIN, ALL WRITTEN. (An expired trial switches the PC off after an hour. So "it went off" alone proves nothing.)
# "WINDOWS 1" = all three. It ends with SKIP where the computer can't make rooms. A picture each minute lies in PICTURES. Needs root (loop, mount) and about 30 GB.
import os, re, shutil, subprocess, sys, time
here = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, here + "/.."); from pc import PC; from PIL import Image
cpu = open("/proc/cpuinfo").read(); f = "/sys/module/kvm_intel/parameters/nested"; nested = os.path.exists(f) and open(f).read().strip() in ("Y", "1"); plain = os.environ.get("PLAIN"); uefi = os.environ.get("UEFI")
print("computer:", [l for l in cpu.split("\n") if "model name" in l][0].split(":")[1].strip(), flush=True)
if not plain and not (" vmx" in cpu and nested and os.access("/dev/kvm", os.W_OK)): print("SKIP: this computer can't make rooms"); sys.exit(0)
img, cd, out, minutes = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2]), os.path.abspath(sys.argv[3]), float(sys.argv[4]); os.makedirs(out, exist_ok=True); W = cd + "/work"; os.makedirs(W, exist_ok=True); GB = 24
def sh(line): return subprocess.run(line, shell=True, capture_output=True, text=True)
def must(line): r = sh(line); assert not r.returncode, line + "\n" + r.stdout + r.stderr; return r.stdout
def end(good, why=""): print(why); print("WINDOWS %d" % good, flush=True); sys.exit(not good)
def read_disk(disk):                                     # what the installed Windows wrote: read by somebody else's NTFS
    os.makedirs(W + "/c", exist_ok=True); loop = must("losetup -rPf --show " + disk).strip(); sh("udevadm settle"); print(sh("fdisk -l " + loop).stdout[-900:]); good = {}
    try:
        for p in ("p1", "p2", "p3"):
            if not os.path.exists(loop + p): print("     no part", p); continue
            r = sh("ntfs-3g -o ro,noatime %s%s %s/c" % (loop, p, W))
            if r.returncode: print("     part", p, "isn't a readable NTFS:", r.stderr.strip()[:300]); continue
            print("     part", p, "has:", sorted(os.listdir(W + "/c"))[:40])
            for n in ("log.txt", "pc.txt"):
                q = W + "/c/golem/" + n
                if os.path.exists(q): b = open(q, "rb").read(); good[n] = (b.decode("utf-16", "replace") if b[:2] == b"\xff\xfe" else b.replace(b"\0", b"").decode("latin1")); print("---- %s\n%s" % (n, re.sub(r"[\r\n]+", "\n", good[n])[:9000]))
            sh("umount %s/c" % W)
    finally: sh("losetup -d " + loop)
    t = good.get("log.txt", ""); miss = [w for w in ("FIRST START", "STARTED AGAIN", "ALL WRITTEN") if w not in t]; return miss
if plain:
    must("qemu-img create -f raw %s/plain.img %dG" % (W, GB)); must("cat %s/win10.iso $(ls %s/win10.iso.* | sort) > %s/plain.iso" % (cd, cd, W))
    from pc import F
    extra = ["-drive", "if=pflash,format=raw,readonly=on,file=%sOVMF_CODE_4M.fd" % F] if uefi else []
    m = W + "/m"; q = subprocess.Popen(["qemu-system-x86_64", "-enable-kvm", "-cpu", "host,-vmx,-hypervisor", "-smp", "1", "-m", "2048", "-machine", "pc", "-vga", "std", "-net", "none", "-display", "none", "-monitor", "unix:" + m + ",server,nowait", "-drive", "if=ide,index=0,format=raw,cache=unsafe,file=%s/plain.img" % W, "-drive", "if=ide,index=2,media=cdrom,file=%s/plain.iso" % W, "-boot", "dc", *extra])
    class P:                                             # (as much of pc.py as this needs)
        d = W
        def hand(s, o): return PC.hand(s, o)
        def pump(s, t): time.sleep(t); assert q.poll() is None, "the PC is off"
        def text(s): return ""
    p = P(); time.sleep(3)
else:
    big = W + "/big.img"; M = W + "/pen"; os.makedirs(M, exist_ok=True); sh("umount " + M); must("rm -f %s; truncate -s 40G %s" % (big, big)); must('printf "label: gpt\\nstart=2048, type=EBD0A0A2-B9E5-4433-87C0-68B6B72699C7, name=GOLEM6\\n" | sfdisk -q ' + big)
    loop = must("losetup -Pf --show " + big).strip(); must("mkfs.fat -F 32 -n GOLEM6 %sp1" % loop); must("mount %sp1 %s" % (loop, M)); must("mcopy -s -n -i %s@@1M '::/*' %s/" % (img, M)); shutil.rmtree(M + "/tasks", ignore_errors=True)
    for d in ("mantle/disks", "mantle/rooms", "golem"): os.makedirs(M + "/" + d, exist_ok=True)
    shutil.copy(here + "/../../mantle/uefi/ovmf.fd", M + "/mantle/ovmf.fd"); open(M + "/golem/auto-off", "w").write("off")
    for n in sorted(os.listdir(cd)):
        if n.startswith("win10.iso"): shutil.move(cd + "/" + n, M + "/mantle/disks/" + n)
    open(M + "/mantle/rooms/win.txt", "w").write("disk win10.img win10.iso\r\nmemory 2048\r\nnew disk %d\r\ndisk stays yes\r\nbig picture yes\r\nnewer network card yes\r\n%s%s" % (GB, "uefi yes\r\n" if uefi else "", "".join(l.strip() + "\r\n" for l in os.environ.get("MORE", "").split("|") if l)))
    must("umount %s; losetup -d %s" % (M, loop))
    p = PC(big, base=("-machine", "q35", "-m", "5000", "-vga", "none", "-device", "VGA,xres=1360,yres=768", *(["-debugcon", "file:%s/tells.txt" % out] if os.environ.get("TELLS") else [])), stick=("-device", "ide-hd,drive=d,bootindex=0")); p.wait("golem> ", 200); p.cmd("auto off"); p.buf = b""; p.send("mantle start win\r")
t0 = time.time(); shots = 0; last = b""; same = 0; why = "the time is over"; over = 0
def pump(t):
    e = time.time() + t
    while time.time() < e: p.pump(.5)
try:
    if uefi:
        for i in range(60): p.hand("sendkey spc"); pump(1)      # ("press any key to start from the CD")
    while time.time() < t0 + minutes * 60:
        pump(58); p.hand("screendump %s/x.ppm" % W); time.sleep(1); i = Image.open(W + "/x.ppm").convert("RGB"); now = i.resize((170, 96)).tobytes()
        moved = sum(abs(a - b) > 24 for a, b in zip(now, last)) if last else 99999
        if moved > 20 or shots < 30: i.save("%s/%03d.png" % (out, (time.time() - t0) / 60))
        last = now; shots += 1; same = 0 if moved > 20 else same + 1
        if not plain and p.buf and "golem>" in p.text()[-300:]: why = "the room is over"; over = 1; break
        if shots % 10 == 0: print("   %3d minutes, the picture is the same for %d" % ((time.time() - t0) / 60, same), flush=True)
        if same >= int(os.environ.get("STILL", 90)): why = "nothing moved for %d minutes" % same; break
except AssertionError as e: why = str(e)[-600:]; over = plain is not None
print("after %.0f minutes:" % ((time.time() - t0) / 60), why, flush=True)
if plain: q.kill(); q.wait(); miss = read_disk(W + "/plain.img"); end(not miss, "missing: %s" % miss)
if not over:
    try: p.hand("sendkey f12"); pump(60); print(p.text()[-2500:]); p.buf = b""; p.send("\x1b"); pump(5); p.send("mantle room throw\r"); pump(40 if os.environ.get("TELLS") else 600)
    except (AssertionError, OSError) as e: print("afterwards:", str(e)[-500:])
pump(20) if over else 0; print("---- what Golem says at the end\n" + p.text()[-3000:]); p.off()
loop = must("losetup -Pf --show " + W + "/big.img").strip(); must("mount -o ro %sp1 %s" % (loop, M)); print(sh("ls -l %s/mantle/disks %s/mantle/saves %s/mantle" % (M, M, M)).stdout)
d = M + "/mantle/disks/win10.img"; must("truncate -s %dG %s/win.img" % (GB, W))
for i in range(32):
    n = d + (".%d" % (i + 1) if i else "")
    if os.path.exists(n): must("dd if=%s of=%s/win.img bs=1M seek=%d conv=notrunc,sparse status=none" % (n, W, i * 2048))
must("umount %s; losetup -d %s" % (M, loop)); os.remove(W + "/big.img"); miss = read_disk(W + "/win.img"); end(not miss and over, "missing: %s" % miss)
