# stick.py: a pretend PC with a big pendrive (QEMU) that writes down every single write, so the power can be "cut" after each one. For test/part/*.py. Only on copies of the image.
import os, shutil, struct, subprocess, sys, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) + "/.."); from pc import PC
def copy(a, b): subprocess.check_call(["cp", "--sparse=always", a, b])
# LAYOUT=rufus: the lists as on the owner's own pendrive (24 Dec): the first list at 2016 (an old copy still at 2), room from 2048, the second head and its list at the real end.
# LAYOUT=NUMBER: the same, but the first list at that block.   FRONT, HEADS: where the first list belongs, and how often part make writes block 1
LAYOUT = os.environ.get("LAYOUT", ""); FRONT = 2016 if LAYOUT == "rufus" else int(LAYOUT or 2); HEADS = 3 if LAYOUT else 2
def head(h, at, other, room, last, li, l):
    h = bytearray(h[:92]) + bytes(420); struct.pack_into("<QQQQ", h, 24, at, other, room, last); struct.pack_into("<Q", h, 72, li); struct.pack_into("<I", h, 88, zlib.crc32(l)); struct.pack_into("<I", h, 16, 0); struct.pack_into("<I", h, 16, zlib.crc32(h[:92])); return bytes(h)
def lay(to, front, spare=None):
    f = open(to, "r+b"); end = os.path.getsize(to) // 512 - 1; spare = spare or end - 32
    def put(a, x): f.seek(a * 512); f.write(x)
    f.seek(512); h = f.read(512); l = f.read(16384)
    if front == 2016: l = l[:56] + "Main Data Partition".encode("utf-16-le").ljust(72, b"\0") + l[128:]      # (Rufus gives it another name)
    put(135135, bytes(33 * 512)); put(front, l); put(1, head(h, 1, end, 2048, end - 33, front, l)); put(spare, l); put(end, head(h, end, 1, 2048, end - 33, spare, l)); f.close()
def big(img, to, mb):
    copy(img, to); os.truncate(to, mb << 20)
    if LAYOUT and mb > 66: lay(to, FRONT)
    return to
def start(img, log=None, removable="on", readonly=False, extra=(), blank="/tmp/part-blank-%d.img" % os.getpid()):
    if not os.path.exists(blank): open(blank, "wb").write(bytes(1 << 20))
    f = "driver=file,filename=" + img if not log else "driver=blklogwrites,file.driver=file,file.filename=%s,log.driver=file,log.filename=%s,log-sector-size=512" % (img, log)
    if log: open(log, "wb").truncate(8 << 20)
    d = ("-blockdev", f + ",node-name=dl" + (",read-only=on" if readonly else ""), "-device", "qemu-xhci,id=x", "-device", "usb-storage,drive=dl,bus=x.0,bootindex=0,removable=" + removable)
    return PC(blank, stick=d, extra=extra)
def writes(log):                                          # -> [(first block, bytes)], in the order in which they came
    b = open(log, "rb"); size = 512; at = size; out = []        # (its first block, about the log itself, comes only when the log is closed)
    end = os.path.getsize(log)
    while at + 32 <= end:
        b.seek(at); s, k, flags, l = struct.unpack("<QQQQ", b.read(32)); at += size
        if not (s or k or flags or l): break
        if flags & 4 or not k: continue
        b.seek(at); d = b.read(k * 512); at += k * 512; out.append((s, d))
    return out
def sh(c): p = subprocess.run(c, shell=True, capture_output=True, text=True); return p.returncode, p.stdout + p.stderr
def row(d, i): return d[i * 128:(i + 1) * 128]
def judge(img, done=True):                                # what Linux' tools and the rules say. [] = good
    bad = []; size = os.path.getsize(img) // 512; f = open(img, "rb"); rd = lambda a, n: (f.seek(a * 512), f.read(n * 512))[1]
    m = rd(0, 1); h = rd(1, 1); at = struct.unpack_from("<Q", h, 72)[0]; l = rd(at, 32); alt = struct.unpack_from("<Q", h, 32)[0]; h2 = rd(alt, 1)
    for name, x, li in (("front", h, l), ("end", h2, rd(struct.unpack_from("<Q", h2, 72)[0], 32) if h2[:8] == b"EFI PART" else b"")):
        if x[:8] != b"EFI PART" or zlib.crc32(x[:16] + bytes(4) + x[20:92]) != struct.unpack_from("<I", x, 16)[0] or zlib.crc32(li) != struct.unpack_from("<I", x, 88)[0]: bad.append(name + " head or list wrong")
        elif li != l: bad.append("the two lists differ")
    if not done: return bad
    if at != FRONT: bad.append("the first list not at its place, but at %d" % at)
    if alt != size - 1: bad.append("spare head not at the end")
    if m[510:] != b"\x55\xaa" or m[446:462] [4] != 0xee or struct.unpack_from("<I", m, 454)[0] != 1 or any(m[462:510]): bad.append("the note for old PCs")
    if row(l, 1)[:16] != bytes.fromhex("a2a0d0ebe5b9334487c068b6b72699c7"): bad.append("kind")
    a, b = struct.unpack_from("<QQ", l, 128 + 32)
    if a % 2048 or (b + 1) % 2048 or b > size - 34 or any(row(l, 1)[48:56]): bad.append("alignment, end, or flags")
    for c, want in (("sfdisk --verify " + img, "No errors detected"), ("sgdisk -v " + img, "No problems found")):
        r, t = sh(c)
        t = "\n".join(l for l in t.split("\n") if "PMBR size mismatch" not in l)      # (block 0 stays as it was, on purpose: carapace/disk/sectors.c)
        if r or want not in t or "mismatch" in t or "corrupt" in t.lower(): bad.append(c + ": " + t)
    part = img + ".p2"; sh("dd if=%s of=%s bs=1M skip=%d count=%d conv=sparse status=none; truncate -s %d %s" % (img, part, a // 2048, (b + 1 - a) // 2048, (b + 1 - a) * 512, part))
    r, t = sh("fsck.fat -n -v " + part)
    if r or "differences" in t: bad.append("fsck: " + t)
    r2, t2 = sh("mdir -/ -b -i %s ::/" % part)
    if t2.split() != ["::/mantle/", "::/mantle/disks/", "::/mantle/saves/"]: bad.append("folders: " + t2)
    os.remove(part); return bad
