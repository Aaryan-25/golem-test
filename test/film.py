# film.py IMAGE OUT.png [SECONDS]: film the start of Golem on a pretend PC as wide as the Dell's screen: a picture every fifth of a second, and
# only the ones that differ from the one before, side by side, each with its time. So one look tells what you see between "on" and Lantern.
import subprocess, sys, time, socket, shutil, os
from PIL import Image, ImageDraw, ImageChops
img, out = sys.argv[1:3]; most = float((sys.argv + ["40"])[3]); D = "/tmp/film"; shutil.rmtree(D, ignore_errors=True); os.makedirs(D)
shutil.copy(img, D + "/i.img"); shutil.copy("/usr/share/OVMF/OVMF_VARS_4M.fd", D + "/v.fd"); kvm = os.access("/dev/kvm", os.W_OK)
q = subprocess.Popen(["qemu-system-x86_64", *(["-enable-kvm", "-cpu", "host"] if kvm else ["-cpu", "max"]), "-machine", "q35", "-m", "1024", "-display", "none", "-net", "none", "-serial", "none",
    "-device", "VGA,xres=1360,yres=768", "-monitor", "unix:" + D + "/m,server,nowait", "-drive", "if=pflash,format=raw,readonly=on,file=/usr/share/OVMF/OVMF_CODE_4M.fd",
    "-drive", "if=pflash,format=raw,file=" + D + "/v.fd", "-drive", "if=none,id=d,format=raw,cache=unsafe,file=" + D + "/i.img", "-device", "qemu-xhci,id=x", "-device", "usb-storage,drive=d,bus=x.0,bootindex=0"])
kept = []; last = None
try:
    time.sleep(.5); s = socket.socket(socket.AF_UNIX); s.connect(D + "/m"); s.settimeout(5); t0 = time.time(); n = 0
    while time.time() - t0 < most:
        p = "%s/%04d.ppm" % (D, n); n += 1; t = time.time() - t0; s.sendall(b"screendump " + p.encode() + b"\n"); time.sleep(.2)
        try: s.recv(99999); i = Image.open(p).convert("L").resize((453, 256)); i.load(); os.remove(p)
        except Exception: continue
        if last is None or (ImageChops.difference(i, last).point(lambda v: 255 * (v > 40)).histogram()[255] > 150): kept.append((t, i)); last = i
finally: q.kill()
step = max(1, len(kept) / 24); some = [kept[int(k * step)] for k in range(int(len(kept) / step))]
sheet = Image.new("L", (453 * 4, 270 * ((len(some) + 3) // 4)), 60); d = ImageDraw.Draw(sheet)
for k, (t, i) in enumerate(some): x, y = k % 4 * 453, k // 4 * 270; sheet.paste(i, (x, y + 14)); d.text((x + 4, y + 1), "%.1f s" % t, fill=255)
sheet.save(out); print("with a real processor" if kvm else "without", len(kept), "different pictures")
