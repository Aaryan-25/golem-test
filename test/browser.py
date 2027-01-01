# browser.py WORKFOLDER PIECES IMAGE: the word BROWSER, against a pretend GitHub, with a second part on the pendrive. PIECES: the folder that builder/pieces.sh made (with browser in it), IMAGE: the disk it was made from.
# The first time its disk is fetched and its settings are written; the second time nothing is asked for. (This pretend PC has no room maker, so the room itself doesn't come up here: run.sh with SETTINGS does that.)
import os
T = os.path.dirname(os.path.abspath(__file__)); exec(compile(open(T + "/get.py").read().split("def round_")[0].replace('"/ubuntu/"', '"/browser/"').replace('ubuntu.img', 'browser.img'), T + "/get.py", "exec"))
import struct
s = stick.big("c.img", "big.img", 2048); p = start(s); p.cmd("part make", "Type yes: "); p.cmd("yes", t=300); p.off(); p = start(s)
def word(t):
    seen.clear(); t0 = time.time(); x = p.cmd("mantle browser", t=t); print(x.strip(), "\n    asked for:", seen, " %.0f s" % (time.time() - t0), flush=True); return x
x = word(2400); assert "It comes from GitHub, once" in x and "It's whole: 2:\\mantle\\disks\\browser.img" in x and "room maker" in x, x
x = word(200); assert not [n for n in seen if n == "list.txt" or n.isdigit()] and "room maker" in x, x
if os.environ.get("PICTURES"): p.hand("screendump end.ppm")
p.off(); f = open(s, "rb"); f.seek(1024); at = struct.unpack_from("<Q", f.read(16384), 128 + 32)[0] * 512; there(s, at)
os.system("mcopy -n -o -i %s@@1M ::/mantle/rooms/browser.txt browser.txt" % s); t = open("browser.txt").read(); print(t); assert "disk browser.img" in t and "memory 512" in t and "internet yes" in t
print("OK: the word BROWSER")
