# pc.py: a pretend PC (QEMU) for trying Golem without a laptop. Only used on the building computer.
import subprocess, time, re, os, select, shutil, tempfile, socket, atexit
F = "/usr/share/OVMF/"
class PC:
    # stick: how the pendrive is plugged in. extra: more hardware. base: the PC itself.
    def __init__(s, img, extra=(), base=("-machine", "q35", "-m", "512"), stick=("-device", "qemu-xhci,id=x", "-device", "usb-storage,drive=d,bus=x.0,bootindex=0"), phone=False):
        s.d = tempfile.mkdtemp(); shutil.copy(F + "OVMF_VARS_4M.fd", s.d + "/vars")
        net = ["-netdev", "user,id=n"] if phone is not False else ["-net", "none"]
        if phone is True: net += ["-device", "usb-net,netdev=n,id=phone"]
        s.p = subprocess.Popen(["qemu-system-x86_64", "-cpu", "max", *(["-enable-kvm"] if os.access("/dev/kvm", os.W_OK) else []), "-nographic", "-monitor", "unix:" + s.d + "/m,server,nowait", "-serial", "stdio", *base,
            "-drive", "if=pflash,format=raw,readonly=on,file=" + F + "OVMF_CODE_4M.fd", "-drive", "if=pflash,format=raw,file=" + s.d + "/vars",
            "-drive", "if=none,id=d,format=raw,cache=" + os.environ.get("CACHE", "unsafe") + ",file=" + img, *stick, *net, *extra, *os.environ.get("EXTRA", "").split()], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        atexit.register(s.p.kill); s.buf = b""               # (a test that fails must not leave its PC running: eleven of them once made every other test too slow)
    def hand(s, order):                                   # plug something in or out while it runs
        m = socket.socket(socket.AF_UNIX); m.connect(s.d + "/m"); time.sleep(.3); m.recv(9999); m.sendall(order.encode() + b"\n"); time.sleep(.5); r = m.recv(9999); m.close(); return r
    def pump(s, t):
        if select.select([s.p.stdout], [], [], t)[0]:
            b = os.read(s.p.stdout.fileno(), 65536); s.buf += b
            if not b: raise AssertionError("the pretend PC stopped: " + s.text()[-600:])
    def text(s): return re.sub(r"\x1b\[[0-9;?=]*[a-zA-Z]", "", s.buf.decode("latin1")).replace("\r", "")
    def wait(s, w, t=90):
        e = time.time() + t; typed = 0
        while time.time() < e:
            if w in s.text(): return s.text()
            if w == "golem> " and time.time() > typed + 8 and "or just type" in s.text():   # Golem opens in Lantern (since 20): go on to Needle, where you type
                s.buf = s.buf.replace(b"or just type", b"(Lantern)"); time.sleep(1); s.send("needle\r"); typed = time.time()
            s.pump(0.3)
        raise AssertionError("MISSING: " + w + "\n" + s.text()[-1500:])
    def send(s, x, slow=0.03):
        for c in x: s.p.stdin.write(c.encode()); s.p.stdin.flush(); time.sleep(slow)
    def cmd(s, x, w="golem> ", t=90): s.buf = b""; s.send(x + "\r"); return s.wait(w, t)
    def off(s): s.p.kill(); s.p.wait(); shutil.rmtree(s.d, ignore_errors=True)
