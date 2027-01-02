# real-each.py IMAGE linux.bin NAME: Golem on a pretend PC whose processor can really make rooms (KVM on an Intel computer). Each line in a PC of its own.
import sys, os, subprocess, time, shutil, re
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) + "/.."); from pc import PC
cpu = open("/proc/cpuinfo").read(); f = "/sys/module/kvm_intel/parameters/nested"; nested = open(f).read().strip() if os.path.exists(f) else "no"
print("computer:", [l for l in cpu.split("\n") if "model name" in l][0].split(":")[1].strip(), "| rooms:", " vmx" in cpu, nested, flush=True)
if " vmx" not in cpu or nested not in ("Y", "1") or not os.access("/dev/kvm", os.W_OK): print("SKIP: this computer can't"); sys.exit(0)
img, lin, who = sys.argv[1:4]; shutil.copy(img, "first.img"); subprocess.check_call("mcopy -o -i first.img@@1M %s ::/mantle/linux.bin" % lin, shell=True); bad = 0
def done(t): return re.search(r"golem>\s*$", t) is not None
for line, limit in (("mantle linux test", 100), ("mantle lie", 60), ("mantle attack tries", 400), ("mantle attack 9143 400", 100), ("mantle attack bios 9143 100", 100), ("mantle attack saves 9143 60", 100), ("mantle attack settings 5 300", 100), ("mantle attack big 5 400", 150), ("mantle attack wipe", 100), ("mantle attack token", 100), ("mantle attack all", 1200), ("mantle measure", 300)):
    shutil.copy("first.img", "real.img"); p = PC("real.img", base=("-machine", "q35", "-m", "1536"), stick=("-device", "ide-hd,drive=d,bootindex=0")); again = 0
    try:
        p.wait("golem> ", 120); p.cmd("auto off"); p.pump(1); p.buf = b""; t = time.time(); p.send(line + "\r"); e = time.time() + limit
        while time.time() < e:
            p.pump(.5); x = p.text()
            if "BdsDxe: starting" in x: again = 1; break
            if time.time() > t + 2 and len(x) > len(line) + 20 and done(x): break
    except AssertionError as a: print("STOPPED", str(a)[-300:])
    took = time.time() - t; x = p.text(); ls = [l.rstrip() for l in x.split("\n") if l.strip()]
    if again:
        try: p.wait("golem> ", 120)
        except AssertionError: pass
        ls = [l.rstrip() for l in p.text().split("\n") if l.strip()]
    no = [l for l in ls if re.search(r"  NO  |SEEN| NO$|refused [1-9]", l)]
    print("%s %-30s %4.0f s  %s" % (who, line, took, "THE PC RESTARTED" if again else "no end" if not done(x) else "NO: %d" % len(no) if no else "good"), flush=True)
    if again or no or not done(x) or "measure" in line: print("\n".join("      " + l[:200] for l in (ls[-120:] if again or not done(x) or "a" in line or "measure" in line else no[:25])), flush=True)
    p.off()
