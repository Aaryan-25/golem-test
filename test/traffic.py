# traffic.py: what really left a pretend PC, written down by the pretend PC's own cable (QEMU, filter-dump), against what Golem's command traffic says: the same bytes, for every single place?
#   python3 test/traffic.py [SITE ...]      It builds a Golem of its own, with two commands more: "quietly" calls a place and tells the ears nothing; "sneak" hands a packet to the driver behind the counter's back, and THAT MUST BE FOUND.
import sys, os, re, struct, shutil, subprocess, tempfile, time
here = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, here); top = os.path.abspath(here + "/..")
from pc import PC
W = tempfile.mkdtemp(); code = W + "/code"; cable = W + "/cable.pcap"
shutil.copytree(top, code, ignore=shutil.ignore_patterns(".git", "notes", "old", "out"))
def put(p, a, b):
    t = open(code + "/" + p).read(); assert t.count(a) == 1, (p, a); open(code + "/" + p, "w").write(t.replace(a, b))
put("golem/commands/run.c", '    else if (same(word, (u8 *)"traffic")) traffic();\n', '''    else if (same(word, (u8 *)"traffic")) traffic();
    else if (same(word, (u8 *)"quietly")) { ear_hush++; go_online(0); connect(0x01020304, 4444); ear_hush--; show_line((u8 *)"done quietly"); }
    else if (same(word, (u8 *)"sneak")) { u8 st[8]; u8 n[8]; put64((u64)n, 104); fill(out, 0, 110); put32((u64)out, 1); put32((u64)out + 4, 104); put32((u64)out + 8, 36); put32((u64)out + 12, 60); copy(out + 44, gateway_card, 6); copy(out + 50, our_card, 6); put_big16(out + 56, 0x88b5); ask(data, 8, data, pipe_out, (u64)out, (u64)n, 500, (u64)st); show_line((u8 *)"sneaked"); }
''')
r = subprocess.run(["bash", code + "/builder/build.sh", W + "/out"], capture_output=True, text=True); assert r.returncode == 0, r.stdout[-2000:] + r.stderr[-2000:]
img = W + "/out/golem6.img"
def onto(name, text):
    open(W + "/f", "w").write(text); subprocess.run(["mcopy", "-o", "-i", img + "@@1M", W + "/f", "::/" + name], check=True)
if os.environ.get("OFF") != "1": onto("golem/settings.txt", "set traffic 1\n")
onto("golem/auto-off", "off\n")          # (so nothing is sent between two questions)
p = PC(img, phone=True, extra=("-object", "filter-dump,id=f,netdev=n,file=" + cable, "-d", "guest_errors", "-D", W + "/qemu.log"))
def packets():
    b = open(cable, "rb").read(); i = 24; l = []
    while i + 16 <= len(b):
        n, full = struct.unpack("<II", b[i + 8:i + 16]); assert n == full; l.append(b[i + 16:i + 16 + n]); i += 16 + n
    return l
def place(e, out):                      # which place on the internet, by our own reading of the packet
    if e[12:14] != b"\x08\x00": return ("-", 0, struct.unpack(">H", e[12:14])[0])
    h = (e[14] & 15) * 4; k = e[23]; ip = ".".join(map(str, e[30:34] if out else e[26:30])); port = 0
    if k in (6, 17): port = struct.unpack(">H", e[14 + h + (2 if out else 0):][:2])[0]
    if k == 17 and port == 67: ip = "everybody"
    return (ip, port, k)
def look():
    time.sleep(2); t = p.cmd("traffic", t=120); m = re.search(r"Left this PC: (\d+) bytes in (\d+) packets\. Came in: (\d+) bytes in (\d+) packets\. (\d+) rows", t.replace("\n", " ").replace("  ", " ")); assert m, t
    rows = {}
    for l in t.split("\n"):
        x = re.match(r"\s*(\d+)\s+(\d+)  (.{18})(.{15})(\S.*?)(?:/(\d+))?(  \(.*\))?\s*$", l)
        if x: rows[(x[3].strip(), x[5], int(x[6] or 0))] = (int(x[1]), int(x[2]), (x[7] or "").strip())
    return t, [int(a) for a in m.groups()], rows
def same(t, sums, rows, tell=True):     # the same as at the cable? What came in may lie there unread: then it must be exactly what came first
    l = packets(); host = bytes.fromhex("5255"); o = [e for e in l if e[6:8] != host]; n = [e for e in l if e[6:8] == host]
    got = n[:sums[3]]; late = len(n) - len(got); a = (sum(map(len, o)), len(o), sum(map(len, got)), len(got))
    if tell: print("  at the cable: %d bytes in %d packets out, %d in %d in (%d more lie there unread). Golem says: %d in %d, %d in %d" % (a + (late,) + tuple(sums[:4])))
    return list(a) == sums[:4] and "agree, to the byte" in t, o, got
good = 1
def say(ok, x):
    global good; print("  ok  " if ok else "  NO  ", x, flush=True); good &= bool(ok)
p.wait("golem> ", 240)
if os.environ.get("OFF") == "1":
    p.cmd("net example.com", t=180); t = p.cmd("traffic"); say("it isn't counted" in t, "off: nothing is counted"); p.off(); sys.exit(not good)
sites = sys.argv[1:] or ["example.com", "github.com", "www.debian.org"]
works = []
for s in sites:
    t = p.cmd("net " + s, t=180); works.append("The internet works." in t); print("  net %s: %s" % (s, "it works" if works[-1] else t.strip().split("\n")[-2][:100]))
t, sums, rows = look(); print(t); ok, o, got = same(t, sums, rows); say(ok, "all that left, and all that came in, is what the cable had, to the byte")
# and each place by itself: the numbers of the address, from our own reading; the names, from Golem
by = {}
for e in o: k = place(e, True); by.setdefault(k, [0, 0])[0] += len(e)
for e in got:
    k = place(e, False); k = k if k in by else ("-", 0, k[2]) if ("-", 0, k[2]) in by else k; by.setdefault(k, [0, 0])[1] += len(e)
say(sorted(map(tuple, by.values())) == sorted((a, b) for a, b, _ in rows.values()), "each of the %d places by itself too" % len(by))
if os.environ.get("NET") != "no":
    say(all(works), "the real internet answered")
    for s in sites: say(any(r[1] == s and r[2] == 80 and v[1] > 200 for r, v in rows.items()), "%s stands there with its name, and with what it sent" % s)
p.cmd("quietly", t=120); t, sums, rows = look(); ok = same(t, sums, rows)[0]; r = rows.get(("quietly", "1.2.3.4", 4444)); print("  ", r)
say(ok and r and r[0] > 0 and r[2] in ("(no answer)", "(it said: go away)"), "a script that tells the ears nothing stands there, with its call that led nowhere")
e = p.cmd("show eye/record.txt"); say("1.2.3.4" not in e and "quietly connected" not in e, "(and the ears really heard nothing of it)")
p.cmd("sneak"); t, sums, rows = look(); say(not same(t, sums, rows)[0], "a packet behind the counter's back: this test finds it")
p.off(); shutil.rmtree(W, ignore_errors=True); print("TRAFFIC-PC %d" % good); sys.exit(not good)
