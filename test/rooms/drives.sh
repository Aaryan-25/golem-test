#!/bin/bash
# drives.sh FOLDER KERNEL: makes ata.img (GRUB; a FAT part with the kernel, an ext2 part with a file) and cd.iso (GRUB, the same kernel, a file). KERNEL: a Linux with drivers for old IDE disks and CDs.
# Then: DISK=ata.img DISKS=ata test/rooms/run.sh 300 ata.img; the same with DISKS=shared; DISK=cd.iso DISKS=cd test/rooms/run.sh 300 cd.iso. Without images: DISKS=chip and DISKS=saves test/rooms/run.sh 60. (test/rooms/drives.c is what they do.)
# Needs: grub-pc-bin grub-common mtools dosfstools e2fsprogs xorriso fdisk python3
set -e
O=$(realpath -m "$1"); L=$(realpath "$2"); mkdir -p "$O"; cd "$O"; A="console=ttyS0 console=tty0 i8042.noaux"; rm -rf ata.img p1 p2 e cd; mkdir e cd
truncate -s 14M ata.img; printf 'label: dos\nstart=2048, size=16384, type=6, bootable\nstart=18432, type=83\n' | sfdisk -q ata.img
truncate -s 8M p1; mkfs.fat -F 16 -s 1 p1 >/dev/null; mmd -i p1 ::/boot ::/boot/grub; printf 'set timeout=0\nmenuentry L { linux /linux.bin %s\n}\n' "$A" > g.cfg; mcopy -i p1 g.cfg ::/boot/grub/grub.cfg; mcopy -i p1 "$L" ::/linux.bin
echo "old words" > e/hello.txt; seq 1 40000 > e/many.txt; md5sum e/many.txt | cut -c1-32 > e/sum.txt; truncate -s 5M p2; mke2fs -q -t ext2 -b 1024 -d e p2
dd if=p1 of=ata.img bs=1M seek=1 conv=notrunc status=none; dd if=p2 of=ata.img bs=512 seek=18432 conv=notrunc status=none
grub-mkimage -O i386-pc -o core.img -p '(hd0,msdos1)/boot/grub' biosdisk part_msdos fat linux normal echo sleep
python3 - ata.img <<'P'
import sys,struct
d=open(sys.argv[1],'r+b'); m=bytearray(open('/usr/lib/grub/i386-pc/boot.img','rb').read()); old=d.read(512); m[440:512]=old[440:512]; c=bytearray(open('core.img','rb').read()); c+=bytes(-len(c)%512)
struct.pack_into('<Q',m,0x5c,1); m[0x66:0x68]=b'\x90\x90'; struct.pack_into('<QHH',c,500,2,len(c)//512-1,0x820); assert len(c)<2047*512
d.seek(0); d.write(m+c)
P
mkdir -p cd/boot/grub; cp "$L" cd/linux.bin; cp e/*.txt cd/; cp g.cfg cd/boot/grub/grub.cfg
grub-mkimage -O i386-pc-eltorito -o cd/boot/grub/e.img -p /boot/grub biosdisk iso9660 linux normal echo sleep
xorriso -as mkisofs -quiet -R -b boot/grub/e.img -no-emul-boot -boot-load-size 4 -boot-info-table -o cd.iso cd 2>/dev/null
rm -rf p1 p2 e cd g.cfg core.img; ls -l "$O"
