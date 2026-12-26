#!/bin/bash
# disks.sh FOLDER: makes disks with starters that others wrote, to see if Golem is a good BIOS for them: syslinux.img, grub.img, memtest.img (GRUB, then Memtest86+), floppy.img (SYSLINUX on a 1.44 MB floppy, no system).
# Needs: syslinux mtools dosfstools grub-pc-bin grub-common memtest86+ fdisk
set -e
here=$(cd "$(dirname "$0")" && pwd); L=$here/../../mantle/linux/linux.bin; O=$(realpath -m "$1"); mkdir -p "$O"; cd "$O"; A="console=ttyS0 console=tty0 i8042.noaux"
truncate -s 0 syslinux.img; truncate -s 8M syslinux.img; mkfs.fat -F 16 -s 1 syslinux.img >/dev/null; mcopy -i syslinux.img "$L" ::/vmlinuz
printf 'DEFAULT linux\nPROMPT 1\nTIMEOUT 20\nLABEL linux\n  KERNEL vmlinuz\n  APPEND %s\n' "$A" > s.cfg; mcopy -i syslinux.img s.cfg ::/syslinux.cfg; syslinux --install syslinux.img
truncate -s 0 floppy.img; truncate -s 1474560 floppy.img; mkfs.fat -F 12 floppy.img >/dev/null; printf 'PROMPT 1\nDEFAULT nothing\n' > f.cfg; mcopy -i floppy.img f.cfg ::/syslinux.cfg; syslinux --install floppy.img
grub() {   # grub NAME "menu": a disk with one FAT part, GRUB's first piece in sector 0 and the rest right behind it
    truncate -s 0 $1.img; truncate -s 12M $1.img; printf 'label: dos\nstart=2048, type=6, bootable\n' | sfdisk -q $1.img
    truncate -s 0 part.img; truncate -s 11M part.img; mkfs.fat -F 16 -s 1 part.img >/dev/null; mmd -i part.img ::/boot ::/boot/grub; printf '%s\n' "$2" > g.cfg; mcopy -i part.img g.cfg ::/boot/grub/grub.cfg; mcopy -i part.img "$L" ::/linux.bin; mcopy -i part.img /boot/memtest86+ia32.bin ::/memtest.bin
    dd if=part.img of=$1.img bs=1M seek=1 conv=notrunc status=none
    grub-mkimage -O i386-pc -o core.img -p '(hd0,msdos1)/boot/grub' biosdisk part_msdos fat linux linux16 normal echo sleep
    python3 - $1.img <<'P'
import sys,struct
d=open(sys.argv[1],'r+b'); m=bytearray(open('/usr/lib/grub/i386-pc/boot.img','rb').read()); old=d.read(512); m[440:512]=old[440:512]; c=bytearray(open('core.img','rb').read()); c+=bytes(-len(c)%512)
struct.pack_into('<Q',m,0x5c,1); m[0x66:0x68]=b'\x90\x90'; struct.pack_into('<QHH',c,500,2,len(c)//512-1,0x820); assert len(c)<2047*512
d.seek(0); d.write(m+c)
P
}
grub grub "set timeout=2
menuentry 'Linux' { linux /linux.bin $A
}"
grub memtest "set timeout=0
menuentry 'Memtest' { linux /memtest.bin
}"
rm -f part.img core.img *.cfg; ls -l "$O"
