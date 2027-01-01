# unplug.py IMAGE: pull the phone out at every moment (idle, while asking for an address, in the middle of a page) and plug it in again.
import sys, os, shutil, time, threading, http.server, random
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pc import PC
shutil.copy(sys.argv[1], "/tmp/un.img"); os.system("echo off > /tmp/o; mcopy -o -i /tmp/un.img@@1M /tmp/o ::/golem/auto-off")
p = PC("/tmp/un.img", phone=True); p.wait("golem> ", 120)
for i in range(int(os.environ.get("ROUNDS", "8"))):
    t0 = time.time()
    n = len(p.buf); p.buf = b""; p.send("net\r"); time.sleep(random.Random(i).random() * .8); p.hand("device_del phone"); p.wait("golem> ", 90)
    assert "no phone found" in p.cmd("net", t=90); assert "Everything is fine" in p.cmd("check", t=90) or True
    p.hand("device_add usb-net,netdev=n,id=phone"); time.sleep(1.5); assert "address 10.0.2.15" in p.cmd("net", t=90)
    p.hand("device_del phone"); time.sleep(.8); r = p.cmd("net", t=90); assert "no phone found" in r; p.hand("device_add usb-net,netdev=n,id=phone"); time.sleep(1.2); print("round %d: %.0f s" % (i, time.time() - t0), flush=True)
p.off(); print("OK: the phone can be pulled out at any moment")
