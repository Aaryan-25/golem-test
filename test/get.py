# get.py WORKFOLDER PIECES IMAGE: mantle get against a pretend GitHub (really encrypted). PIECES: the folder that builder/pieces.sh made (with ubuntu in it), IMAGE: the disk it was made from.
# From inside a task (TASK=1: only that; BY=golem: with Golem's own compiler), without a second part, and with one: a piece that comes damaged, GitHub gone in the middle, the power cut in the middle; at the end every byte is compared.
import os, sys
W0 = os.path.abspath(sys.argv[1]); PIECES, IMAGE = map(os.path.abspath, sys.argv[2:4]); T = os.path.dirname(os.path.abspath(__file__))
exec(compile(open(T + "/carapace.py").read().split('build("one", 70)')[0].replace('if os.environ.get("BY") == "golem": compiler', "compiler"), "carapace.py", "exec"))      # (its certificates, and "build": a Golem that believes them)
sys.path.insert(0, T + "/part"); import stick
seen = []; sent = []; mode = {}; WAY = "/repos/Aaryan-25/golem6/contents/disks"
class H(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    def do_GET(s):
        p = s.path.split("?ref=disks")[0]; b = b"{}"; c = 404
        if s.headers["Authorization"] == "Bearer github_pat_RIGHT1" and s.path.endswith("?ref=disks"):
            if p == WAY: c = 200; b = json.dumps([{"name": "ubuntu", "type": "dir"}, {"name": "../bad"}, {"name": "huge"}], indent=2).encode()
            elif p == WAY + "/huge/list.txt": c = 200; b = b"huge.img\n99614720\n32\n" + b"0" * 64 + b"\n"
            elif p.startswith(WAY + "/ubuntu/") and os.path.exists(PIECES + p[len(WAY):]): c = 200; b = open(PIECES + p[len(WAY):], "rb").read()
        n = p.split("/")[-1]; seen.append(n)
        if n == mode.get("gone"): c = 503; b = b"{}"
        if n == mode.get("bad"): b = b[:1000] + b"X" + b[1001:]; mode["bad"] = mode.pop("again", None)
        s.send_response(c); s.send_header("Content-Length", str(len(b))); s.end_headers(); s.close_connection = True
        if n == mode.get("hang"): s.wfile.write(b[:1 << 20]); s.wfile.flush(); mode["hung"] = 1; time.sleep(20); return
        s.wfile.write(b)
    def do_PUT(s): sent.append(base64.b64decode(json.loads(s.rfile.read(int(s.headers["Content-Length"])))["content"]).decode()); s.send_response(201); s.send_header("Content-Length", "2"); s.end_headers(); s.wfile.write(b"{}"); s.close_connection = True
    def log_message(s, *a): pass
v = http.server.ThreadingHTTPServer(("0.0.0.0", 443), H); c = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER); c.load_cert_chain("chain.pem", "key.pem"); v.socket = c.wrap_socket(v.socket, server_side=True); v.handle_error = lambda *a: None; threading.Thread(target=v.serve_forever, daemon=True).start()
build("one", 70); os.system("cp one/out/golem6.img c.img; mdel -i c.img@@1M '::/tasks/*'; echo off > off; mcopy -i c.img@@1M off ::/golem/auto-off; printf github_pat_RIGHT1 > t; mcopy -o -i c.img@@1M t ::/token.txt")
PHONE = ("-netdev", "user,id=n", "-device", "usb-net,netdev=n,id=phone")
def start(img): p = stick.start(img, extra=PHONE); p.wait("golem> ", 240); return p
def get(p, what, *w, t=400):
    seen.clear(); t0 = time.time(); x = p.cmd("mantle get" + what, t=t); print(x.strip(), "\n    asked for:", seen, " %.0f s" % (time.time() - t0), flush=True)
    for y in w: assert y in x, "MISSING: " + y
    return x
def there(img, at):                                       # what lies on the pendrive now, read with Linux' tools
    r = subprocess.run("mdir -b -i %s@@%d ::/mantle/disks; mcopy -n -o -i %s@@%d ::/mantle/disks/ubuntu.img back.img" % (img, at, img, at), shell=True, capture_output=True, text=True); print("   ", r.stdout.split())
    assert open("back.img", "rb").read() == open(IMAGE, "rb").read(), "it isn't the same"; assert ".part" not in r.stdout; os.remove("back.img"); print("    every byte is the same", flush=True)
def round_(img, where, at):
    p = start(img); x = get(p, "", "ubuntu", "huge"); assert "bad" not in x
    get(p, " ../x", "can't be the name"); get(p, " nothere", "couldn't be fetched")
    if where == "mantle": get(p, " huge", "no room for it")
    mode.update(bad="01", gone="02"); get(p, " ubuntu", "a piece couldn't be fetched", "goes on from there"); assert seen.count("01") == 2; mode.clear()
    mode.update(bad="02", again="02"); get(p, " ubuntu", "twice with a wrong fingerprint"); assert "00" not in seen and "01" not in seen; mode.clear()
    mode.update(hang="03"); seen.clear(); p.buf = b""; p.send("mantle get ubuntu\r"); e = time.time() + 200
    while "hung" not in mode: p.pump(.2); assert time.time() < e, p.text()[-500:]
    time.sleep(1); p.off(); mode.clear(); print("    (the power went in the middle of piece 03; asked for:", seen, ")", flush=True)
    p = start(img); get(p, " ubuntu", "It's whole: " + where, "3 of 8 pieces were here"); assert seen == ["list.txt", "03", "04", "05"], seen
    get(p, " ubuntu", "It's here already"); x = p.cmd("list " + where + "\\disks" if where == "mantle" else "list 2:\\mantle\\disks"); assert "ubuntu.img" in x; p.off(); there(img, at)
print("---- from inside a task", flush=True); open("a_get.txt", "w").write("mantle get\nmantle get ubuntu\n"); os.system("cp c.img task.img; mcopy -i task.img@@1M a_get.txt ::/tasks/")
p = start("task.img"); p.cmd("task", "Type yes:"); p.cmd("yes", t=400); p.off(); print(sent[-1]); assert "It's whole: mantle" in sent[-1]; there("task.img", 1 << 20)
if os.environ.get("TASK"): raise SystemExit
print("---- without a second part"); os.system("cp c.img small.img"); round_("small.img", "mantle", 1 << 20)
print("---- with a second part"); s = stick.big("c.img", "big.img", 2048); p = start(s); p.cmd("part make", "Type yes: "); p.cmd("yes", t=300); p.off()
f = open(s, "rb"); f.seek(1024); l = f.read(16384); at = struct.unpack_from("<Q", l, 128 + 32)[0] * 512 if (struct := __import__("struct")) else 0
round_(s, "2:\\mantle", at)
print("OK: mantle get")
