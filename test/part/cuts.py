# cuts.py FOLDER (from make.py): the power is cut after every single write of part make: does Golem start each time? "again": and does part make finish it afterwards? "torn": a block that was only half written.
import sys, os, time; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); from stick import *
W = os.path.abspath(sys.argv[1]); how = sys.argv[2] if len(sys.argv) > 2 else ""; every = writes(W + "/log"); first = int(open(W + "/first").read()); end = os.path.getsize(W + "/after.img") // 512
EVERY = int(os.environ.get("EVERY", 1))
def boots(img):                                           # Golem's Lantern comes up, and Golem is the newest one, whole
    blank = img + ".blank"; p = start(img, blank=blank)
    try: p.wait("or just type", 90); return p.text()
    finally: p.off(); os.remove(blank)
def kind(s, n): return "head" if s == 1 else "note" if s == 0 else  "list" if FRONT <= s < FRONT + 32 else "?" if s < 2048 else "Golem's files" if s < 133120 else "copy of the list" if s < 133152 else "head of the copy" if s == 133152 else "end" if s >= end - 33 else "new part"
def put(img, s, d): f = open(img, "r+b"); f.seek(s * 512); f.write(d); f.close()
make = []; seen = 0
for s, d in every[first:]:                                # only the writes of part make itself: up to the last new head at the front
    make.append((s, d)); seen += s == 1
    if seen == HEADS: break
print(len(make), "writes:", ", ".join("%s %d" % (k, sum(kind(s, 0) == k for s, d in make)) for k in dict.fromkeys(kind(s, 0) for s, d in make)), flush=True)
cur = W + "/cur.img"; copy(W + "/before.img", cur); bad = 0; t0 = time.time(); go = W + "/go%s.img" % how; count = 0
golem = lambda f: (f.seek(2048 * 512), f.read(131072 * 512))[1]
for i, (s, d) in enumerate(make):
    k = kind(s, 0)
    if how == "torn" and k in ("head", "note"):           # half of the block is old, half is rubbish. (A head like that is mended from the spare one at the end)
        for name, x in (("half rubbish", d[:256] + os.urandom(256)), ("all rubbish", os.urandom(512)), ("first half only", d[:256] + open(cur, "rb").read()[s * 512 + 256:(s + 1) * 512])):
            copy(cur, go); put(go, s, x)
            try: boots(go); r = "starts"
            except AssertionError as e: r = "DOESN'T START"
            print(i + 1, k, name, r, flush=True); count += 1
    put(cur, s, d)
    j = judge(cur, done=False)
    if j: print(i + 1, k, s, j, flush=True); bad += 1
    near = any(kind(x, 0).startswith("head") or x == end - 1 or kind(x, 0) != k for x, _ in make[max(i - 1, 0):i + 2])      # EVERY=8: start only after each 8th write, and after all around a head or a new step
    if (how == "" and (near or i % EVERY == 0)) or (how == "again" and k in ("head", "copy of the list", "head of the copy", "list", "end", "note") and (k in ("head", "head of the copy", "note") or s == end - 1 or i % 11 == 0)):
        copy(cur, go)
        try:
            if how == "": boots(go)
            else:
                p = start(go)
                try: p.wait("golem> "); a = p.cmd("part look"); p.cmd("part make", "e", 60); time.sleep(1); p.pump(1)
                except Exception: p.off(); raise
                try:
                    if "Type yes" in p.text(): p.cmd("yes", "golem> ", 200); b = p.text()
                    else: b = p.text()
                finally: p.off()
                x = judge(go); print(i + 1, k, [l for l in a.split("\n") if "second part" in l], "Done" in b or "already" in b, x or "good", flush=True); bad += bool(x)
            count += 1
        except AssertionError as e: print(i + 1, k, s, "DOESN'T START", str(e)[-300:], flush=True); bad += 1
f = open(cur, "rb"); a = open(W + "/after.img", "rb"); print("the last one is what the pretend PC had:", all(f.read(1 << 20) == a.read(1 << 20) for _ in range(end // 2048)))
print("CUTS", how, "tried", count, "bad", bad, int(time.time() - t0), "s")
