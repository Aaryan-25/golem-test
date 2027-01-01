# real-1jan.py IMAGE linux.bin: Golem on a pretend PC whose processor can really make rooms (KVM on an Intel computer). It types the tests that he would type on the Dell.
import sys, os, subprocess, time, shutil
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) + "/.."); from pc import PC
cpu = open("/proc/cpuinfo").read(); name = [l for l in cpu.split("\n") if "model name" in l][0].split(":")[1].strip()
f = "/sys/module/kvm_intel/parameters/nested"; nested = open(f).read().strip() if os.path.exists(f) else "no"
print("computer:", name, "| rooms:", " vmx" in cpu, "| inside rooms:", nested, flush=True)
if " vmx" not in cpu or nested not in ("Y", "1") or not os.access("/dev/kvm", os.W_OK): print("SKIP: this computer can't"); sys.exit(0)
shutil.copy(sys.argv[1], "real.img"); subprocess.check_call("mcopy -o -i real.img@@1M %s ::/mantle/linux.bin" % sys.argv[2], shell=True)
p = PC("real.img", base=("-machine", "q35", "-m", "1536"), stick=("-device", "ide-hd,drive=d,bootindex=0")); p.wait("golem> ", 120); p.cmd("auto off"); bad = 0
for line, good, limit in (("mantle", "The walls hold.", 60), ("mantle room test", "the room was thrown away", 90), ("mantle linux test", "Linux runs in a room", 150), ("mantle lie", "the usual questions don't give us away", 60), ("mantle attack 51000 2000", "Golem didn't notice any of it", 400), ("mantle attack all", "lines with NO: 0", 900)):
    p.buf = b""; t = time.time(); p.send(line + "\r"); e = time.time() + limit
    try:
        while time.time() < e and good not in p.text() and not ("golem> " in p.text()[len(line) + 12:] and time.time() > t + 8): p.pump(.3)
        p.pump(1); p.pump(1)
    except AssertionError: print("THE PC STOPPED")
    ok = good in p.text(); bad += not ok; print(("OK   " if ok else "BAD  ") + line, "%.0f s" % (time.time() - t)); print("\n".join(l.rstrip() for l in p.text().split("\n") if l.strip())[-7000:] if not ok or "all" in line else "", flush=True)
p.off(); print("REAL: " + ("BAD" if bad else "OK")); sys.exit(bad)
