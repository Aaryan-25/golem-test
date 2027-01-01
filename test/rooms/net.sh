#!/bin/bash
# net.sh FOLDER: makes FOLDER/net.bin, a small Linux with a driver for the room's network card (NE2000), and tries mantle/web/net.c and mantle/web/log.c with it, about two minutes.
# In the room: an address, a name, pages, two at once, places that must be refused, 40 connections at once, and all of it again after a save. Outside: the pretend internet of world.c, which loses
# packets. Then a second room, which may not, and finds no card. Then nasty packets. "OK: net" twice = good. RUNS=5 net.sh FOLDER: the Linux part five times.
# The Linux is only for this test, and stays out of the repo. It's like mantle/linux/make.sh, with more switches; and since Linux only offers this old driver on 32-bit PCs, one line of its list of
# switches (Kconfig) is changed. Building it takes about five minutes, once.
set -e
here=$(cd "$(dirname "$0")" && pwd); W=$(realpath -m "$1"); mkdir -p "$W"
if [ ! -f "$W/net.bin" ]; then
    cd "$W"; cp "$here/net-init" init; cp "$here/net-dhcp" dhcp.sh; chmod +x init dhcp.sh
    printf 'dir /%s 755 0 0\n' bin etc proc sys dev tmp > files.txt
    printf 'nod /dev/console 600 0 0 c 5 1\nfile /bin/busybox /usr/bin/busybox 755 0 0\nfile /init %s/init 755 0 0\nfile /dhcp.sh %s/dhcp.sh 755 0 0\n' "$W" "$W" >> files.txt
    [ -d linux-source-6.8.0 ] || tar xf /usr/src/linux-source-6.8.0/linux-source-6.8.0.tar.bz2
    cd linux-source-6.8.0; sed -i 's/depends on (ISA || (Q40/depends on (X86 || ISA || (Q40/; s/select NETDEV_LEGACY_INIT if ISA/select NETDEV_LEGACY_INIT if X86/' drivers/net/ethernet/8390/Kconfig
    make -s tinyconfig; while read -r on what; do case "$on" in "#"*|"") ;; *) ./scripts/config "-$on" "$what";; esac; done < "$here/../../mantle/linux/switches.txt"
    for x in NET INET PACKET UNIX NETDEVICES ETHERNET NET_VENDOR_8390 NE2000 SYSCTL PROC_SYSCTL CMDLINE_BOOL; do ./scripts/config -e $x; done
    ./scripts/config --set-str SYSTEM_TRUSTED_KEYS "" --set-str LOCALVERSION "-room" --set-str INITRAMFS_SOURCE "$W/files.txt" --set-str CMDLINE "ether=10,0x300,eth0"
    make -s olddefconfig 2>/dev/null; make -s -j"$(nproc)" bzImage 2>/dev/null; cp arch/x86/boot/bzImage "$W/net.bin"; cd "$here"
fi
for i in $(seq ${RUNS:-1}); do NET=1 LONG=120 bash "$here/run.sh" 400 "$W/net.bin" </dev/null > "$W/run-$i.txt" 2>&1 || true; grep -a -E "^50c0c|^OK|stopped answering|STUMBLED|again:" "$W/run-$i.txt" || true; done
NET=2 ROOMS=${ROOMS:-20000} bash "$here/run.sh" 100 </dev/null | tail -5
