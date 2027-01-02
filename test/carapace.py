# carapace.py: task, report and update against a pretend GitHub (really encrypted), then against an impostor.
import ctypes, sys, os, ssl, json, base64, threading, datetime, http.server, subprocess, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pc import PC
import own
from cryptography import x509
from cryptography.x509.oid import NameOID
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import ec
here = os.path.dirname(os.path.abspath(__file__)); W = sys.argv[1]; os.makedirs(W, exist_ok=True); os.chdir(W)
def key(c): return ec.generate_private_key(c)
def cert(k, name, by, by_name, h, ca, names=None):
    n = lambda x: x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, x)]); now = datetime.datetime.now(datetime.timezone.utc); d = datetime.timedelta(days=30)
    b = x509.CertificateBuilder().subject_name(n(name)).issuer_name(n(by_name)).public_key(k.public_key()).serial_number(5).not_valid_before(now - d).not_valid_after(now + d).add_extension(x509.BasicConstraints(ca, None), True)
    if names: b = b.add_extension(x509.SubjectAlternativeName([x509.DNSName(x) for x in names]), False)
    return b.sign(by, h).public_bytes(serialization.Encoding.PEM)
def files(root):
    i, l = key(ec.SECP256R1()), key(ec.SECP256R1())
    open("chain.pem", "wb").write(cert(l, "L", i, "I", hashes.SHA256(), False, ["*.github.com"]) + cert(i, "I", root, "R", hashes.SHA384(), True))
    open("key.pem", "wb").write(l.private_bytes(serialization.Encoding.PEM, serialization.PrivateFormat.PKCS8, serialization.NoEncryption()))
root = key(ec.SECP384R1()); files(root)
def build(name, version, hang=0):
    os.makedirs(name, exist_ok=True); s = own.scripts()
    i = s.index("    if (i == 2) return"); hexed = root.public_key().public_bytes(serialization.Encoding.X962, serialization.PublicFormat.UncompressedPoint)[1:].hex()
    s = s[:i] + '    if (i == 2) return (u8 *)"%s";\n' % hexed + s[s.index("\n", i) + 1:]
    a = "u64 find(u8 *name)\n{\n"; assert a in s; s = s.replace(a, a + "    if (length(name)) return 0x0a000202;\n")
    i = s.index("enum { VERSION = "); s = s[:i] + "enum { VERSION = %d };" % version + s[s.index("\n", i):]
    s = s.replace("idle_first = 10000; u64 idle_again = 20000", "idle_first = 4000; u64 idle_again = 6000").replace('"look-first", 10, 5', '"look-first", 4, 4').replace('"look-again", 20, 10', '"look-again", 6, 6'); assert "= 6000" in s and "20, 10, 600" not in s      # don't wait a minute in a test
    if hang: s = s.replace("    self = handle; system_table = table; boot = get64(table + 96); runtime = get64(table + 88);", "    self = handle; system_table = table; boot = get64(table + 96); runtime = get64(table + 88); ask(boot, 256, 20, 0x10000, 0, 0, 0, 0); while (table) { }"); assert "while (table) { }" in s
    open(name + "/golem.c", "w").write(s); open(name + "/lantern.c", "w").write(own.scripts("lantern")); open(name + "/eye.c", "w").write(own.scripts("eye")); open(name + "/spider.c", "w").write(own.scripts("spider")); open(name + "/mantle.c", "w").write(own.scripts("mantle")); open(name + "/needle.c", "w").write(own.scripts("needle").replace("enum { VERSION = ", "enum { VERSION = %d" % version)); subprocess.check_call(["sh", here + "/../builder/build.sh", name + "/out"], stdout=subprocess.DEVNULL, env=dict(os.environ, CODE=name))
    if os.environ.get("BY") == "golem":                   # the same, but made by Golem's own compiler
        open(name + "/out/golem.efi", "wb").write(own.efi(compiler, s)); assert not os.system("mcopy -o -i %s/out/golem6.img@@1M %s/out/golem.efi ::/EFI/BOOT/BOOTX64.EFI" % (name, name))
if os.environ.get("BY") == "golem": compiler = own.load(own.scripts("needle"), False)
build("one", 70); build("two", 71); build("three", 72); build("four", 73, 1); now = {"efi": "two", "needle": "one", "lantern": "one", "eye": "one", "spider": "one", "mantle": "one"}; extra = {}
seen = []; reports = {}; mode = {"chunk": 0}
class H(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    def out(s, c, b, chunk=False):
        s.send_response(c)
        if chunk:
            s.send_header("Transfer-Encoding", "chunked"); s.end_headers()
            for i in range(0, len(b), 700): s.wfile.write(b"%x\r\n" % len(b[i:i + 700]) + b[i:i + 700] + b"\r\n")
            s.wfile.write(b"0\r\n\r\n")
        else: s.send_header("Content-Length", str(len(b))); s.end_headers(); s.wfile.write(b)
        s.close_connection = True
    def do_GET(s):
        seen.append(("GET", s.path, s.headers["Authorization"]))
        if s.headers["Authorization"] != "Bearer github_pat_RIGHT1": return s.out(401, b"{}")
        r = "/repos/Aaryan-25/golem-reports/contents/golem6/tasks"
        if s.path == r: return s.out(200, json.dumps([{"name": "b_second.txt", "size": 1}, {"name": "a_first.txt"}, {"name": "../bad.txt"}] + [{"name": x} for x in extra], indent=2).encode(), True)
        if s.path.startswith(r + "/") and s.path[len(r) + 1:] in extra: return s.out(200, extra[s.path[len(r) + 1:]])
        efi = lambda who: open(now["efi" if who == "golem" else who] + "/out/" + who + ".efi", "rb").read()
        if s.path == "/repos/Aaryan-25/golem6/contents/fingerprint.txt?ref=ready": return s.out(200, b"".join(b"%016x\n" % int.from_bytes(efi(w)[-8:], "little") for w in ("golem", "needle", "lantern", "eye", "spider", "mantle")) + open(now["efi"] + "/out/guides.txt", "rb").read()[-17:])
        if s.path == "/repos/Aaryan-25/golem6/contents/guides.txt?ref=ready": return s.out(200, open(now["efi"] + "/out/guides.txt", "rb").read())
        if s.path == "/repos/Aaryan-25/golem6/contents/needle.efi?ref=ready": return s.out(200, efi("needle"))
        if s.path == "/repos/Aaryan-25/golem6/contents/lantern.efi?ref=ready": return s.out(200, efi("lantern"))
        if s.path == "/repos/Aaryan-25/golem6/contents/eye.efi?ref=ready": return s.out(200, efi("eye"))
        if s.path == "/repos/Aaryan-25/golem6/contents/spider.efi?ref=ready": return s.out(200, efi("spider"))
        if s.path == "/repos/Aaryan-25/golem6/contents/mantle.efi?ref=ready": return s.out(200, efi("mantle"))
        if s.path == r + "/a_first.txt": return s.out(200, b"# look around\r\ninfo\r\nshow token.txt\r\nshow golem/screen.c\r\n")
        if s.path == r + "/b_second.txt": return s.out(200, b"list\n")
        if s.path == "/repos/Aaryan-25/golem6/contents/golem.efi?ref=ready": return s.out(200, open(now["efi"] + "/out/golem.efi", "rb").read())
        if s.path == "/repos/Aaryan-25/golem6/contents/changes.txt?ref=ready": return s.out(200, b"* a pretend change\n", True)
        s.out(404, b"{}")
    def do_PUT(s):
        seen.append(("PUT", s.path, s.headers["Authorization"])); d = json.loads(s.rfile.read(int(s.headers["Content-Length"]))); reports[s.path] = base64.b64decode(d["content"]); s.out(201, b'{"content":{}}')
    def log_message(s, *a): pass
def serve():
    v = http.server.ThreadingHTTPServer(("0.0.0.0", 443), H); c = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER); c.load_cert_chain("chain.pem", "key.pem"); c.keylog_filename = "secrets.log"; v.socket = c.wrap_socket(v.socket, server_side=True)
    v.handle_error = lambda *a: None; threading.Thread(target=v.serve_forever, daemon=True).start(); return v
v = serve(); os.system("cp one/out/golem6.img c.img; mdel -i c.img@@1M ::/tasks/*; echo off > off; mcopy -i c.img@@1M off ::/golem/auto-off")

if os.environ.get("FAST"):                               # only: what is fetched, and does it get in? (half a minute)
    now["efi"] = "one"; now["needle"] = "two"; extra["c_play.txt"] = b"play lantern<enter><wait 3><photo><down><wait 1>\ninfo\n"; os.system("printf github_pat_RIGHT1 > t; mcopy -o -i c.img@@1M t ::/token.txt; mdel -i c.img@@1M ::/golem/auto-off")
    p = PC("c.img", phone=True)
    if os.environ.get("FILM"):                           # does the sand go on while Golem works? Pictures of it, one after another
        p.wait("or just type", 120); e = time.time() + 4
        while time.time() < e: p.pump(.2)
        p.send("update\r")
        for n in range(24): p.hand("screendump /tmp/shots/film%02d.ppm" % n); p.pump(.1)
        raise SystemExit
    p.wait("a new Needle", 180); e = time.time() + 10
    while time.time() < e: p.pump(.3)
    p.buf = b""; p.send("\x1b"); p.wait("or just type", 60); time.sleep(3); p.wait("golem> ", 60);          # (a key wakes the idle screen; Needle says that it opened when you go there)
    e = time.time() + 500
    while not any(b"a new needle" in v for v in reports.values()): p.pump(.2); assert time.time() < e, p.text()[-800:]
    assert "> show token" not in p.text() and "folder  EFI" not in p.text(), "it left Lantern"; assert sum(b"play: sent" in v for v in reports.values()) == 1; print("three tasks and an update came by themselves, and it stayed in Lantern")
    asked = [x[1].split("/")[-1] for x in seen]; assert not any(x.startswith("golem.efi") for x in asked) and asked.count("needle.efi?ref=ready") == 1 and "restarting" not in p.text(), asked; print("only Needle was new: only Needle was fetched, no restart, and it said that it opened")
    p.buf = b""; now["efi"] = "two"; now["needle"] = "three"; p.wait("a new Golem", 120); p.wait("updated. checking", 120); e = time.time() + 60
    while not any(b"check, version 71" in v for v in reports.values()): p.pump(.2); assert time.time() < e, p.text()[-800:]
    print([v for v in reports.values() if b"check, version 71" in v][0].decode()[:520]); p.off(); print("OK: both were new: both fetched, restarted, and reported"); raise SystemExit
# left: the whole memory of the pretend PC, looked through from outside: does the token lie there, or the keys of a connection to GitHub? (The server here writes its secrets down. So we know what to look for, also pieces of eight bytes.)
def left(p):
    import hmac, hashlib, struct
    if os.path.exists("mem.bin"): os.remove("mem.bin")
    p.hand("pmemsave 0 0x20000000 mem.bin"); e = time.time() + 120
    while (not os.path.exists("mem.bin") or os.path.getsize("mem.bin") < 0x20000000) and time.time() < e: p.pump(.3)
    time.sleep(2); m = open("mem.bin", "rb").read(); assert len(m) == 0x20000000, len(m); os.remove("mem.bin"); found = {}
    more = lambda k, w, n: hmac.new(k, struct.pack(">HB", n, 6 + len(w)) + b"tls13 " + w + b"\0\1", hashlib.sha256).digest()[:n]
    for l in open("secrets.log"):
        w = l.split()
        if len(w) == 3 and w[0].startswith("CLIENT"):
            k = bytes.fromhex(w[2])
            for name, x in ((w[0], k), ("its key", more(k, b"key", 32)), ("its number", more(k, b"iv", 12))):
                for i in range(0, len(x) - 7, 8):
                    if x[i:i + 8] in m: found[name] = found.get(name, 0) + 1
    return m.count(b"github_pat_RIGHT1"), found
def again(p, line):                                      # type it, and wait for the answer itself. (Lantern may have come back meanwhile, as it does after some minutes without a key: then it's typed into Lantern's box, and no "golem> " follows)
    for i in range(4):
        try: t = p.cmd(line, "because a room was open", 25); print("(%s: answered %s)" % (line, "in Lantern" if "or just type" in t or "Tab: fill" in t else "where you type")); return t
        except AssertionError as a:
            print("(no answer to %s yet; the screen: %s)" % (line, re.sub(r"\s+", " ", str(a))[-260:]))
            if i == 3: raise
def must(t, *w):
    for x in w: assert x in t, "MISSING: " + x + "\n" + t[-1500:]
if os.environ.get("STICK"):                              # only: Golem on a pendrive of its own (test/stick.py makes one: WORK is its folder), with the token locked. (3 minutes)
    import hashlib, struct
    own.pack; S = os.environ["WORK"]; stick, disk = "stick.img", "disk.img"; os.system("cp %s/stick-new.img %s; cp %s/disk-new.img %s" % (S, stick, S, disk))
    f = own.clang(own.memory(own.scripts())); B = ctypes.create_string_buffer; word, salt, secret = b"three plain words", bytes(range(32)), b"github_pat_RIGHT1"
    k = hashlib.pbkdf2_hmac("sha256", hashlib.sha256(word).digest(), salt, 2000); box = B(secret, 100); f("scramble", box, len(secret), B(k, 32), B(salt, 32)); seal = B(16); f("seal", seal, B(k, 32), B(salt, 32), B(b"GOLEMLK1"), box, len(secret))
    open("t", "wb").write(b"GOLEMLK1" + struct.pack("<Q", 2000) + salt + seal.raw + box.raw[:len(secret)])
    os.system("mcopy -o -i %s@@1M t ::/golem/token-locked.bin; mcopy -o -i %s@@1M one/out/golem.efi ::/golem/newest.efi; mcopy -o -i %s@@1M one/out/golem.efi ::/EFI/BOOT/BOOTX64.EFI; mcopy -o -i %s@@1M one/golem.c ::/golem.c; echo 'delete notes.txt' > t; mcopy -o -i %s@@1M t ::/tasks/0_planted.txt" % (stick, stick, stick, stick, disk))
    for n in ("needle", "lantern", "eye", "spider", "mantle"): os.system("mcopy -o -i %s@@1M one/out/%s.efi ::/%s/newest.efi" % (stick, n, n))
    inside = ("-drive", "if=none,id=inside,format=raw,cache=unsafe,file=" + disk, "-device", "ich9-ahci,id=sata", "-device", "ide-hd,drive=inside,bus=sata.0"); now["efi"] = "one"
    p = PC(stick, phone=True, extra=inside); p.wait("golem> ", 240); e = time.time() + 45
    while time.time() < e: p.pump(.3)
    assert not seen, seen; print("by itself it asks GitHub for nothing"); p.buf = b""; p.send("\r"); p.wait("golem> ", 60)
    p.cmd("task", "Password for GitHub", 60); p.buf = b""; p.send("three plain words\r"); t = p.wait("Type yes:", 60); assert "a_first" in t and "planted" not in t, t; t = p.cmd("yes", "report: sent", 120); p.wait("golem> "); print("the password opens it, and a task that somebody left on the PC's disk never runs")
    must(p.cmd("task", "Type yes:"), "b_second.txt"); must(p.cmd("yes"), "sent to golem-reports"); must(p.cmd("task"), "no tasks waiting"); assert not any(b"RIGHT1" in v or b"three plain" in v for v in reports.values())
    now["efi"] = "two"; must(p.cmd("update", "Type yes:", 120), "71"); must(p.cmd("yes", t=240), "Type restart"); p.buf = b""; p.send("restart\r"); p.wait("golem> ", 240); must(p.cmd("info"), "version 71"); must(p.cmd("token"), "Locked"); n = len(seen); print("an update by hand, onto the pendrive; after the restart it's locked again")
    must(p.cmd("auto on", "Password for GitHub", 60)); p.buf = b""; p.send("three plain words\r"); p.wait("golem> ", 60); extra["c_more.txt"] = b"date\n"; e = time.time() + 90
    while not any(b"c_more" in v for v in reports.values()): p.pump(.2); assert time.time() < e, p.text()[-800:]
    print("after auto on they come by themselves"); p.wait("golem> ", 60); time.sleep(1); p.buf = b""; p.send("\r"); p.wait("golem> ", 60); t, k = left(p); print("before the room, the whole memory: the token %d times, and of the connections' keys: %s" % (t, k)); assert t, "the finder is worth nothing"; p.cmd("mantle room test", t=120); t, k = left(p); print("after the room: LEFT IN MEMORY: the token %d times, keys %s" % (t, k)); assert os.environ.get("LEFT") or not t and not k; print("NOTHING LEFT") if not t and not k else 0; n = len(seen); again(p, "report once more"); again(p, "token new"); e = time.time() + 20
    while time.time() < e: p.pump(.3)
    assert len(seen) == n, seen[n:]; p.off(); print("OK: a pendrive of Golem's own and GitHub"); raise SystemExit
p = PC("c.img", phone=True); p.wait("golem> ", 180)
p.buf = b""; p.send("task\r"); p.wait("token: "); p.send("github_pat_WRONG1\r"); p.wait("type it again now"); p.wait("token: "); time.sleep(.5); p.send("\r"); must(p.wait("golem> "), "this token isn't right", "It has 17 letters", "a letter is missing", "no tasks waiting"); assert "WRONG" not in p.text(); print("a wrong token: said so, and never shown")
p.buf = b""; p.send("task\r"); p.wait("token: "); p.send("github_pat_RIGHT1\r"); p.wait("Type yes:", 60); p.cmd("no"); print("the next time it asks again, and a right one works")
p.off(); os.system("printf 'github_pat_RIGHT1\r\n' > t; mcopy -o -i c.img@@1M t ::/token.txt")
p = PC("c.img", phone=True); p.wait("golem> ", 180); t0 = time.time()
must(p.cmd("task", "Type yes:"), "a_first.txt", "look around"); print("task fetched and shown: %.1f s" % (time.time() - t0)); p.cmd("yes", "report: sent to golem-reports", 120); p.wait("golem> ")      # (not only the prompt: this task shows a script in which the word golem> stands too)
must(p.cmd("task", "Type yes:"), "b_second.txt"); must(p.cmd("yes"), "sent to golem-reports"); must(p.cmd("task"), "no tasks waiting"); must(p.cmd("report hello there"), "sent to golem-reports")
for i in range(1, int(os.environ.get("SIZES", "66"))): must(p.cmd("report " + "x" * i), "sent to golem-reports")          # every size of packet, also those that just fill the USB pipe
print("reports of every length got through")
pictures = {k: v for k, v in reports.items() if k.endswith(".png")}; [reports.pop(k) for k in pictures]; assert len(reports) >= 3 and all("golem6/20" in k for k in reports); first = list(reports.values())[0]
import io; from PIL import Image
i = [Image.open(io.BytesIO(v)) for v in pictures.values()]; [x.load() for x in i]; open("photo.png", "wb").write(list(pictures.values())[0]); assert len(i) == len(reports) and i[0].getextrema()[1] > 1, "no real picture"; print("a photo with every report: %d by %d, %d bytes" % (*i[0].size, max(map(len, pictures.values()))))
assert b"started as" in first and b"show: no such file" in first and b"RIGHT1" not in first and own.script(open("one/golem.c").read(), "golem/screen.c") in first and list(reports.values())[2].endswith(b"hello there"); print("two tasks and a report sent, whole (%d bytes), the token kept out" % len(first))
must(p.cmd("update", "Type yes:"), "a pretend change", "It is whole"); must(p.cmd("yes"), "update: done"); p.buf = b""; p.send("restart\r"); p.wait("golem> ", 120); must(p.cmd("info pc"), "version 71", "the newest"); must(p.cmd("update"), "you already have the newest"); print("updated itself over the internet, and is running the new one"); n = len(pictures); must(p.cmd("show token.txt"), "RIGHT1"); reports.clear(); must(p.cmd("report x"), "sent to golem-reports"); assert len(reports) == 1, "a photo of the token was sent"; must(p.cmd("report token.txt"), "doesn't go into a report"); p.cmd("clear"); must(p.cmd("photo"), "with a photo"); print("no photo while the token is on the screen")
# by itself
def count(w): return sum(w in v for v in reports.values())
def until(w):
    e = time.time() + 500
    while not count(w): p.pump(.2); assert time.time() < e, "no report with %r" % w
reports.clear(); extra["c_auto.txt"] = b"info\nrestart\n"; now["efi"] = "three"; p.buf = b""; p.send("auto on\r"); p.wait("auto is on"); p.wait("a new task: c_auto.txt", 60); p.wait("when the report is sent"); p.wait("BdsDxe: starting", 500); p.wait("golem> ", 60); assert count(b"c_auto.txt") == 1; print("auto: a task ran without a yes, and its restart came after the report")
p.hand("screendump black.ppm"); p.wait(": a new Golem", 500); p.hand("screendump white.ppm"); p.wait("updated. checking", 500); until(b"check, version 72"); assert count(b"check, version 72") == 1 and count(b"c_auto.txt") == 1; assert count(b"Everything is fine") == 1, list(reports.values())
print("auto: updated, restarted, and reported by itself"); print([v for v in reports.values() if b"Golem 6 check" in v][-1].decode())
now["efi"] = "four"; p.buf = b""; p.wait(": a new Golem", 500); p.wait("BdsDxe: starting", 500); t0 = time.time(); p.wait("didn't finish starting", 120); print("auto: a new one froze; %d seconds later the PC restarted by itself" % (time.time() - t0)); until(b"didn't finish starting"); 
last = [v for v in reports.values() if b"Golem 6 check" in v][-1]; assert b"version 72" in last and b"the newest Golem didn't finish starting" in last; print("and the one before it said so on GitHub")
# the check stands in Lantern now, as a page. Lantern looks every half minute, also while a page is open, and says nothing when there is nothing new. So: does GitHub hear from it?
p.buf = b""; seen.clear(); e = time.time() + 100
while not seen and time.time() < e: p.pump(.3)
assert seen, "it doesn't look on GitHub any more while a page is open"; e = time.time() + 14
while time.time() < e: p.pump(.3)
assert "a new Golem" not in p.text(), "it tries the broken one again"; print("and it goes on looking, while its page is open")
p.send("\x1b"); time.sleep(1.5); p.buf = b""; p.send("needle\r"); p.wait("golem> ", 60); p.wait("looked on GitHub, nothing new", 60)
p.hand("device_del phone"); p.wait("couldn't look: net: no phone found", 60); p.hand("device_add usb-net,netdev=n,id=phone"); p.buf = b""; p.wait("nothing new", 60)
p.buf = b""; p.send("log\r"); p.wait("started after the update, check sent"); time.sleep(1); p.pump(.3); l = p.wait("golem 72 to 73"); print(l); must(l, "task run, report sent: c_auto.txt", "golem 71 to 72", "golem 72 to 73", "started after the update, check sent"); p.cmd("auto off")
v.shutdown(); v.server_close(); files(key(ec.SECP384R1())); seen.clear(); v = serve()          # the same name, but nobody we trust stands behind it
must(p.cmd("report secret"), "nobody we trust stands behind it", "not sent"); assert not seen; print("an impostor: refused before the token was sent")
p.off(); print("OK: Carapace works online" + (", in a Golem made by its own compiler" if os.environ.get("BY") == "golem" else ""))
