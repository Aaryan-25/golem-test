import sys,time; sys.path.insert(0, __import__("os").path.dirname(__import__("os").path.abspath(__file__)) + "/../../test")
from pc import PC
p=PC("a.img"); p.wait("golem> ",150)
import os
for c in os.environ.get("CMDS", "info pc;battery;touch;sound").split(";"):
    t=p.cmd(c); print("##",c,"\n",t[-420:].replace("\n\n","\n"))
p.buf=b""; p.send("\x1b"); p.wait("or just type",30); print("Lantern opens"); p.off()
