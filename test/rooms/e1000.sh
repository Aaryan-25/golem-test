#!/bin/bash
# e1000.sh FOLDER: tries the newer network card (mantle/web/e1000.c) with the driver of an ordinary Ubuntu, exactly as its makers ship it, and the pretend internet of world.c. It needs 10 to 20 minutes, because the
# pretend PC is slow. In the room: an address, names, pages, two at once, places that must be refused, upload (big pieces, which the card cuts), 40 connections at once, and all of it again after a
# save. Then a second room, which may not, and finds no card. "OK: net" = good. The nasty values for its switches: NET=2 run.sh (net.sh does it too).
# NEWCARD=0 e1000.sh FOLDER: the same without the line "newer network card yes", so with the older card and its driver.
# Needs: what debian.sh needs, and zstd.
set -e
here=$(cd "$(dirname "$0")" && pwd); W=$(realpath -m "$1"); mkdir -p "$W"; cd "$W"
if [ ! -f ubuntu-net.img ]; then
    [ -f ubuntu.img ] || bash "$here/debian.sh" "$W"
    k=$(file vmlinuz | grep -oE '[0-9.]+-[0-9]+-generic' | head -1)
    if [ ! -f ne2k-pci.ko ]; then
        ( mkdir -p mod; cd mod; [ -d x ] || { apt-get download "linux-modules-$k" >/dev/null 2>&1; dpkg-deb -x linux-modules-*.deb x; } ); d=mod/x/lib/modules/$k/kernel/drivers/net/ethernet
        for m in intel/e1000/e1000 8390/8390 8390/ne2k-pci; do zstd -dqf $d/$m.ko.zst -o $(basename $m).ko; done
    fi
    rm -rf r; mkdir -p r/bin r/etc r/proc r/sys r/dev r/tmp; cp "$(command -v busybox)" r/bin/busybox; cp "$here/net-init" r/init; cp "$here/net-dhcp" r/dhcp.sh; cp e1000.ko 8390.ko ne2k-pci.ko r/; chmod +x r/init r/dhcp.sh
    ( cd r; find . | cpio -o -H newc 2>/dev/null | gzip -9 ) > initrd-net; cp ubuntu.img ubuntu-net.img; mcopy -o -i ubuntu-net.img@@1M initrd-net ::/initrd; rm -rf r
fi
DISK=ubuntu-net.img MEGA=256 NET=1 NEWCARD=${NEWCARD:-1} LONG=${LONG:-300} bash "$here/run.sh" ${SECONDS_:-1700} "$W/ubuntu-net.img" </dev/null
