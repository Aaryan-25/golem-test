# make.py IMAGE OUTFOLDER [MB]: part look, part make on a copy of the image that was made bigger; keeps the log of all writes, and lets Linux' tools judge the result.
import sys, os, time; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); from stick import *
img, W = map(os.path.abspath, sys.argv[1:3]); mb = int(sys.argv[3]) if len(sys.argv) > 3 else 2048; os.makedirs(W, exist_ok=True); s = big(img, W + "/stick.img", mb); t0 = time.time()
p = start(s, W + "/log"); 
try:
    p.wait("golem> "); print("up after", int(time.time() - t0), "s"); print(p.cmd("part look")); copy(s, W + "/before.img"); n = len(writes(W + "/log"))
    p.cmd("part make", "Type yes: "); print(p.cmd("yes", "golem> ", 300)); print("writes before:", n, " in part make:", len(writes(W + "/log")) - n); open(W + "/first", "w").write(str(n)); copy(s, W + "/after.img")
    print("judge:", judge(W + "/after.img") or "good")
    p.cmd("restart"); p.wait("golem> "); print(p.cmd("part look")); print(p.cmd("list 2:\\mantle")); print(p.cmd("part make"))
finally: p.off()
print("judge after the restart:", judge(s) or "good")
