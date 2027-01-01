# cam.py: a pretend webcam's row of notes for drivers/cam.c, whole, cut off at every byte, and broken in many ways. gcc watches that nothing is read outside of it.
import subprocess, struct, os, random, tempfile
R = os.path.dirname(os.path.abspath(__file__)) + "/../.."; T = tempfile.mkdtemp()
cam = open(R + "/drivers/usb/cam.c").read(); cut = cam[cam.index("// cam_letters:"):cam.index("// cam_one:")]
def face(n, alt, eps, sub): return bytes([9, 4, n, alt, eps, 14, sub, 0, 0])
def pipe(size): return bytes([7, 5, 0x81, 5]) + struct.pack("<H", size) + b"\1"
def size(kind, i, w, h, *times): return bytes([26 + 4 * len(times), 0x24, kind, i, 0]) + struct.pack("<HHIIII", w, h, w * h * 80, w * h * 480, w * h * 2, times[0]) + bytes([len(times)]) + struct.pack("<%dI" % len(times), *times)
yuy2 = b"YUY2\0\0\x10\0\x80\0\0\xaa\0\x38\x9b\x71"
vs = bytes([11, 0x24, 6, 1, 2, 1, 1, 0, 0, 0, 0]) + size(7, 1, 1280, 720, 333333) + size(7, 2, 640, 480, 333333, 666666) + bytes([27, 0x24, 4, 2, 1]) + yuy2 + bytes([16, 1, 0, 0, 0, 0]) + size(5, 1, 640, 480, 333333, 500000, 1000000)
wide = bytes([38, 0x24, 5, 2, 0]) + struct.pack("<HHIIII", 320, 240, 1, 1, 1, 333333) + b"\0" + struct.pack("<III", 333333, 1000000, 1)
vs += wide
head = bytes([15, 0x24, 1, 1, 2]) + struct.pack("<H", 27 + len(vs)) + bytes([0x81, 0, 3, 0, 0, 0, 1, 0]); head = bytes([14 + 1]) + head[1:]
body = bytes([8, 11, 0, 2, 14, 3, 0, 0]) + face(0, 0, 1, 1) + bytes([13, 0x24, 1, 0, 1, 50, 0, 0, 0, 0, 0, 1, 1]) + bytes([7, 5, 0x83, 3, 16, 0, 6]) + face(1, 0, 0, 2) + head + vs
for i, s in enumerate((192, 0x1400 | 0, 0x1380)): body += face(1, i + 1, 1, 2) + pipe(s)
whole = bytes([9, 2]) + struct.pack("<H", 9 + len(body)) + bytes([2, 1, 0, 0x80, 250]) + body
open(T + "/t.c", "w").write('''#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned long long u64; typedef unsigned char u8; int loud; u64 lines;
u64 get16(u64 at) { u8 *p = (u8 *)at; return p[0] | (u64)p[1] << 8; } u64 get32(u64 at) { return get16(at) | get16(at + 2) << 16; }
void show(u8 *t) { if (loud) printf("%s", (char *)t); if (strlen((char *)t) > 300) abort(); } void show_line(u8 *t) { show(t); show((u8 *)"\\n"); lines++; }
void show_number(u64 n) { if (loud) printf("%llu", n); } void show_hex(u64 n, u64 d) { if (loud) printf("%0*llx", (int)d, n); }
''' + cut + '''
int main(int c, char **v) { int n; loud = c > 1; while (fread(&n, 4, 1, stdin) == 1) { u8 *p = malloc(n ? n : 1); if (n && fread(p, n, 1, stdin) != 1) abort(); u64 r = cam_notes(p, n); if (loud) printf("= %llu\\n", r); free(p); } if (!loud) puts("nothing outside was read"); }''')
subprocess.check_call(["gcc", "-g", "-w", "-O1", "-fsanitize=address,undefined", "-fno-sanitize-recover", "-o", T + "/t", T + "/t.c"])
def go(rows, *a): return subprocess.run([T + "/t", *a], input=b"".join(struct.pack("<i", len(r)) + r for r in rows), stdout=subprocess.PIPE, check=True).stdout.decode()
t = go([whole], "loud"); print(t)
for w in ("version 1.00", "MJPEG", "YUY2", "1280 by 720   pictures a second: 30", "640 by 480   pictures a second: 30, 20, 10", "320 by 240   pictures a second: 10 to 30", "setting 1: pipe 81 in, isochronous, 192", "setting 2: pipe 81 in, isochronous, 3072 bytes", "= 1"): assert w in t, w
random.seed(6); bad = [whole[:i] for i in range(len(whole))]
for _ in range(20000):
    b = bytearray(whole)
    for _ in range(random.randint(1, 6)): b[random.randrange(len(b))] = random.choice((0, 1, 2, 3, 255, random.randrange(256)))
    bad.append(bytes(b[:random.randint(1, len(b))]))
print(len(bad), "broken rows:", go(bad), end="")
