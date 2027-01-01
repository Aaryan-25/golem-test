#!/bin/bash
# make.sh OUT: makes linux.bin, the small Linux for a room. A note for the computer that builds it (about two minutes); the laptop only gets the finished file.
#
# AN UNOPENED PACKAGE: nothing in Linux or busybox is ours, and nothing is changed. Their licence is the GPL, version 2: whoever gets linux.bin may have the source too.
# Where the source is: Ubuntu's packages linux-source-6.8.0 and busybox (see SOURCE.txt for the exact versions). Ours are only this note, the list of switches, and three small texts: init, online and try.
# Needs: linux-source-6.8.0 busybox-static gcc make flex bison bc libelf-dev
set -e
here=$(cd "$(dirname "$0")" && pwd); O=$(realpath -m "$1"); W=${LINUX_WORK:-$(mktemp -d)}; mkdir -p "$W"; cd "$W"
[ -d linux-source-6.8.0 ] || tar xf /usr/src/linux-source-6.8.0/linux-source-6.8.0.tar.bz2
# the files inside: busybox (one program that is all the usual small commands), and our three
cat > files.txt <<L
dir /bin 755 0 0
dir /etc 755 0 0
dir /mnt 755 0 0
dir /proc 755 0 0
dir /sys 755 0 0
dir /dev 755 0 0
dir /tmp 1777 0 0
nod /dev/console 600 0 0 c 5 1
file /bin/busybox /usr/bin/busybox 755 0 0
file /init $here/init 755 0 0
file /bin/online $here/online 755 0 0
file /bin/try $here/try 755 0 0
L
cd linux-source-6.8.0; make -s tinyconfig
while read -r on what; do case "$on" in "#"*|"") ;; *) ./scripts/config "-$on" "$what";; esac; done < "$here/switches.txt"
./scripts/config --set-str SYSTEM_TRUSTED_KEYS "" --set-str LOCALVERSION "-room" --set-str INITRAMFS_SOURCE "$W/files.txt"
make -s olddefconfig
export KBUILD_BUILD_TIMESTAMP="2026-12-23" KBUILD_BUILD_USER=golem KBUILD_BUILD_HOST=room
make -s -j"$(nproc)" bzImage 2>/dev/null; cp arch/x86/boot/bzImage "$O"; ls -l "$O"
# Golem must know the new one (golem/open.c, linux_right): its size, and its fingerprint. And it can only fetch it if it's smaller than 4 MB.
python3 - "$O" "$here/../../golem/open.c" <<'P'
import re, sys
b = open(sys.argv[1], "rb").read(); h = 0xcbf29ce484222325; assert len(b) < 3500000, "too big"
for x in b: h = (h ^ x) * 0x100000001b3 & 0xffffffffffffffff
s = open(sys.argv[2]).read(); s = re.sub(r"LINUX_SIZE = \d+", "LINUX_SIZE = %d" % len(b), s); s = re.sub(r"(linux_mark\(\) \{ return )0x[0-9a-f]+", r"\g<1>0x%x" % h, s); open(sys.argv[2], "w").write(s); print(len(b), hex(h))
P
