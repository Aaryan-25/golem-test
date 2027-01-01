# sleep.py: the command sleep on a pretend PC (QEMU) with a pretend lamp. It copies the code to /tmp/slp, puts the lamp in place of the graphics chip, builds, and tries:
# by hand, inside a task, all dark, and a lamp that doesn't come back (then the PC must restart, and the next sleep be a light one). Only the lamp, the answers of cpuid and "faster mode is on" are made up.
import os, re, shutil, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)) + "/../.."; W = "/tmp/slp"; D = W + "/code/"; os.makedirs(W, exist_ok=True)
sys.path.insert(0, HERE + "/test"); from pc import PC; import tree
shutil.rmtree(D, ignore_errors=True); shutil.copytree(HERE, D, ignore=shutil.ignore_patterns(".git", "old"))
def r(f,a,b):
    f=next(x for x in tree.MOVED.get(f,[f]) if a in open(D+x,newline='').read()); s=open(D+f,newline='').read(); open(D+f,'w',newline='').write(s.replace(a,b,1))
r('drivers/light.c','u64 light_chip; ','''u64 fake_on; u64 fake_bad;
u64 fake_read(u64 at) { if (at == LIGHT_A) return 0x80000000; if (at == LIGHT_A + 4) return 400; if (at == LIGHT_A + 8) return fake_on; return 0; }
u64 fake_write(u64 n) { show((u8 *)"[lamp "); show_number(n); show((u8 *)"]"); if (fake_bad && fake_on == 0) return 0; fake_on = n; return 1; }
u64 light_chip; ''')
s=open(D+'drivers/screen/light.c').read(); h,t=s.split('u64 light_chip; ',1)
t=t.replace('chip_find(0x8086, 0x5a85)','77').replace('!(chip_card(light_chip, CARD_SWITCHES) & 2) || chip_no','0')
t=re.sub(r'chip_read\(light_chip, 0, ([^()]*)\)',r'fake_read(\1)',t); t=t.replace('chip_write(light_chip, 0, light_at + LIGHT_ON, n)','fake_write(n)').replace('u64 light_look()\n{','u64 light_look()\n{\n    chip_no = 0; if (exists((u8 *)"golem\\\\fake-bad")) fake_bad = 1;')
open(D+'drivers/screen/light.c','w').write(h+'u64 light_chip; '+t)
r('drivers/sleep.c','u64 nap_how; ','u64 fake_first; u64 nap_how; ')
r('drivers/sleep.c','    nap_choose(); if (!orders_start())','    if (!fake_first) { fake_first = 1; fake_on = 300; }\n    nap_choose(); speed_net(); speed_on = 1; if (!orders_start())')
r('drivers/sleep.c','if (timer && watch_)','if (timer + watch_ < 9)')
r('drivers/sleep.c','if (c[8] & 1) depths = get32((u64)c + 12);','if (c[8] & 1) depths = 0x11111020;')
r('drivers/sleep.c','counts = c[8] & 1;','counts = 1;')
subprocess.check_call(["sh", HERE + "/builder/build.sh", W + "/fake"], env=dict(os.environ, CODE=D), stdout=subprocess.DEVNULL)
I="/tmp/slp/b.img"; shutil.copy("/tmp/slp/fake/golem6.img",I)
os.system("mdel -i %s@@1M ::/tasks/*.txt; printf 'sleep test\\r\\nplay sleep<enter>sleep test<enter>info<enter>\\r\\n' > /tmp/slp/task.txt; mcopy -i %s@@1M /tmp/slp/task.txt ::/tasks/2026-12-23_nap.txt; echo off>/tmp/slp/n; mcopy -i %s@@1M /tmp/slp/n ::/golem/auto-off"%(I,I,I))
def night(p,t=30):
    p.buf=b""; p.send("sleep\r"); p.wait("Good night"); time.sleep(6); assert "Slept" not in p.text(); p.send("x")
def show(p,n): time.sleep(1); p.pump(1); print("##",n,p.text()[-1500:].replace("\n\n","\n"),flush=True)
def start(): p=PC(I,extra=("-cpu","max,vendor=GenuineIntel")); p.wait("golem> ",200); print("up",flush=True); return p
p=start()
try:
    p.cmd("sleep look"); show(p,"look"); p.cmd("sleep test"); show(p,"test by hand")
    night(p); p.wait("golem> ",30); show(p,"sleep, light not known to work")
    p.buf=b""; p.send("task\r"); p.wait("Type yes",40); p.send("yes\r"); time.sleep(45)
    for i in range(20): p.pump(.2)
    show(p,"task")
finally: p.off()
os.system("mcopy -o -i %s@@1M /tmp/slp/n ::/golem/light-works"%I)
p=start()
try: night(p); p.wait("golem> ",30); show(p,"all dark")
finally: p.off()
os.system("mcopy -o -i %s@@1M /tmp/slp/n ::/golem/fake-bad"%I)
p=start()
try:
    night(p); p.wait("so the PC restarts",30); show(p,"lamp broken"); p.buf=b""; p.wait("golem> ",200); print("restarted by itself", flush=True); night(p); p.wait("golem> ",30); show(p,"after it")
finally: p.off()
