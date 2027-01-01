#!/bin/bash
# big.sh STICK.img stays: disks in several files, and rooms whose disk stays, with the real firmware's files.
# big.sh STICK.img [full]: a big disk of 1 GB on the second part of this image of a pendrive (test/part/make.py makes one: after.img), tried by bigtest.c on a pretend PC. "BIG 1" = good.
set -e
here=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d /tmp/part-big.XXXX); trap 'rm -rf "$W"' EXIT; cp --sparse=always "$1" "$W/stick.img"; cp "$here/bigtest.c" "$W"; cd "$W"
python3 "$here/../../builder/pack.py" "$here/../.." mantle.c mantle_all.c tree
clang -target x86_64-unknown-windows -std=gnu11 -O1 -ffreestanding -fno-builtin -fno-stack-protector -mno-stack-arg-probe -mno-sse -w -c bigtest.c -o t.obj; lld-link -subsystem:efi_application -entry:test_main -nodefaultlib -out:t.efi t.obj
MB=1024; [ "$2" = full ] && MB=1960
python3 - "$MB" <<'P'
import struct,sys
M=2**64-1; n=int(sys.argv[1])*2048; f=open('big.img','wb'); f.truncate(n*512)
for s in range(0,n,4099):
    x=(s*0x9e3779b97f4a7c15+0x100000001b3)&M; o=b''
    for i in range(64): x^=x>>29; x=x*0xbf58476d1ce4e5b9&M; o+=struct.pack('<Q',x)
    f.seek(s*512); f.write(o)
P
export MTOOLS_SKIP_CHECK=1; P2=stick.img@@66M; mcopy -i $P2 big.img ::/mantle/disks/big.img; mcopy -o -i stick.img@@1M t.efi ::/EFI/BOOT/BOOTX64.EFI; echo "${2:-n}" > mode; mcopy -i stick.img@@1M mode ::/mode; fallocate -d stick.img
python3 - "$here" <<'P'
import os,sys; sys.path.insert(0,sys.argv[1]); from stick import *
p=start('stick.img', blank='blank.img')
try: t=p.wait("BIG ",int(os.environ.get("WAIT","560"))); p.pump(1); t=p.text()
except AssertionError as e: t=str(e)
finally: p.off()
print("\n".join(l for l in t.split("\n") if l.strip()))
P
mcopy -i $P2 ::/mantle/disks/big.img back.img; cmp big.img back.img && echo "the disk's file is unchanged"
dd if=stick.img of=p2 bs=1M skip=66 conv=sparse status=none; fsck.fat -n p2 | tail -3; mdir -i $P2 ::/mantle/saves | tail -5
