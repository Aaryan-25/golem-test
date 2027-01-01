import sys,os,subprocess,shutil,time
R="/home/claude/golem6"; sys.path.insert(0,R+"/test"); from pc import PC; import own
os.makedirs("code",exist_ok=True)
FAKE=len(sys.argv)>1
for w in "golem needle lantern eye spider mantle".split():
    s=own.scripts(w)
    if w=="golem" and FAKE:   # the pretend graphics card's own memory plays the part of the chip's places
        s=s.replace("LIGHT_A = 0xc8250, LIGHT_B = 0xc8350","LIGHT_A = 0x800250, LIGHT_B = 0x800350").replace("LIGHT_PIN = 0x48400","LIGHT_PIN = 0x800400").replace("chip_find(0x8086, 0x5a85)","chip_find(0x1234, 0x1111)")
        s=s.replace('else if (same(word, (u8 *)"chip")) chips(rest);','else if (same(word, (u8 *)"chip")) chips(rest);\n    else if (same(word, (u8 *)"fake")) { u64 c = chip_find(0x1234, 0x1111); u64 a = LIGHT_A; if (*rest == \'b\') a = LIGHT_B; u64 on = 0x80000000; if (rest[1] == \'0\') on = 0; chip_write(c, 0, a, on); chip_write(c, 0, a + 4, 400); chip_write(c, 0, a + 8, 300); show_line((u8 *)"faked"); }')
    open("code/%s.c"%w,"w",newline="").write(s)
subprocess.check_call(["sh",R+"/builder/build.sh","out"],env=dict(os.environ,CODE="code"),stdout=subprocess.DEVNULL)
shutil.copy("out/golem6.img","q.img")
p=PC("q.img",extra=("-vga","none","-device","VGA,edid=on,xres=1280,yres=800")); p.wait("golem> ",150)
def go(c,w="golem> ",t=60):
    time.sleep(.6); r=p.cmd(c,w,t); time.sleep(.5); print(">>",c,"\n",r[-1500:],flush=True); return r
go("auto off")
if not FAKE:
    for c in ["chip","chip 1234:1111","chip 12zz","chip 8086:5a85","chip 1234:11111","light"]: go(c)
    go("build golem","Type restart",90); p.buf=b""; p.send("restart\r"); p.wait("golem> ",150); go("info pc"); go("chip 1234:1111"); go("light")
else:
    for c in ["light","fake a","light","fake b","light","fake a0","light"]: go(c)
    if len(sys.argv)>2: exec(open(sys.argv[2]).read())
p.off()
