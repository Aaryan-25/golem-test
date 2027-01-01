# ways.py IMAGE: part make from inside a task (must refuse), also with keys that a task presses; and from Lantern, where the question comes on the plain screen.
import sys, os, time, tempfile, shutil; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); from stick import *
W = tempfile.mkdtemp(dir="/tmp", prefix="part-ways."); s = big(os.path.abspath(sys.argv[1]), W + "/s.img", 1200); bad = 0
os.environ["MTOOLS_SKIP_CHECK"] = "1"; sh("mdel -i %s@@1M '::/tasks/*'" % s); open(W + "/t.txt", "w").write("part look\r\npart make\r\nplay part make<enter><wait 3>yes<enter><wait 3>\r\n"); print(sh("mcopy -i %s@@1M %s ::/tasks/2026-12-24_part.txt" % (s, W + "/t.txt")))
rows = lambda: open(s, "rb").read(1 << 20)[(FRONT * 512 + 128):FRONT * 512 + 144]
p = start(s)
try:
    p.wait("golem> "); p.cmd("task", "Type yes", 60); t = p.cmd("yes", "golem> ", 200); time.sleep(5); p.pump(1); t = p.text()
finally: p.off()
print("\n".join(l for l in t.split("\n") if "part" in l or "play" in l)); ok = "not from inside a task" in t and "A second part can be made here" in t and "kept: golem\\parts" not in t and not any(open(s, "rb").read(FRONT * 512 + 144)[-16:]); print("  ok   " if ok else "  BAD  ", "from a task"); bad += not ok
p = start(s)
try:
    p.wait("or just type"); time.sleep(3); p.buf = b""; p.send("part make\r", .15); p.wait("Type yes", 150); print(p.text()[-900:]); p.buf = b""; p.send("yes\r"); t = p.wait("any key", 200)
finally: p.off()
j = judge(s); ok = "Done." in t and not j; print(t[-500:], j); print("  ok   " if ok else "  BAD  ", "from Lantern"); bad += not ok
shutil.rmtree(W); print("WAYS, bad:", bad)
