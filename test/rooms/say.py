#!/usr/bin/env python3
# say.py: gives a running room its next steps (run.sh with BIGPEN=1 and "live" as the last step of HEAVY), and fetches its newest picture.
# say.py DISK.img "keys abc~|wait 5|shot"    say.py DISK.img --shot SHOTS_AT NUMBER OUT.png
import sys, struct
d = open(sys.argv[1], "r+b")
if sys.argv[2] == "--shot":
    from PIL import Image
    d.seek((int(sys.argv[3]) + int(sys.argv[4]) % 12 * 8200) * 512)
    Image.frombuffer("RGB", (1366, 768), d.read(1366 * 768 * 4), "raw", "BGRX", 0, 1).save(sys.argv[5])
else:
    d.seek(2047 * 512); n = struct.unpack("<Q", d.read(8))[0] + 1; b = sys.argv[2].encode(); assert len(b) < 480
    d.seek(2047 * 512); d.write((struct.pack("<Q", n) + b).ljust(512, b"\0"))
