#!/bin/bash
# sound.sh FOLDER: real sound in a room: the Linux of Ubuntu, with Ubuntu's own drivers for the card (snd-intel8x0), exactly as its makers ship them, plays a row of numbers that never repeats, on a pretend PC (Bochs). What comes out of Mantle is compared with what went in, to the last bit (heard.c). In the same Linux it tries to record. Then a second room, which may not, and finds no card. "OK: sound" = good.
# It needs 10 to 20 minutes, because the pretend PC is slow. ONLYDISK=1: only make the disk (sound-real.py wants it, for a computer with a real Intel processor). Needs: what debian.sh needs, zstd, gcc.
set -e
here=$(cd "$(dirname "$0")" && pwd); W=$(realpath -m "$1"); mkdir -p "$W"; cd "$W"
if [ ! -f ubuntu-sound.img ]; then
    [ -f ubuntu.img ] || bash "$here/debian.sh" "$W"
    k=$(ls deb/linux-image*.deb | sed 's/.*linux-image-\([^_]*\)_.*/\1/; s/unsigned-//')
    if [ ! -f snd-intel8x0.ko ]; then
        ( mkdir -p mod; cd mod; [ -d x ] || { apt-get download "linux-modules-$k" "linux-modules-extra-$k" >/dev/null 2>&1; for d in *.deb; do dpkg-deb -x "$d" x; done; } )
        for m in soundcore core/snd core/snd-timer core/snd-pcm ac97_bus pci/ac97/snd-ac97-codec pci/snd-intel8x0; do zstd -dqf "mod/x/lib/modules/$k/kernel/sound/$m.ko.zst" -o "$(basename $m).ko"; done
    fi
    gcc -O2 -static -w "$here/sound-play.c" -lm -o sound-play
    rm -rf r; mkdir -p r/bin r/proc r/sys r/dev r/tmp; cp "$(command -v busybox)" r/bin/busybox; cp "$here/sound-init" r/init; cp sound-play *.ko r/; chmod +x r/init r/sound-play
    ( cd r; find . | cpio -o -H newc 2>/dev/null | gzip -9 ) > initrd-sound; cp ubuntu.img ubuntu-sound.img; mcopy -o -i ubuntu-sound.img@@1M initrd-sound ::/initrd; rm -rf r
fi
[ -n "$ONLYDISK" ] && exit
DISK=ubuntu-sound.img MEGA=256 HEAR=1 LONG=${LONG:-300} bash "$here/run.sh" ${SECONDS_:-1700} "$W/ubuntu-sound.img" </dev/null
