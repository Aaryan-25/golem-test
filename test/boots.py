# boots.py IMAGE: many different pretend PCs, several at once. Each must start Golem, write to the pendrive, and (where a
# phone is plugged in) get an address from it.
import sys, os, shutil, tempfile, concurrent.futures as cf, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pc import PC
img = os.path.abspath(sys.argv[1]); W = tempfile.mkdtemp()
def disk(name, mb, how="gpt"):                             # another disk in the PC, with a start-up part like Windows has
    f = W + "/" + name; os.system("truncate -s %dM %s; printf 'label: %s\\nsize=100M, type=U\\nsize=200M\\n' | sfdisk -q %s >/dev/null 2>&1" % (mb, f, how, f))
    os.system("mkfs.fat -F 32 -n SYSTEM --offset 2048 %s 102400 >/dev/null 2>&1; mmd -i %s@@1M ::/EFI ::/EFI/Microsoft ::/EFI/Microsoft/Boot 2>/dev/null" % (f, f)); return f
X = ("-device", "qemu-xhci,id=x", "-device", "usb-storage,drive=d,bus=x.0,bootindex=0")
ONLY = os.environ.get("ONLY", "")
T = {
 "plain, 512 MB": {},
 "like the Dell: 4 GB, 2 cores, SATA disk with Windows' part": dict(base=("-machine", "q35", "-m", "4096", "-smp", "2"), extra=("-drive", "if=none,id=w,format=raw,file=" + disk("sata", 600), "-device", "ide-hd,drive=w"), phone=True),
 "like the Asus: 8 cores, NVMe disk": dict(base=("-machine", "q35", "-m", "6144", "-smp", "8"), extra=("-drive", "if=none,id=w,format=raw,file=" + disk("nvme", 600), "-device", "nvme,serial=1,drive=w"), phone=True),
 "old USB 2 socket": dict(stick=("-device", "usb-ehci,id=x", "-device", "usb-storage,drive=d,bus=x.0,bootindex=0")),
 "pendrive and phone on a USB hub": dict(stick=("-device", "qemu-xhci,id=x", "-device", "usb-hub,bus=x.0,port=1", "-device", "usb-storage,drive=d,bus=x.0,port=1.1,bootindex=0"), phone=None, choose=True, extra=("-device", "usb-net,netdev=n,bus=x.0,port=1.2")),
 "USB keyboard, mouse and tablet": dict(extra=("-device", "usb-kbd", "-device", "usb-mouse", "-device", "usb-tablet"), phone=True),
 "an older kind of PC (i440)": dict(base=("-machine", "pc", "-m", "1024"), phone=True),
 "another graphics chip": dict(extra=("-vga", "virtio")), "a third graphics chip": dict(extra=("-vga", "qxl")), "no screen at all": dict(extra=("-vga", "none")),
 "a 16 GB pendrive (as after Rufus)": dict(big=16384, phone=True), "a 64 GB pendrive (as after Rufus)": dict(big=61000),
 "a second pendrive plugged in": dict(extra=("-drive", "if=none,id=w,format=raw,file=" + disk("other", 400, "dos"), "-device", "usb-storage,drive=w")),
 "phone plugged in after the start": dict(phone=None, late=True), "phone pulled out and plugged in again": dict(phone=None, late=True, again=True),
 "restarted five times": dict(restarts=5, phone=True),
}
T = {k: v for k, v in T.items() if ONLY in k}
def one(name):
    k = dict(T[name]); choose, big, late, again, restarts = k.pop("choose", 0), k.pop("big", 0), k.pop("late", 0), k.pop("again", 0), k.pop("restarts", 0)
    f = "%s/%d.img" % (W, list(T).index(name)); shutil.copy(img, f)
    if big: os.truncate(f, big << 20)
    t0 = time.time(); p = PC(f, **k)
    try:
        # This pretend PC's firmware sometimes starts its own shell first: choose the pendrive by hand, like F12 on a laptop.
        while choose and "golem> " not in p.text():
            if "Shell> " in p.text(): p.send("FS0:\\EFI\\BOOT\\BOOTX64.EFI\r"); break
            p.pump(0.3)
        p.wait("golem> ", 120); t = time.time() - t0; said = ""
        for i in range(restarts): p.buf = b""; p.send("restart\r"); p.wait("golem> ", 120)
        assert "written" not in p.cmd("info pc"); assert "golem.c" in p.cmd("list")
        # With a phone it asks for the token, twice (for the task, and for the report): Enter means "not now".
        online = k.get("phone") is True or (k.get("phone", 0) is None and not late)
        if online: p.cmd("task", "token: "); p.send("\r"); p.wait("Type yes:"); p.cmd("yes", "token: "); p.buf = b""; p.send("\r"); r = p.wait("golem> ")
        else: p.cmd("task", "Type yes:"); r = p.cmd("yes")
        assert "It's on the pendrive: reports" in r, r[-500:]
        phone = k.get("phone", False) is not False
        if late: assert "no phone found" in p.cmd("net"); p.hand("device_add usb-net,netdev=n,id=phone"); time.sleep(3)
        if phone: r = p.cmd("net", t=90); assert "address 10.0.2.15" in r, r[-700:]; said = ", got an address from the phone"
        if again: p.hand("device_del phone"); time.sleep(3); assert "no phone found" in p.cmd("net"); p.hand("device_add usb-net,netdev=n,id=phone"); time.sleep(3); r = p.cmd("net", t=90); assert "address 10.0.2.15" in r, r[-700:]; said += ", twice"
        return "ok    %-62s %4.1f s%s" % (name, t, said)
    except Exception as e: return "WRONG %s: %s" % (name, e)
    finally: p.off(); os.remove(f)
out = []
with cf.ThreadPoolExecutor(int(os.environ.get("AT_ONCE", os.cpu_count()))) as pool:
    for x in cf.as_completed([pool.submit(one, n) for n in T]): out.append(x.result()); print(out[-1], flush=True)
bad = [x for x in out if x.startswith("WRONG")]
if bad: raise SystemExit("%d of %d went wrong" % (len(bad), len(out)))
print("OK: started on %d different pretend PCs" % len(out))
