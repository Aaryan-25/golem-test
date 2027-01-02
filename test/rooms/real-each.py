# real-each.py IMAGE linux.bin NAME: Golem on a pretend PC whose processor can really make rooms (KVM on an Intel computer). Each line in a PC of its own.
import sys, os, subprocess, time, shutil, re
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) + "/.."); from pc import PC
cpu = open("/proc/cpuinfo").read(); f = "/sys/module/kvm_intel/parameters/nested"; nested = open(f).read().strip() if os.path.exists(f) else "no"
print("computer:", [l for l in cpu.split("\n") if "model name" in l][0].split(":")[1].strip(), "| rooms:", " vmx" in cpu, nested, flush=True)
if " vmx" not in cpu or nested not in ("Y", "1") or not os.access("/dev/kvm", os.W_OK): print("SKIP: this computer can't"); sys.exit(0)
img, lin, who = sys.argv[1:4]; shutil.copy(img, "first.img"); subprocess.check_call("mcopy -o -i first.img@@1M %s ::/mantle/linux.bin" % lin, shell=True); bad = 0
# LINES="mantle linux test=100|mantle measure=300": these instead of all. A line with a ! in front must restart the PC. NMI=15 with it: so many NMIs (the PC itself calls, and nobody can cover it) while the line runs, from second FROM=6 on.
LINES = [(l.rsplit("=", 1)[0], int(l.rsplit("=", 1)[1])) for l in os.environ.get("LINES", "").split("|") if l]; NMI = int(os.environ.get("NMI", 0)); FROM = float(os.environ.get("FROM", 6))
# PHONE=1: the PC goes to the real internet, through a pretend tethering phone (for "mantle net test").
PHONE = dict(phone=True) if os.environ.get("PHONE") else {}; BUS = ("-device", "qemu-xhci,id=x") if PHONE else ()
def done(t): return re.search(r"golem>\s*$", t) is not None
for line, limit in LINES or (("mantle linux test", 100), ("mantle lie", 60), ("mantle attack tries", 400), ("mantle attack 9143 400", 100), ("mantle attack bios 9143 100", 100), ("mantle attack saves 9143 60", 100), ("mantle attack settings 5 300", 100), ("mantle attack big 5 400", 150), ("mantle attack wipe", 100), ("mantle attack token", 100), ("mantle attack all", 1200), ("mantle measure", 300)):
    must = line[0] == "!"; line = line.lstrip("!"); shutil.copy("first.img", "real.img"); p = PC("real.img", base=("-machine", "q35", "-m", "1536"), stick=(*BUS, "-device", "ide-hd,drive=d,bootindex=0"), **PHONE); again = 0
    try:
        p.wait("golem> ", 120); p.cmd("auto off"); p.pump(1); p.buf = b""; t = time.time(); p.send(line + "\r"); e = time.time() + limit; sent = 0
        while time.time() < e:
            p.pump(.5); x = p.text()
            if NMI and time.time() > t + FROM and sent < NMI: p.hand("nmi"); sent += 1
            if "BdsDxe: starting" in x: again = 1; break
            if time.time() > t + 2 and (len(x) > len(line) + 20 or time.time() > t + 30) and done(x): break
    except AssertionError as a: print("STOPPED", str(a)[-300:])
    took = time.time() - t; x = p.text(); ls = [l.rstrip() for l in x.split("\n") if l.strip()]
    if again:
        try: p.wait("golem> ", 120)
        except AssertionError: pass
        ls = [l.rstrip() for l in p.text().split("\n") if l.strip()]
    no = [l for l in ls if re.search(r"  NO  |SEEN| NO$|refused [1-9]", l)]
    mute = not again and len(ls) < 3; bad |= mute
    # (a command that says nothing has done nothing: on 2 January that counted as "good" for hours)
    print("%s %-30s %4.0f s  %s" % (who, line, took, ("good: the PC restarted, as it must" if must else "THE PC RESTARTED") if again else "IT DIDN'T RESTART" if must else "IT SAID NOTHING" if mute else "no end" if not done(x) else "NO: %d" % len(no) if no else "good"), flush=True)
    if must and not again: bad = 1
    if os.environ.get("SHOW") or "measure" in line or again or no or not done(x): print("\n".join("      " + l[:200] for l in (ls[-200:] if again or not done(x) or "a" in line or "measure" in line else no[:25])), flush=True)
    p.off()
sys.exit(1 if bad else 0)
