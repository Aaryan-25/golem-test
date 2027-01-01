# seek.py WORKFOLDER: is the token still in memory while a room could run (mantle attack token)? With a real UEFI (OVMF), Golem's sealed connection to a pretend GitHub, and a made-up token of 93 letters.
# (It takes a network of its own, so it doesn't get in the way of another test at port 443: ALONE.)
# This pretend PC can't make rooms (no VT-x), so it only looks at the memory. Then: from inside a task; the report must arrive (so the token was read again), and nothing of the token may stand in it, or on the screen.
import os, sys, re, random, ctypes, socket, fcntl, struct
assert ctypes.CDLL(None, use_errno=True).unshare(0x40000000) == 0      # ALONE: a network of its own, and its "lo" switched on
_ = socket.socket(); fcntl.ioctl(_, 0x8914, struct.pack("16sh", b"lo", 0x49)); _.close()
W0 = os.path.abspath(sys.argv[1]); T = os.path.dirname(os.path.abspath(__file__)); sys.argv[1] = W0
exec(compile(open(T + "/carapace.py").read().split('build("one", 70)')[0].replace('if os.environ.get("BY") == "golem": compiler', "compiler"), "carapace.py", "exec"))
r = random.Random(24); L = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"; TOKEN = "github_pat_" + "".join(r.choice(L) for _ in range(22)) + "_" + "".join(r.choice(L) for _ in range(59)); assert len(TOKEN) == 93
seen = []; sent = []
class H(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    def no(s, c, b): s.send_response(c); s.send_header("Content-Length", str(len(b))); s.end_headers(); s.wfile.write(b); s.close_connection = True
    def do_GET(s): ok = s.headers["Authorization"] == "Bearer " + TOKEN; seen.append((ok, s.path)); s.no(404, b"{}")
    def do_PUT(s):
        ok = s.headers["Authorization"] == "Bearer " + TOKEN; b = s.rfile.read(int(s.headers["Content-Length"])); sent.append((ok, s.path, base64.b64decode(json.loads(b)["content"]))); s.no(201, b"{}")
    def log_message(s, *a): pass
v = http.server.ThreadingHTTPServer(("0.0.0.0", 443), H); c = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER); c.load_cert_chain("chain.pem", "key.pem"); v.socket = c.wrap_socket(v.socket, server_side=True); v.handle_error = lambda *a: None; threading.Thread(target=v.serve_forever, daemon=True).start()
def clean(x, where):                                      # no eight letters of it anywhere
    if isinstance(x, str): x = x.encode()
    for i in range(8, 86): assert TOKEN[i:i + 8].encode() not in x, "THE TOKEN IS IN " + where
build("one", 70); os.system("cp one/out/golem6.img c.img; mdel -i c.img@@1M '::/tasks/*'; echo off > off; mcopy -i c.img@@1M off ::/golem/auto-off")
open("t", "w").write(TOKEN + "\n"); os.system("mcopy -o -i c.img@@1M t ::/token.txt"); open("a.txt", "w").write("mantle attack token\ninfo\n"); os.system("mcopy -i c.img@@1M a.txt ::/tasks/"); os.system("mcopy -i c.img@@1M %s/../mantle/uefi/ovmf.fd ::/mantle/ovmf.fd" % T) if os.environ.get("FULL") else 0      # (FULL=1: more files, as on the real pendrive)
p = PC("c.img", phone=True); p.wait("golem> ", 240)
x = p.cmd("mantle attack token", t=300); print("---- typed\n" + x); clean(x, "WHAT IT SAID")
p.cmd("task", "Type yes:"); x = p.cmd("yes", t=400); print("---- the task\n" + x[-3000:]); time.sleep(2); y = p.cmd("mantle attack token", t=300); print("---- typed again, after the task\n" + y); p.off()
rep = [x[2].decode() for x in sent if x[1].endswith(".txt")][-1]; print("---- the report\n" + rep); assert all(o for o, _ in seen) and all(s[0] for s in sent), "the token wasn't sent as it should be"
clean(x, "WHAT THE SCREEN SAID"); clean(y, "WHAT IT SAID"); [clean(s[2], "A REPORT") for s in sent]; assert "attack token" in rep
for x in (x, y, rep): assert "wasn't found where it lay" not in x and "nor in the firmware's" in x and "STILL IN GOLEM'S" not in x
print("OK: token")
