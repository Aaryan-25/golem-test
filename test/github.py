# github.py WORKFOLDER: the real GitHub. Needs GH_TOKEN. Golem fetches golem.efi from the branch "ready", as update does.
# With SEND=1 it also sends a real report (a test Golem sends it to this repo's branch "try").
import sys, os, subprocess, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pc import PC
import own
here = os.path.dirname(os.path.abspath(__file__)); W = sys.argv[1]; os.makedirs(W + "/t", exist_ok=True); os.chdir(W)
s = own.scripts()
i = s.index("enum { VERSION = "); s = s[:i] + "enum { VERSION = 99 };" + s[s.index("\n", i):]
for a, b in [("golem-reports/contents/golem6/", "golem6/contents/test/sent/"), ('\\"golem6 report\\",', '\\"a test report\\",\\"branch\\":\\"try\\",')]: assert a in s; s = s.replace(a, b)
open("t/golem.c", "w").write(s); subprocess.check_call(["sh", here + "/../builder/build.sh", "t/out"], stdout=subprocess.DEVNULL, env=dict(os.environ, CODE="t"))
open("t/token.txt", "w").write(os.environ["GH_TOKEN"]); os.system("mcopy -o -i t/out/golem6.img@@1M t/token.txt ::/token.txt; rm t/token.txt")
p = PC("t/out/golem6.img", phone=True); p.wait("golem> ", 180)
t0 = time.time(); t = p.cmd("update", "Type yes:", 120); print(t); print("%.1f seconds" % (time.time() - t0)); assert "It is whole" in t and "What changed" in t; p.cmd("no")
if os.environ.get("SEND"): t = p.cmd("report sent by Golem, on its own, to the real GitHub", t=120); print(t); assert "report: sent" in t
p.off(); print("OK: the real GitHub, sealed")
