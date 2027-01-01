# usb.py IMAGE: drivers/usb/look.c on a pretend PC with two USB controllers. The image is changed, so give it a copy. The pendrive hangs on the first; our own driver may only take the second, and only without storage.
import sys, os, socket, threading, tempfile; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) + "/.."); from pc import PC
T = tempfile.mkdtemp(); s = socket.socket(socket.AF_UNIX); s.bind(T + "/line"); s.listen(9)
def line():                                                # the other end of the serial line: it says everything back, in big letters
    while 1:
        c, _ = s.accept()
        while 1:
            d = c.recv(4096)
            if not d: break
            c.sendall(b"echo:" + d.upper())
threading.Thread(target=line, daemon=True).start()
def go(extra, *cmds):
    p = PC(sys.argv[1], extra=extra)
    try: p.wait("golem> ", 170); return [p.cmd(c, t=100) for c in cmds]
    finally: p.off()
two = ("-device", "qemu-xhci,id=y")
a, b, c, d = go(two + ("-device", "usb-tablet,bus=y.0", "-chardev", "socket,id=c,path=" + T + "/line", "-device", "usb-serial,chardev=c,bus=y.0"), "usb", "usb own say hello pipe", "usb", "list golem")
for t in (a, c): assert t.count("it is running") == 2 and "46f4:0001  at its port 1" in t and "0627:0001  at its port 5" in t, t
assert "Golem's own pendrive hangs on it" in b and "QEMU USB Tablet" in b and "sent 10 of 10" in b and "echo:HELLO PIPE" in b and "has it back" in b, b
assert "tools.c" in d and "usb-trying" not in d, d
open(T + "/disk", "wb").truncate(8 << 20)
t, = go(two + ("-drive", "if=none,id=e,format=raw,file=" + T + "/disk", "-device", "usb-storage,drive=e,bus=y.0"), "usb own"); assert "there is storage on it" in t and "isn't started" in t and "runs it now" not in t, t
t, = go((), "usb own"); assert "Golem's own pendrive hangs on it" in t and "isn't started" in t and "runs it now" not in t, t
print("usb: fine")
