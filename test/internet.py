# internet.py IMAGE: starts Golem on a pretend PC with a pretend tethering phone, and goes to the real internet.
import sys, os; sys.path.insert(0, os.path.dirname(__file__))
from pc import PC
os.system("cp %s try.img" % sys.argv[1])
p = PC("try.img", phone=True)
p.wait("golem> ", 180)
for site in ["example.com", "github.com", "www.debian.org"]:
    t = p.cmd("net " + site, t=120); print(t)
    assert "The internet works." in t, site
p.off(); print("OK: the real internet works")
