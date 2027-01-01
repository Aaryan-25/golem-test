# real.py IMAGE linux.bin SEED MINUTES: the whole of Golem on a pretend PC whose processor can really make rooms (KVM on an Intel computer that allows rooms inside rooms).
# Real firmware, real pendrive, the real mantle.efi. It types: mantle, mantle room test, mantle linux test, mantle attack SEED. Says SKIP where the computer can't do it.
import sys, os, subprocess, time, shutil
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) + "/.."); from pc import PC
cpu = open("/proc/cpuinfo").read(); name = [l for l in cpu.split("\n") if "model name" in l][0].split(":")[1].strip()
nested = "".join(open(f).read() for f in ("/sys/module/kvm_intel/parameters/nested",) if os.path.exists(f)).strip()
print("computer:", name, "| rooms:", " vmx" in cpu, "| /dev/kvm:", os.path.exists("/dev/kvm"), "| rooms inside rooms:", nested or "no", flush=True)
if " vmx" not in cpu or nested not in ("Y", "1") or not os.access("/dev/kvm", os.W_OK): print("SKIP: this computer can't"); sys.exit(0)
shutil.copy(sys.argv[1], "real.img"); subprocess.check_call("mcopy -o -i real.img@@1M %s ::/mantle/linux.bin" % sys.argv[2], shell=True); seed = int(sys.argv[3]); end = time.time() + 60 * float(sys.argv[4])
if seed // 1000000 % 2:                                   # every second time: the Mantle that Golem's own compiler makes, as "build mantle" does on the laptop
    import own; s = own.scripts("mantle"); open("own.efi", "wb").write(own.efi(own.load(own.scripts("needle"), False), s)); subprocess.check_call("mcopy -o -i real.img@@1M own.efi ::/mantle/newest.efi", shell=True); print("(Mantle built by Golem's own compiler)")
p = PC("real.img", base=("-machine", "q35", "-m", "1536"), stick=("-device", "ide-hd,drive=d,bootindex=0"));      # (as an ordinary disk: on these computers the pretend firmware often misses a pendrive)
p.wait("golem> ", 120); p.cmd("auto off"); bad = 0
rooms = 0
def do(line, good, limit):
    global bad
    p.buf = b""; t = time.time(); p.send(line + "\r"); e = time.time() + limit
    try:
        while time.time() < e and good not in p.text(): p.pump(.3)
    except AssertionError as x: print("THE PC STOPPED")
    ok = good in p.text() and " NO  " not in p.text(); bad += not ok
    print(("OK  " if ok else "BAD ") + line, "%.0f s" % (time.time() - t)); print("\n".join(l.rstrip() for l in p.text().split("\n") if l.strip())[-3000:] if not ok or "linux" in line else "", flush=True)
    try: p.pump(1); p.pump(1)
    except AssertionError: return 0
    return ok
do("mantle", "The walls hold.", 60) and do("mantle room test", "the room was thrown away", 60) and do("mantle linux test", "Linux runs in a room", 100)
while time.time() < end and not (bad and rooms):
    if not do("mantle attack %d 2000" % (seed + rooms), "Golem didn't notice any of it", 400): break
    rooms += 2000
print("REAL ROOMS", rooms)
p.off(); print("REAL: " + ("BAD" if bad else "OK")); sys.exit(bad)
