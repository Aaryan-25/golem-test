# hum.py FOLDER: Golem's driver as Mantle uses it (sound_hum), on a pretend PC. Nothing sounds: QEMU writes what the loudspeaker would play into a file, and that is measured here.
# QEMU has no rooms, so a test command "humtest" is put into this copy of Golem: it asks at the same door as Mantle does (carry_packets, words 4 and 5). Needs what test/pc.py needs, and numpy.
# SELF=1: with a Golem that its own compiler made.
import sys, os, subprocess, shutil, time, tempfile
R = os.path.abspath(sys.argv[1]); sys.path.insert(0, R + "/test"); from pc import PC; import own; import numpy as np
W = tempfile.mkdtemp(prefix="hum-"); os.chdir(W); os.makedirs("code")
TEST = r'''
u64 hum_ask(u64 what, u64 pitch) { u8 n[64]; put64((u64)n, what); put64((u64)n + 8, pitch); return efi_main(CARRY, (u64)n); }
void hum_say(u64 pitch, u64 ms) { u64 t = ticks(); u64 r = hum_ask(4, pitch); show((u8 *)" "); show_number(pitch); show((u8 *)"="); show_number(r); show((u8 *)" note "); show_number(exists(sound_note())); pause(ms); if (!t) return; }
void hum_test()
{
    hum_say(0, 10); hum_say(440, 1500); hum_say(1000, 700); hum_say(0, 500); hum_say(40, 700); hum_say(39, 300); hum_say(8000, 700); hum_say(8001, 300); hum_say(70000, 100); hum_say(300, 500);
    show((u8 *)"\nend "); show_number(hum_ask(5, 0)); show((u8 *)" awake "); show_number(hum_awake); show((u8 *)" memory "); show_number(sound_memory); show((u8 *)" note "); show_number(exists(sound_note()));
    pause(300); hum_say(600, 500); hum_ask(5, 0); hum_ask(5, 0);
    record = take(RECORD_SIZE + 8); record_length = 0; u64 r = hum_ask(4, 440); u64 a = hum_awake; give(record); record = 0; show((u8 *)"\nin a task "); show_number(r); show_number(a); show_line((u8 *)" HUM OVER");
}
'''
for w in "golem needle lantern eye spider mantle".split():
    s = own.scripts(w)
    if w == "golem":
        a = 'if (same(word, (u8 *)"chip")) chips(rest);'; assert s.count(a) == 1; s = s.replace(a, a + '\n    else if (same(word, (u8 *)"humtest")) hum_test();')
        i = s.index("void run("); s = s[:i] + "void hum_test();\n" + s[i:]; s += TEST
    open("code/%s.c" % w, "w", newline="").write(s)
subprocess.check_call(["sh", R + "/builder/build.sh", "out"], env=dict(os.environ, CODE="code"), stdout=subprocess.DEVNULL)
p = PC("out/golem6.img", extra=("-vga", "none", "-device", "VGA,edid=on,xres=1280,yres=800", "-audiodev", "wav,id=a,path=" + W + "/out.wav", "-device", "ich9-intel-hda", "-device", "hda-output,audiodev=a"))
try:
    p.wait("golem> ", 200); p.cmd("auto off")
    if os.environ.get("SELF"):   # Golem builds itself with its own compiler first
        p.cmd("build golem", "Type restart", 200); p.buf = b""; p.send("restart\r"); p.wait("or just type", 200); time.sleep(4); p.buf = b""; p.send("needle\r"); p.wait("golem> ", 60)
    print(p.cmd("humtest", "HUM OVER", 120)[-900:]); time.sleep(1); print(p.cmd("sound tone 700", "Played through", 60)[-300:])
finally: p.off()
b = open("out.wav", "rb").read(); r = int.from_bytes(b[24:28], "little"); b = b[44:]; a = np.frombuffer(b[:len(b) // 4 * 4], "<i2").reshape(-1, 2).astype(float); n = r // 10
print("rate", r, "seconds", len(a) / r, "ears equal", np.array_equal(a[:, 0], a[:, 1]), "loudest", np.abs(a).max())
for i in range(0, len(a) - n, n):
    s = a[i:i + n, 0]; e = np.abs(s).max(); f = np.abs(np.fft.rfft(s * np.hanning(n))).argmax() * r / n if e > 50 else 0; print("%d/%d" % (f, e), end=" ")
print(); shutil.rmtree(W)
