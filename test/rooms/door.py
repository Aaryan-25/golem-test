# door.py IMAGE [ADDRESS or NAME ...]: Mantle's door with Golem's real internet underneath: a pretend PC (QEMU) with a pretend tethering phone. No room is needed for "mantle net try".
# (For an address without the real internet:  ip addr add 203.0.113.80/32 dev lo;  python3 -m http.server 80 --bind 203.0.113.80)
import sys, os, shutil, tempfile; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) + "/..")
from pc import PC
d = tempfile.mkdtemp(); shutil.copy(sys.argv[1], d + "/try.img")
p = PC(d + "/try.img", phone=True); p.wait("golem> ", 240)
try:
    for x in sys.argv[2:] or ["203.0.113.80", "192.168.1.1", "10.0.2.2", "example.com"]: print(p.cmd("mantle net try " + x, t=150)[-900:])
    print(p.cmd("mantle net attack 3 50000", t=200)[-500:]); print(p.cmd("mantle net show", t=60)[-2500:])
finally: p.off(); shutil.rmtree(d, ignore_errors=True)
