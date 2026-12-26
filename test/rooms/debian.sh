#!/bin/bash
# debian.sh FOLDER: makes ubuntu.img and ubuntu-old.img: a disk with GRUB, the ordinary Linux of Ubuntu exactly as its makers ship it, and a small first program (busybox).
# ubuntu.img lets it find everything by itself (ACPI, APIC); ubuntu-old.img tells it not to look for those. Both are far too big for a room of 64 MB:
#   DISK=ubuntu.img LONG=60 MEGA=256 bash test/rooms/run.sh 580 FOLDER/ubuntu.img </dev/null
# Needs: apt-get, busybox-static, cpio, gzip, mtools, dosfstools, fdisk, grub-pc-bin, python3. ("Unopened packages": nothing of them goes into the repo.)
set -e
O=$(realpath -m "$1"); mkdir -p "$O"; cd "$O"
if [ ! -f vmlinuz ]; then
    k=$(apt-cache depends linux-image-virtual | sed -n 's/.*Depends: \(linux-image-[0-9].*\)/\1/p' | head -1); mkdir -p deb; ( cd deb; apt-get download "$k" >/dev/null 2>&1; dpkg-deb -x linux-image-*.deb x ); cp deb/x/boot/vmlinuz-* vmlinuz
fi
rm -rf r; mkdir -p r/bin r/proc r/sys r/dev r/tmp; cp "$(command -v busybox)" r/bin/busybox
cat > r/init <<'I'
#!/bin/busybox sh
/bin/busybox --install -s /bin; export PATH=/bin HOME=/ TERM=linux PS1='room# '
mount -t proc proc /proc; mount -t sysfs sys /sys; mount -t devtmpfs dev /dev 2>/dev/null
echo; echo "This is Linux $(uname -r), as Ubuntu ships it, in a room of Golem's."; cat /sys/devices/system/clocksource/clocksource0/current_clocksource; grep -E "timer|i8042|acpi" /proc/interrupts; free -m | head -2
echo "LINUX IS UP" >/dev/ttyS0
while true; do setsid cttyhack sh; done
I
# (ISOFS=1: it also gets Ubuntu's own driver for the names on a CD, for "give" in HEAVY: a file for a room that waits)
if [ -n "$ISOFS" ]; then
    [ -f isofs.ko ] || { k=$(ls deb/linux-image*.deb | sed 's/.*linux-image-\([^_]*\)_.*/\1/; s/unsigned-//'); ( cd deb; apt-get download "linux-modules-$k" >/dev/null 2>&1; dpkg-deb -x linux-modules-*.deb m ); zstd -dqf deb/m/lib/modules/*/kernel/fs/isofs/isofs.ko.zst -o isofs.ko; }
    cp isofs.ko r/; mkdir r/cd; sed -i 's|^echo; echo "This|insmod /isofs.ko; echo; echo "This|' r/init
fi
chmod +x r/init; ( cd r; find . | cpio -o -H newc 2>/dev/null | gzip -9 ) > initrd
make() {   # make NAME "more words"
    truncate -s 0 $1.img; truncate -s 24M $1.img; printf 'label: dos\nstart=2048, type=6, bootable\n' | sfdisk -q $1.img
    truncate -s 0 part.img; truncate -s 23M part.img; mkfs.fat -F 16 -s 4 part.img >/dev/null; mmd -i part.img ::/boot ::/boot/grub
    printf 'set timeout=0\nmenuentry Ubuntu { linux /vmlinuz console=ttyS0 console=tty0 earlyprintk=serial %s\n initrd /initrd\n}\n' "$2" > g.cfg
    mcopy -i part.img g.cfg ::/boot/grub/grub.cfg; mcopy -i part.img vmlinuz initrd ::/
    dd if=part.img of=$1.img bs=1M seek=1 conv=notrunc status=none
    grub-mkimage -O i386-pc -o core.img -p '(hd0,msdos1)/boot/grub' biosdisk part_msdos fat linux normal echo sleep
    python3 - $1.img <<'P'
import sys,struct
d=open(sys.argv[1],'r+b'); m=bytearray(open('/usr/lib/grub/i386-pc/boot.img','rb').read()); old=d.read(512); m[440:512]=old[440:512]; c=bytearray(open('core.img','rb').read()); c+=bytes(-len(c)%512)
struct.pack_into('<Q',m,0x5c,1); m[0x66:0x68]=b'\x90\x90'; struct.pack_into('<QHH',c,500,2,len(c)//512-1,0x820); assert len(c)<2047*512
d.seek(0); d.write(m+c)
P
}
make ubuntu ""
make ubuntu-old "nolapic noapic acpi=off"
make ubuntu-keys "console=tty0"      # (this one listens to the keyboard: for DISKS=big, test/rooms/drives.c)
rm -rf part.img core.img g.cfg r; ls -l "$O"
