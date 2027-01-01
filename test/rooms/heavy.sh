#!/bin/bash
# heavy.sh FOLDER: makes heavy.img, a disk of 500 MB with an ordinary Ubuntu 24.04 on it, from Ubuntu's own packages: GRUB, their kernel with its drivers, systemd, and a few programs that show what a room can do:
# links2 and w3m (browsers), fbi (pictures), less, nano. The programs are as their makers ship them, without the handbooks and the drivers for 3D chips; only a few settings are written (network, "log in by itself", the start). ("Unopened packages": nothing of them goes into the repo.)
# Then:  bash test/rooms/run.sh 900 FOLDER/heavy.img   with   DISK=heavy.img MEGA=256 HEAVY="up 400|shot"      (run.sh says what the steps mean)
# Needs: root, debootstrap, e2fsprogs, grub-pc-bin, fdisk, python3, and 2 GB of space. The first time takes about 5 minutes, later runs one.
set -e
O=$(realpath -m "$1"); mkdir -p "$O"; cd "$O"; K=$(apt-cache depends linux-image-virtual | sed -n 's/.*Depends: linux-image-\([0-9].*\)/\1/p' | head -1)
[ -e root/etc/debian_version ] || debootstrap --variant=minbase --components=main,universe --include=systemd,systemd-sysv,udev,kmod,links2,links,w3m,iproute2,dhcpcd-base,gpm,fbi,fbset,less,nano noble "$O/root" http://archive.ubuntu.com/ubuntu
if [ ! -e "deb/x/boot/vmlinuz-$K" ]; then rm -rf deb; mkdir -p deb; ( cd deb; apt-get download "linux-image-$K" "linux-modules-$K" >/dev/null 2>&1; for d in *.deb; do dpkg-deb -x "$d" x; done ); fi
# our copy: without the store of packages and the handbooks. Then the kernel, and the settings
rm -rf disk; cp -a root disk; rm -rf disk/var/cache/apt/archives disk/var/lib/apt/lists disk/usr/share/doc disk/usr/share/man disk/dev; mkdir disk/dev
rm -rf disk/usr/lib/x86_64-linux-gnu/dri disk/usr/lib/x86_64-linux-gnu/libLLVM*      # (150 MB for 3D chips, which a room hasn't got)
mkdir -p disk/var/cache/apt/archives/partial disk/var/lib/apt/lists/partial disk/boot/grub; M=disk/usr; [ -L disk/lib ] || M=disk; cp -r deb/x/lib/modules "$M/lib/"; cp "deb/x/boot/vmlinuz-$K" disk/boot/vmlinuz; depmod -b "$O/$M" "$K" 2>/dev/null || chroot disk depmod "$K"
echo room > disk/etc/hostname; echo '/dev/sda1 / ext4 defaults 0 1' > disk/etc/fstab; rm -f disk/etc/resolv.conf; echo 'nameserver 10.0.2.1' > disk/etc/resolv.conf
mkdir -p disk/etc/systemd/network disk/etc/systemd/system/getty@tty1.service.d disk/etc/systemd/system/multi-user.target.wants
printf '[Match]\nName=en* eth*\n[Network]\nDHCP=yes\n' > disk/etc/systemd/network/10-card.network; ln -sf /usr/lib/systemd/system/systemd-networkd.service disk/etc/systemd/system/multi-user.target.wants/
printf '[Service]\nExecStart=\nExecStart=-/sbin/agetty --autologin root --noclear %%I linux\n' > disk/etc/systemd/system/getty@tty1.service.d/room.conf
rm -f disk/etc/systemd/system/multi-user.target.wants/gpm.service; cat >> disk/root/.bashrc <<'I'
[ "$(tty)" = /dev/tty1 ] && { echo "LINUX IS UP, after $(cut -d' ' -f1 /proc/uptime) seconds" >/dev/ttyS0; PS1='room# '; }
I
# two pictures to look at, painted here
python3 - disk/root <<'P'
import sys,zlib,struct,math
def png(name,w,h,f):
    rows=b''.join(b'\0'+bytes(c for x in range(w) for c in f(x,y)) for y in range(h)); part=lambda k,b: struct.pack('>I',len(b))+k+b+struct.pack('>I',zlib.crc32(k+b))
    open(name,'wb').write(b'\x89PNG\r\n\x1a\n'+part(b'IHDR',struct.pack('>IIBBBBB',w,h,8,2,0,0,0))+part(b'IDAT',zlib.compress(rows,9))+part(b'IEND',b''))
png(sys.argv[1]+'/sun.png',320,200,lambda x,y:(255,220,60) if (x-240)**2+(y-60)**2<1500 else ((40,60+y//2,160+y//3) if y<140+10*math.sin(x/25) else (30,120-y//4,40)))
P
printf 'set timeout=0\nset gfxpayload=1024x768x32\ninsmod vbe\nmenuentry Ubuntu { linux /boot/vmlinuz root=/dev/sda1 rw console=ttyS0 console=tty0 quiet systemd.show_status=0 }\n' > disk/boot/grub/grub.cfg
truncate -s 0 heavy.img part.img; truncate -s 500M heavy.img; printf 'label: dos\nstart=2048, type=83, bootable\n' | sfdisk -q heavy.img
truncate -s 499M part.img; mkfs.ext4 -q -m 0 -O ^metadata_csum_seed,^orphan_file -d disk part.img; dd if=part.img of=heavy.img bs=1M seek=1 conv=notrunc status=none
grub-mkimage -O i386-pc -o core.img -p '(hd0,msdos1)/boot/grub' biosdisk part_msdos ext2 linux normal echo vbe video all_video
python3 - heavy.img <<'P'
import sys,struct
d=open(sys.argv[1],'r+b'); m=bytearray(open('/usr/lib/grub/i386-pc/boot.img','rb').read()); old=d.read(512); m[440:512]=old[440:512]; c=bytearray(open('core.img','rb').read()); c+=bytes(-len(c)%512)
struct.pack_into('<Q',m,0x5c,1); m[0x66:0x68]=b'\x90\x90'; struct.pack_into('<QHH',c,500,2,len(c)//512-1,0x820); assert len(c)<2047*512
d.seek(0); d.write(m+c)
P
du -sh disk; rm -rf part.img core.img disk; ls -l heavy.img
