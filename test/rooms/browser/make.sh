#!/bin/bash
# make.sh FOLDER: makes browser.img, a disk with a small Linux that comes up straight into a browser with pictures and a mouse (NetSurf). It's for a room of 512 MB with a BIOS:
#   Lantern: ROOMS, BROWSER.     Here: DISK=browser.img MEGA=512 NET=1 HEAVY="up 200|shot" PIC=out bash test/rooms/run.sh 900 FOLDER/browser.img
# UNOPENED PACKAGES: the programs are Ubuntu 24.04's own, as their makers ship them, and Linux is built from Ubuntu's source, unchanged: only its switches are chosen (switches.txt). Ours are init, dhcp, the
# settings and the first page, beside this file. Nothing of the packages goes into the repo; packages.txt in FOLDER says which versions went in, and "apt-get source" has their sources.
# HOW IT GETS SMALL: nobody needs all of the packages. So first all of them are unpacked, and then only the programs that run here are taken, each library they ask for, and the files they read.
# THE DISK: a first part of a few MB with GRUB's words and Linux, and a second one with everything else, squeezed (squashfs). Nobody can write on that.
# Needs: apt-get, squashfs-tools, e2fsprogs, grub-pc-bin, fdisk, python3, gcc make flex bison bc libelf-dev zstd, linux-source-6.8.0. No root rights but for Linux's own ld.so. About ten minutes the first time, later one.
set -e
here=$(cd "$(dirname "$0")" && pwd); O=$(realpath -m "$1"); mkdir -p "$O/debs/partial"; cd "$O"; L=usr/lib/x86_64-linux-gnu

# 1. Linux
if [ ! -f vmlinuz ]; then
    [ -d linux-source-6.8.0 ] || tar xf /usr/src/linux-source-6.8.0/linux-source-6.8.0.tar.bz2
    ( cd linux-source-6.8.0; make -s tinyconfig
      while read -r on what; do case "$on" in "#"*|"") ;; *) ./scripts/config "-$on" "$what";; esac; done < "$here/switches.txt"
      ./scripts/config --set-str SYSTEM_TRUSTED_KEYS "" --set-str LOCALVERSION "-room"; make -s olddefconfig
      export KBUILD_BUILD_TIMESTAMP="2026-12-24" KBUILD_BUILD_USER=golem KBUILD_BUILD_HOST=room; make -s -j"$(nproc)" bzImage; cp arch/x86/boot/bzImage ../vmlinuz )
fi

# 2. The packages, as for a PC that has nothing yet
if [ ! -d all ]; then
    : > status; apt-get -o Dir::State::status="$O/status" -o Dir::Cache::archives="$O/debs" -o Debug::NoLocking=1 -o APT::Install-Recommends=false -y -d install \
        netsurf-gtk librsvg2-common xserver-xorg-core xserver-xorg-input-evdev x11-xkb-utils xkb-data matchbox-window-manager fonts-dejavu-core fonts-liberation fonts-lohit-deva ca-certificates busybox-static libc-bin > apt.txt 2>&1
    mkdir all.new; for d in debs/*.deb; do dpkg-deb -x "$d" all.new 2>/dev/null; done; for d in debs/*.deb; do dpkg-deb -W "$d"; done > packages.txt; mv all.new all
fi

# 3. What is needed of them
rm -rf root; mkdir -p root/{bin,dev,etc,proc,sys,tmp,run,root,usr/bin,usr/share/room,"$L"}; ln -s usr/lib root/lib; ln -s usr/lib64 root/lib64; mkdir root/usr/lib64; A=all
take() { for f in "$@"; do for g in $A/$f; do [ -e "$g" ] || { echo "not there: $f"; exit 1; }; mkdir -p "root/$(dirname "${g#$A/}")"; cp -a "$g" "root/$(dirname "${g#$A/}")/"; done; done; }
take usr/bin/netsurf-gtk usr/bin/xkbcomp usr/lib/xorg/Xorg usr/lib/xorg/modules/libshadow.so usr/lib/xorg/modules/drivers/modesetting_drv.so usr/lib/xorg/modules/input/evdev_drv.so usr/bin/matchbox-window-manager
take "$L/gdk-pixbuf-2.0/2.10.0/loaders/"'*svg*' "$L"/gdk-pixbuf-2.0/gdk-pixbuf-query-loaders usr/bin/fc-cache
take usr/share/X11/xkb usr/share/netsurf usr/share/fontconfig usr/share/icons/Adwaita/index.theme usr/share/icons/Adwaita/symbolic usr/share/icons/hicolor/index.theme usr/share/mime usr/share/glib-2.0/schemas usr/share/themes/Default etc/fonts usr/lib/locale/C.utf8
take "$L/gconv/gconv-modules*" "$L/gconv/ISO8859*" "$L/gconv/CP125*" "$L/gconv/UTF-*" "$L"/gconv/{KOI8-R,KOI8-U,EUC-JP,SJIS,CP932,EUC-KR,UHC,GBK,GB18030,EUC-CN,BIG5,BIG5HKSCS,ISO-2022-JP,libJIS,libJISX0213,libKSC,libGB,libCNS,libISOIR165}.so      # (the many ways to write letters as numbers: an old page may use any)
take usr/share/fonts/truetype/{liberation,lohit-devanagari} usr/share/fonts/truetype/dejavu/DejaVuSans{,-Bold}.ttf      # (DejaVu: for the letters the others haven't got)
take usr/share/icons/Adwaita/cursors/{default,left_ptr,pointer,hand2,text,xterm,crosshair,help,move,watch,col-resize,row-resize,n-resize,s-resize,e-resize,w-resize,ne-resize,nw-resize,se-resize,sw-resize,sb_h_double_arrow,sb_v_double_arrow}
rm -rf root/usr/share/icons/Adwaita/cursors/watch; ln -s default root/usr/share/icons/Adwaita/cursors/watch; ln -s default root/usr/share/icons/Adwaita/cursors/progress; ln -s default root/usr/share/icons/Adwaita/cursors/wait      # (the turning ones are 4 MB each, and each turn would be a new picture)
rm -f root/usr/lib/xorg/protocol.txt; rm -rf root/usr/share/netsurf/{de,fr,it,ja,nl,zh_CN}; cp "$(find $A -name busybox -type f | head -1)" root/bin/busybox
for f in $(root/bin/busybox --list); do [ "$f" = busybox ] || ln -sf busybox "root/bin/$f"; done; ln -sf ../lib/xorg/Xorg root/usr/bin/Xorg
# each library that they ask for, and that those ask for: Linux's own loader tells which
loader=$(realpath "$A/$L/ld-linux-x86-64.so.2")
find root -type f \( -name '*.so*' -o -perm -u+x \) | grep -v -e busybox -e /gconv/ | while read -r f; do head -c4 "$f" | grep -q ELF && "$loader" --library-path "$O/$A/$L" --list "$f"; done 2>/dev/null | sed -n 's/.*=> \(\/[^ ]*\) .*/\1/p' | sort -u > libs.txt
if grep -v "^$O/all/" libs.txt; then echo "these libraries came from this computer, not from the packages"; exit 1; fi
while read -r f; do cp -L "$f" "root/$L/$(basename "$f")"; done < libs.txt; cp "$loader" root/usr/lib64/ld-linux-x86-64.so.2
for f in $(find $A/$L -maxdepth 1 -name 'libnss_*.so.2'); do case $f in *files*|*dns*) cp -L "$f" root/$L/;; esac; done

# 4. Lists that packages make when they're installed: letters, pictures, kinds of files, settings
rm -f root/etc/fonts/conf.d/*; for f in 10-hinting-slight 10-yes-antialias 11-lcdfilter-default 30-metric-aliases 45-generic 45-latin 49-sansserif 60-generic 60-latin 65-nonlatin 80-delicious 90-synthetic; do [ -f root/usr/share/fontconfig/conf.avail/$f.conf ] && ln -s ../../../usr/share/fontconfig/conf.avail/$f.conf root/etc/fonts/conf.d/; done
printf '/usr/lib/x86_64-linux-gnu\n' > root/etc/ld.so.conf; cp $A/usr/sbin/ldconfig* root/tmp/ 2>/dev/null || cp $A/sbin/ldconfig* root/tmp/; for f in root/tmp/ldconfig.real root/tmp/ldconfig; do [ -f $f ] && head -c4 $f | grep -q ELF && { $f -r root; break; }; done; rm -f root/tmp/*
chroot root /$L/gdk-pixbuf-2.0/gdk-pixbuf-query-loaders > loaders.cache; cp loaders.cache root/$L/gdk-pixbuf-2.0/2.10.0/
for f in glib-compile-schemas:usr/share/glib-2.0/schemas update-mime-database:usr/share/mime; do p=$(find $A/usr -name "${f%%:*}" -type f | head -1); [ -n "$p" ] || p=$(command -v "${f%%:*}"); [ -n "$p" ] && "$loader" --library-path "$O/$A/$L" "$p" "root/${f#*:}" >/dev/null 2>&1 || echo "not made: $f"; done
find root/usr/share/mime -mindepth 1 -maxdepth 1 ! -name mime.cache -exec rm -rf {} +; find root/usr/share/glib-2.0/schemas -name '*.xml' -delete
rm -rf root/usr/share/X11/xkb/compiled; ln -s /tmp root/usr/share/X11/xkb/compiled
printf 'root:x:0:0:root:/tmp/home:/bin/sh\n' > root/etc/passwd; printf 'root:x:0:\n' > root/etc/group; printf 'hosts: files dns\npasswd: files\ngroup: files\n' > root/etc/nsswitch.conf; printf '127.0.0.1 localhost room\n' > root/etc/hosts
ln -s /tmp/resolv.conf root/etc/resolv.conf; rm -f root/usr/share/netsurf/ca-bundle.txt; find $A/usr/share/ca-certificates/mozilla -name '*.crt' | sort | xargs cat > root/usr/share/room/ca-bundle.crt; ln -s ../room/ca-bundle.crt root/usr/share/netsurf/ca-bundle.txt
mkdir -p root/var; ln -s /tmp root/var/tmp; ln -s /tmp root/var/lib; ln -s /run root/var/run; ln -s /tmp/cache root/var/cache
chroot root /usr/bin/fc-cache -s >/dev/null 2>&1 || true
cp "$here"/{Choices,xorg.conf,home.html,offline.html,nocard.html} root/usr/share/room/; install -m 755 "$here/dhcp" root/usr/share/room/dhcp; install -m 755 "$here/init" root/init
rm -rf root/$L/gdk-pixbuf-2.0/gdk-pixbuf-query-loaders root/usr/bin/fc-cache; find root -name '*.a' -delete; du -sm root; find root -type f -size +3M -printf '%s %p\n' | sort -rn

# 5. The disk: GRUB in front, a small part with Linux, and the squeezed part
rm -f squeezed; mksquashfs root squeezed -noappend -all-root -no-xattrs ${SQUEEZE:--comp zstd -Xcompression-level 22 -b 262144} -quiet -no-progress
rm -rf boot; mkdir -p boot/boot/grub; cp vmlinuz boot/boot/
printf 'set timeout=0\nset gfxpayload=1024x768x32\ninsmod vbe\nmenuentry Browser { linux /boot/vmlinuz root=/dev/sda2 ro init=/init console=ttyS0 console=tty0 quiet loglevel=2 vt.global_cursor_default=0 %s }\n' "$WORDS" > boot/boot/grub/grub.cfg
one=$(( ($(du -sm boot | cut -f1) + 2) )); two=$(( ($(stat -c %s squeezed) + 1048575) / 1048576 )); rm -f browser.img part.img; truncate -s $((1 + one + two))M browser.img; truncate -s ${one}M part.img
printf 'label: dos\nstart=2048, size=%d, type=83, bootable\nstart=%d, type=83\n' $((one * 2048)) $(((1 + one) * 2048)) | sfdisk -q browser.img
mkfs.ext2 -q -m 0 -d boot part.img; dd if=part.img of=browser.img bs=1M seek=1 conv=notrunc status=none; dd if=squeezed of=browser.img bs=1M seek=$((1 + one)) conv=notrunc status=none
grub-mkimage -O i386-pc -o core.img -p '(hd0,msdos1)/boot/grub' biosdisk part_msdos ext2 linux normal echo vbe video all_video
python3 - browser.img <<'P'
import sys,struct
d=open(sys.argv[1],'r+b'); m=bytearray(open('/usr/lib/grub/i386-pc/boot.img','rb').read()); old=d.read(512); m[440:512]=old[440:512]; c=bytearray(open('core.img','rb').read()); c+=bytes(-len(c)%512)
struct.pack_into('<Q',m,0x5c,1); m[0x66:0x68]=b'\x90\x90'; struct.pack_into('<QHH',c,500,2,len(c)//512-1,0x820); assert len(c)<2047*512
d.seek(0); d.write(m+c)
P
rm -f part.img core.img; ls -l squeezed browser.img
