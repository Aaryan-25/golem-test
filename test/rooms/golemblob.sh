#!/bin/bash
# golemblob.sh BUILD OUT: what run.sh needs for "mantle golem": the UEFI, and Golem's three programs from a folder that builder/build.sh made. Then: UEFI=1 DISK=golem LONG=40 test/rooms/run.sh 300 OUT; with PIC=... pictures of it.
python3 - "$(dirname "$0")/../../mantle/uefi/ovmf.fd" "$1" "$2" <<'P'
import sys,struct
d=open(sys.argv[1],'rb').read()
for n in ("golem","needle","lantern"): p=open(sys.argv[2]+"/"+n+".efi","rb").read(); d+=p.ljust(0x1ffff8,b"\0")+struct.pack("<Q",len(p))
open(sys.argv[3],'wb').write(d)
P
