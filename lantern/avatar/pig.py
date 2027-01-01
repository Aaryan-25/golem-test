# pig.py PICTURES.txt OUT: a note for the computer that builds Golem: makes lantern/avatar/pig.bin, the dancing pig, out of his pictures
# (notes/plan-26dec/pig.txt: a line "=== NUMBER" begins each picture). Only the first 247: after them comes the logo of the app the film is from.
# lantern/avatar/pig.c says how the file looks, and reads it.
import sys
LETTERS = " .`':-~=+*cxoO0#%@"; WIDE, HIGH, EACH_SECOND, DANCES = 108, 44, 12, 247
pictures = []
for line in open(sys.argv[1]).read().split("\n")[1:]:
    if line.startswith("==="): pictures.append([])
    elif pictures: pictures[-1].append(line)
pictures = ["".join(l.ljust(WIDE) for l in (p + [""] * HIGH)[:HIGH]) for p in pictures][:DANCES]
# pack: only what is different from the picture before. The shortest way, found from the end backwards.
def pack(new, old):
    n = len(new); best = [(0, b"")] * (n + 1); same = run = 0
    for i in range(n - 1, -1, -1):
        same = same + 1 if new[i] == old[i] else 0; run = run + 1 if i + 1 < n and new[i] == new[i + 1] else 1; ways = []
        if same: k = min(same, 128); ways.append((best[i + k][0] + 1, 127 + k, i + k))
        for k in {1, min(run, 7)}: ways.append((best[i + k][0] + 1, LETTERS.index(new[i]) * 7 + k, i + k))
        best[i] = min(ways)
    out = []; i = 0
    while i < n: out.append(best[i][1]); i = best[i][2]
    return bytes(out) + b"\0"
out = b"GOLEMPIG" + bytes([WIDE, HIGH, EACH_SECOND, len(pictures) & 255, len(pictures) >> 8, 0, 0, 0]); old = " " * (WIDE * HIGH)
for p in pictures: out += pack(p, old); old = p
# and read it again, the way Lantern does
at = 16; now = [" "] * (WIDE * HIGH)
for p in pictures:
    i = 0
    while out[at]:
        b = out[at]; at += 1
        if b > 127: i += b - 127; continue
        for _ in range((b - 1) % 7 + 1): now[i] = LETTERS[(b - 1) // 7]; i += 1
    at += 1; assert i == len(now) and "".join(now) == p
assert at == len(out); open(sys.argv[2], "wb").write(out); print(len(pictures), "pictures,", len(out), "bytes")
