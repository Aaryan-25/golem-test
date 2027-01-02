# sound-real.py IMAGE ubuntu-sound.img OUT.wav [sound-linux.bin]: the whole way of a sound, on a pretend PC whose processor can really make rooms (an Intel computer with KVM): a Linux in a room (or the small program of "mantle sound test") -> the room's sound card -> Mantle -> Golem -> the PC's own sound chip (Intel HD Audio, pretended by QEMU) -> a file. The file is compared with what the room put in.
# The rented computers are slow (there a room runs inside a room), so the sound can have holes of silence. But no number may be lost, doubled, wrong, or in the wrong place. Numbers that are zero can't be told from silence, so those aren't counted.
# ubuntu-sound.img: ONLYDISK=1 sound.sh makes it. sound-linux.bin: sound-linux.sh makes it: our own small Linux with the driver. If it's given, the Ubuntu only counts as a try: on rented computers, where a room runs inside a room, it's often too slow for its own clock. "SOUND-REAL 1" = good. SKIP where the computer can't make rooms.
import os, sys, time, shutil, subprocess
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) + "/.."); from pc import PC; import numpy as np
cpu = open("/proc/cpuinfo").read(); f = "/sys/module/kvm_intel/parameters/nested"; nested = os.path.exists(f) and open(f).read().strip() in ("Y", "1")
print("computer:", [l for l in cpu.split("\n") if "model name" in l][0].split(":")[1].strip(), "| rooms:", " vmx" in cpu, nested, flush=True)
if not (" vmx" in cpu and nested and os.access("/dev/kvm", os.W_OK)): print("SKIP: this computer can't make rooms"); sys.exit(0)
img, disk, wav = sys.argv[1:4]; shutil.copy(img, "sound.img"); part = "sound.img@@1M"; wav = os.path.abspath(wav)
def put(name, text): open("put.tmp", "w").write(text); subprocess.check_call(["mcopy", "-o", "-i", part, "put.tmp", "::/" + name])
for d in ("golem", "mantle", "mantle/disks", "mantle/rooms"): subprocess.run(["mmd", "-D", "s", "-i", part, "::/" + d], stdin=subprocess.DEVNULL, capture_output=True)
put("golem/loud", "100"); put("golem/auto-off", "off"); put("mantle/rooms/player.txt", "disk player.img\nmemory 256\nreal sound yes\n"); put("mantle/rooms/silent.txt", "disk player.img\nmemory 256\nsound yes\n");
# (On these rented computers a room runs inside a room, and each stop takes long. An Ubuntu that measures the processor's clock itself never gets through that, with an older Mantle neither: 2 January 2027. So it's told how quick it is, as our small Linux always is: mantle/making/linux.c, linux_words. And it's quiet: each new line on its screen is painted, and that's slow there too)
open("khz.c", "w").write("#include <stdio.h>\n#include <time.h>\n#include <x86intrin.h>\nint main(){struct timespec a,b;clock_gettime(CLOCK_MONOTONIC,&a);unsigned long long t=__rdtsc();do clock_gettime(CLOCK_MONOTONIC,&b);while(b.tv_sec-a.tv_sec+(b.tv_nsec-a.tv_nsec)/1e9<1);printf(\"%.0f\",(__rdtsc()-t)/((b.tv_sec-a.tv_sec)*1e3+(b.tv_nsec-a.tv_nsec)/1e6));}")
subprocess.check_call(["gcc", "khz.c", "-o", "khz"]); khz = subprocess.check_output(["./khz"], text=True); shutil.copy(disk, "player.img"); disk = "player.img"; print("so many thousand ticks a second:", khz)
open("g.tmp", "w").write("set timeout=0\nmenuentry Ubuntu { linux /vmlinuz console=ttyS0 quiet tsc_early_khz=%s tsc=reliable %s\n initrd /initrd\n}\n" % (khz, os.environ.get("WORDS", ""))); subprocess.check_call(["mcopy", "-o", "-i", disk + "@@1M", "g.tmp", "::/boot/grub/grub.cfg"]); subprocess.check_call(["mcopy", "-o", "-i", part, disk, "::/mantle/disks/player.img"])
def row(n): i = np.arange(n, dtype=np.int64); return ((i * 40503) ^ ((i >> 7) * 30011) ^ (i >> 3)) & 0xffff
def heard(name):                                         # the file as numbers
    b = open(name, "rb").read(); r = int.from_bytes(b[24:28], "little"); b = b[44:]; return r, np.frombuffer(b[:len(b) // 4 * 4], "<i2")
def tones(a, r):                                         # which pitch, in each twentieth of a second (0 = silence)
    n = r // 20; out = []
    for i in range(0, len(a) // 2 - n, n):
        s = a[0::2][i:i + n].astype(float); out.append(int(np.abs(np.fft.rfft(s * np.hanning(n), 8 * n)).argmax() * r / n / 8 + .5) if np.abs(s).max() > 300 else 0)
    return out
def near(t, pitch): return sum(abs(x - pitch) < 8 for x in t)
def pc(name): return PC("sound.img", base=("-machine", "q35", "-m", "1536"), stick=("-device", "ide-hd,drive=d,bootindex=0"), extra=("-audiodev", "wav,id=a,path=" + name + ",out.frequency=48000,out.fixed-settings=on", "-device", "ich9-intel-hda", "-device", "hda-output,audiodev=a,use-timer=off"))
def end(p):
    try: p.hand("quit")
    except (OSError, AssertionError): pass
    time.sleep(1); p.off()
bad = 0
def want(ok, t):
    global bad; print(("  ok  " if ok else "  NO  ") + t, flush=True); bad += not ok
# 1. the self-test, as he would type it
p = pc(wav + ".1"); p.wait("golem> ", 120); p.pump(1); t = p.cmd("mantle sound test", "without the right", 90); p.pump(1); print("\n".join(l for l in p.text().split("\n") if l.strip())[-1500:]); end(p); r, a = heard(wav + ".1"); t2 = tones(a, r)
want(" NO " not in t and "to the last bit" in t and "Did you hear" in t, "mantle sound test says that all is well"); want(near(t2, 440) >= 8 and near(t2, 554) >= 8 and near(t2, 659) >= 8, "and its three notes came out of the PC's sound chip: %s" % [x for x in t2 if x])
# 2. a whole Linux in a room
def linux(title, name, seconds, counts):
    global bad
    wav2 = wav + "." + name; p = pc(wav2); p.wait("golem> ", 120); p.pump(1); p.buf = b""; p.send("mantle start " + name + "\r"); e = time.time() + seconds; n = 0; said = 0
    try:
        while time.time() < e:
            p.pump(.5)
            if not said and "Use it all the same?" in p.text(): said = 1; p.send("yes\r")
            if time.time() > e - seconds + 15 * (n + 1): n += 1; p.hand("screendump %s/x.ppm" % os.path.dirname(wav)); time.sleep(.5); from PIL import Image; Image.open(os.path.dirname(wav) + "/x.ppm").convert("L").save("%s.%02d.png" % (wav2, n))
        p.hand("sendkey f12"); t = time.time()
        while time.time() < t + 6: p.pump(.5)
    except AssertionError as x: print("THE PC STOPPED", str(x)[-500:]); bad += 1
    end(p); r, a = heard(wav2); w = a.astype("<u2").tobytes(); k = w.find(row(2000).astype("<u2").tobytes()); n = 0
    if k >= 0:
        b = np.frombuffer(w[k:], "<u2").astype(np.int64)[:288000]; same = b == row(288000)[:len(b)]; n = len(b) if same.all() else int(same.argmin())
    t = tones(a, r); print("  %s: the file: %.1f seconds at %d; the loudest %d; pitches: %s" % (title, len(a) / 2 / r, r, np.abs(a.astype(int)).max() if len(a) else 0, {x: t.count(x) for x in set(t) if x and t.count(x) > 4}))
    was = bad; q = a.astype("<i2").astype(np.int64) & 0xffff; z = q[q != 0]; r0 = row(288000); r0 = r0[r0 != 0]; z = z[:len(r0)]; m = z == r0[:len(z)]; m = len(z) if m.all() else int(m.argmin()); f = np.flatnonzero(q); first = f[0] if len(f) else 0; last = f[m - 1] if m else 0; quiet = max(0, int(last - first + 1 - 288000)) / 96
    want(m == len(r0), "%s: the row that it played in the room came out of the PC's sound chip: %d of its %d numbers, in order, to the last bit; %d of 288000 in one piece; silence in between: %.0f thousandths of a second" % (title, m, len(r0), n, quiet)); want(36 <= near(t, 440) <= 44, "%s: and its tone: 440 for two seconds (%d twentieths)" % (title, near(t, 440)))
    if not counts: print("  (this one is only a try)"); bad = was
if len(sys.argv) > 4: subprocess.check_call(["mcopy", "-o", "-i", part, sys.argv[4], "::/mantle/linux.bin"]); put("mantle/rooms/small.txt", "disk linux\nmemory 64\nreal sound yes\n"); linux("our small Linux", "small", 50, 1)
linux("a whole Ubuntu", "player", float(os.environ.get("SECONDS_", 100)), len(sys.argv) < 5)
# 3. the same Linux in a room that may only beep
p = pc(wav + ".3"); p.wait("golem> ", 120); p.pump(1); p.buf = b""; p.send("mantle start silent\r"); e = time.time() + 50
while time.time() < e: p.pump(.5)
end(p); r, a = heard(wav + ".3") if os.path.getsize(wav + ".3") > 44 else (48000, np.zeros(0)); want(not np.any(a), "a room without the right is silent")
os.remove("sound.img"); print("SOUND-REAL %d" % (not bad)); sys.exit(bool(bad))
