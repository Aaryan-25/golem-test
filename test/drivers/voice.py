# voice.py FOLDER: Golem's ring for a room's sound card (drivers/sound/stream.c), on a pretend PC. Nothing sounds: QEMU writes what the loudspeaker would play into a file, and here it's compared with what went in, bit by bit.
# QEMU has no rooms, so a test command "voicetest" is put into this copy of Golem: it asks at the same door as Mantle does (carry_packets, words 4, 5, 7 and 8). Needs what test/pc.py needs, and numpy. SELF=1: with a Golem that its own compiler made.
import sys, os, subprocess, shutil, time, tempfile
R = os.path.abspath(sys.argv[1]); sys.path.insert(0, R + "/test"); from pc import PC; import own; import numpy as np
W = tempfile.mkdtemp(prefix="voice-"); os.chdir(W); os.makedirs("code")
# the numbers: a row that never repeats within two seconds (like noise), so that one missing or doubled moment is seen
TEST = r'''
u8 vt_box[2048]; u64 vt_low, vt_high, vt_no, vt_long;
u64 vt_ask(u64 what, u64 a, u64 b) { u8 n[64]; put64((u64)n, what); put64((u64)n + 8, a); put64((u64)n + 16, b); return efi_main(CARRY, (u64)n); }
u64 vt_number(u64 i) { return (i * 40503 ^ (i >> 7) * 30011 ^ i >> 3) & 0xffff; }
// so many moments, as Mantle gives them: what is due by the clock, a little slower or quicker by what waits. "stall": once in the middle nobody comes for so many thousandths of a second
void vt_play(u64 many, u64 stall)
{
    u64 i = 0; u64 t = ticks(); u64 each = ticks_ms_ * 1000 / 48000; u64 had = 0; vt_low = 99999; vt_high = 0;
    while (i < many) {
        u64 due = 0; if (ticks() > t) due = (ticks() - t) / each; if (due > 1920) { t = ticks() - 1920 * each; due = 1920; } if (due < 64) { ask(boot, 248, 500, 0, 0, 0, 0, 0); continue; }
        if (due > 512) due = 512; if (due > many - i) due = many - i; u64 use = due; if (had > 2900) use = due + 3; if (had < 1400 && had) use = due - 3; t = t + use * each;
        for (u64 k = 0; k < due; k++) { put16((u64)vt_box + k * 4, vt_number(i * 2)); put16((u64)vt_box + k * 4 + 2, vt_number(i * 2 + 1)); i++; }
        u64 a = ticks(); u64 r = vt_ask(7, (u64)vt_box, due * 4); a = ticks() - a; if (a > vt_long) vt_long = a; if (!r) { vt_no++; r = 1; } had = r - 1;
        if (i > 9600) { if (had < vt_low) vt_low = had; if (had > vt_high) vt_high = had; }
        if (stall && i > many / 2) { pause(stall); stall = 0; }
    }
    for (u64 k = 0; k < 60; k++) { pause(5); if (vt_ask(7, (u64)vt_box, 0) < 2) k = 99; }
}
void vt_say(u8 *t) { show(t); show((u8 *)" runs "); show_number(voice_runs); show((u8 *)" no "); show_number(vt_no); show((u8 *)" waiting "); show_number(vt_low); show((u8 *)" to "); show_number(vt_high); show((u8 *)" longest "); show_number(vt_long * 1000 / ticks_ms_); show((u8 *)"\n"); }
void voice_test()
{
    u64 t0 = ticks(); pause(200); ticks_ms_ = (ticks() - t0) / 200; write_file(loud_note(), (u8 *)"100", 3);
    show((u8 *)"\nbefore "); show_number(vt_ask(7, (u64)vt_box, 64)); t0 = ticks(); u64 r = vt_ask(8, 0, 0); show((u8 *)" open "); show_number(r); show((u8 *)" in "); show_number((ticks() - t0) / ticks_ms_); show((u8 *)" ms, note "); show_number(exists(sound_note())); show((u8 *)"\n");
    show((u8 *)"too much "); show_number(vt_ask(7, (u64)vt_box, 2052)); show((u8 *)" crooked "); show_number(vt_ask(7, (u64)vt_box, 6)); show((u8 *)"\n");
    vt_play(144000, 0); vt_say((u8 *)"three seconds"); pause(300); vt_play(48000, 0); vt_say((u8 *)"one more"); pause(300); vt_play(48000, 300); vt_say((u8 *)"with a hole"); pause(300);
    show((u8 *)"hum "); show_number(vt_ask(4, 440, 0)); pause(700); vt_play(24000, 0); vt_say((u8 *)"over the hum"); show_number(vt_ask(5, 0, 0)); show((u8 *)" awake "); show_number(hum_awake); show((u8 *)" memory "); show_number(sound_memory);
    record = take(RECORD_SIZE + 8); record_length = 0; r = vt_ask(8, 0, 0); u64 r2 = vt_ask(7, (u64)vt_box, 64); give(record); record = 0; show((u8 *)"\nin a task "); show_number(r); show_number(r2);
    write_file(sound_off_note(), (u8 *)"off", 3); show((u8 *)" switched off "); show_number(vt_ask(8, 0, 0)); delete(sound_off_note()); show_line((u8 *)" VOICE OVER");
}
'''
for w in "golem needle lantern eye spider mantle".split():
    s = own.scripts(w)
    if w == "golem":
        a = 'if (same(word, (u8 *)"chip")) chips(rest);'; assert s.count(a) == 1; s = s.replace(a, a + '\n    else if (same(word, (u8 *)"voicetest")) voice_test();')
        i = s.index("void run("); s = s[:i] + "void voice_test();\n" + s[i:]; s += "u64 ticks_ms_;\n" + TEST
    open("code/%s.c" % w, "w", newline="").write(s)
subprocess.check_call(["sh", R + "/builder/build.sh", "out"], env=dict(os.environ, CODE="code"), stdout=subprocess.DEVNULL)
p = PC("out/golem6.img", extra=("-vga", "none", "-device", "VGA,edid=on,xres=1280,yres=800", "-audiodev", "wav,id=a,path=" + W + "/out.wav,out.frequency=48000,out.fixed-settings=on", "-device", os.environ.get("CHIP", "ich9-intel-hda"), "-device", "hda-output,audiodev=a,use-timer=off"))
try:
    p.wait("golem> ", 200); p.cmd("auto off")
    if os.environ.get("SELF"): p.cmd("build golem", "Type restart", 200); p.buf = b""; p.send("restart\r"); p.wait("or just type", 200); time.sleep(4); p.buf = b""; p.send("needle\r"); p.wait("golem> ", 60)
    print(p.cmd("voicetest", "VOICE OVER", 200)[-1200:]); time.sleep(1)
    try: p.hand("quit")                                     # (QEMU only writes the end of the file when it may close it itself)
    except (OSError, AssertionError): pass
    time.sleep(1)
finally: p.off()
b = open("out.wav", "rb").read(); r = int.from_bytes(b[24:28], "little"); b = b[44:]; a = np.frombuffer(b[:len(b) // 4 * 4], "<u2").astype(np.int64); print("rate", r, "seconds", len(a) / 2 / r)
def row(n): i = np.arange(n, dtype=np.int64); return ((i * 40503) ^ ((i >> 7) * 30011) ^ (i >> 3)) & 0xffff
at = 0; good = r == 48000; whole = a.tobytes()
def find(x, start):
    k = whole.find(x.tobytes(), start * 8)
    while k >= 0 and k % 8: k = whole.find(x.tobytes(), k + 1)
    return k // 8 if k >= 0 else -1
for name, n in (("three seconds", 288000), ("one more", 96000)):
    k = find(row(n), at); good &= k >= 0; print("  %s  %s: every number is there, in one row, unchanged%s" % ("ok" if k >= 0 else "NO", name, " (%.2f s into the file)" % (k / 96000) if k >= 0 else "")); at = max(at, k + n) if k >= 0 else at
x = row(96000); k = find(x[:48000], at); rest = find(x[49200:], k + 48000) if k >= 0 else -1; ok = k >= 0 and rest >= 0; good &= ok
if ok: gap = a[k + 49200:rest]; quiet = np.count_nonzero(gap); ok = quiet < 2000; good &= ok
print("  %s  nobody came for 300 thousandths of a second: silence, and nothing old was played again" % ("ok" if ok else "NO")); at = rest if ok else at
k = find(row(48000), at); good &= k >= 0; print("  %s  after the old loudspeaker's tone: whole again" % ("ok" if k >= 0 else "NO"))
if os.environ.get("KEEP"): shutil.copy("out.wav", os.environ["KEEP"])
shutil.rmtree(W); print("VOICE %d" % good); sys.exit(not good)
