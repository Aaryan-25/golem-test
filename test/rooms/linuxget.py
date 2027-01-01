# linuxget.py WORKFOLDER OLD.bin: does Golem exchange an older small Linux on the pendrive (golem/open/mantle.c, linux_here)? Against a pretend GitHub, really encrypted; the PC is QEMU. OLD.bin: any older linux.bin.
# (QEMU has no room maker, so Mantle itself then says that it can't make rooms. That's fine here: this is about what Golem does before it opens Mantle.) BY=golem: with Golem's own compiler.
import os, sys
W0 = os.path.abspath(sys.argv[1]); OLD = open(sys.argv[2], "rb").read(); R = os.path.dirname(os.path.abspath(__file__)); T = os.path.dirname(R); NEW = open(R + "/../../mantle/linux/linux.bin", "rb").read(); assert OLD != NEW
exec(compile(open(T + "/carapace.py").read().split('build("one", 70)')[0].replace('if os.environ.get("BY") == "golem": compiler', "compiler").replace("os.path.dirname(os.path.abspath(__file__))", "'" + T + "'"), "carapace.py", "exec"))      # (its certificates, and "build")
seen = []; sent = []; mode = {}
class H(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    def do_GET(s):
        b = b"{}"; c = 404
        if s.headers["Authorization"] == "Bearer github_pat_RIGHT1" and s.path == "/repos/Aaryan-25/golem6/contents/mantle/linux/linux.bin?ref=main": seen.append(1); c, b = (503, b"{}") if mode.get("gone") else (200, NEW)
        s.send_response(c); s.send_header("Content-Length", str(len(b))); s.end_headers(); s.wfile.write(b); s.close_connection = True
    def do_PUT(s): sent.append(base64.b64decode(json.loads(s.rfile.read(int(s.headers["Content-Length"])))["content"]).decode()); s.send_response(201); s.send_header("Content-Length", "2"); s.end_headers(); s.wfile.write(b"{}"); s.close_connection = True
    def log_message(s, *a): pass
v = http.server.ThreadingHTTPServer(("0.0.0.0", 443), H); c = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER); c.load_cert_chain("chain.pem", "key.pem"); v.socket = c.wrap_socket(v.socket, server_side=True); v.handle_error = lambda *a: None; threading.Thread(target=v.serve_forever, daemon=True).start()
build("one", 70); open("old.bin", "wb").write(OLD); open("off", "w").write("off\n"); open("t", "w").write("github_pat_RIGHT1")
os.system("cp one/out/golem6.img c.img; mdel -i c.img@@1M '::/tasks/*'; mcopy -i c.img@@1M off ::/golem/auto-off; mcopy -o -i c.img@@1M t ::/token.txt; mcopy -o -i c.img@@1M old.bin ::/mantle/linux.bin")
def there(): os.system("rm -f back.bin; mcopy -n -i c.img@@1M ::/mantle/linux.bin back.bin"); return open("back.bin", "rb").read()
def say(p, line, *w):
    seen.clear(); x = p.cmd(line, t=200); print("---- " + line + "\n" + x[-900:], "\nasked GitHub:", len(seen), flush=True)
    for y in w: assert y in x, "MISSING: " + y
p = PC("c.img", phone=True); p.wait("golem> ", 240)
mode["gone"] = 1; p.cmd("mantle linux test", "Type yes:", 200); x = p.cmd("no"); assert "It isn't used" in x and there() == OLD, x; print("without the right one it asks, and no is no")
mode.clear(); say(p, "mantle net test", "isn't the Linux that this Golem knows"); assert len(seen) == 1 and there() == NEW; print("the new one is on the pendrive, every byte")
say(p, "mantle shared test"); assert not seen; p.off()
open("a.txt", "w").write("mantle net test\nmantle shared test\n"); os.system("mcopy -i c.img@@1M a.txt ::/tasks/a.txt; mcopy -o -i c.img@@1M old.bin ::/mantle/linux.bin")
p = PC("c.img", phone=True); p.wait("golem> ", 240); seen.clear(); p.cmd("task", "Type yes:"); p.cmd("yes", t=400); p.off(); print("---- in a task\n" + sent[-1][-1500:]); assert len(seen) == 1 and there() == NEW and "not from inside a task" not in sent[-1]
print("OK: linux")
