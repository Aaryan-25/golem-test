# shots.py DISK TEXT OUT: the pictures that fake.c wrote onto the pretend disk -> OUT-0.png, OUT-1.png ... For run.sh.
import sys, re, zlib, struct
W, H = 1366, 768; FROM = int(sys.argv[4]) if len(sys.argv) > 4 else 112000; d = open(sys.argv[1], "rb"); n = len(re.findall("SHOT ", open(sys.argv[2], errors="replace").read()))
def png(name, w, h, rgb):
    part = lambda k, b: struct.pack(">I", len(b)) + k + b + struct.pack(">I", zlib.crc32(k + b))
    rows = b"".join(b"\0" + rgb[y * w * 3:(y + 1) * w * 3] for y in range(h))
    open(name, "wb").write(b"\x89PNG\r\n\x1a\n" + part(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) + part(b"IDAT", zlib.compress(rows, 6)) + part(b"IEND", b""))
for i in range(n):
    d.seek((FROM + i * 8200) * 512); p = d.read(W * H * 4); rgb = bytearray(W * H * 3); rgb[0::3] = p[2::4]; rgb[1::3] = p[1::4]; rgb[2::3] = p[0::4]
    png("%s-%d.png" % (sys.argv[3], i), W, H, bytes(rgb)); print("%s-%d.png" % (sys.argv[3], i))
