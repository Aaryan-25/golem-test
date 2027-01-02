#!/bin/bash
# sound-linux.sh OUT: our small Linux (mantle/linux/make.sh) once more, with Linux's own driver for the sound card in it, and a first program that plays (sound-play.c). Only for sound-real.py: the one that Golem ships has no sound, and stays as it is. About 5 minutes. Needs what make.sh needs.
set -e
here=$(cd "$(dirname "$0")" && pwd); O=$(realpath -m "$1"); W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; cp -r "$here/../../mantle/linux" "$W/linux"; cd "$W/linux"; rm -f linux.bin
printf 'e SOUND\ne SND\ne SND_DRIVERS\ne SND_PCI\ne SND_INTEL8X0\ne SND_PROC_FS\n' >> switches.txt
gcc -O2 -static -w "$here/sound-play.c" -lm -o sound-play
cat > init <<'I'
#!/bin/busybox sh
/bin/busybox --install -s /bin
mount -t proc proc /proc; mount -t sysfs sys /sys; mount -t devtmpfs dev /dev 2>/dev/null
export PATH=/bin HOME=/ TERM=linux
all() { sleep 1; cat /proc/asound/cards; dmesg | grep -i intel8x0
if [ -c /dev/snd/pcmC0D0p ]; then sound-play; sound-play tone 2 440; else echo "NO SOUND CARD HERE"; fi
echo "SOUNDTEST IS OVER"; }
all 2>&1 | tee /dev/ttyS0; n=0; while true; do sleep 1; n=$((n+1)); echo "STILL HERE $n" >/dev/ttyS0; done
I
# (without its last piece: that one writes the new fingerprint into Golem)
sed -i '/^# Golem must know the new one/,$d; s|^file /bin/try .*|&\nfile /bin/sound-play '"$W"'/linux/sound-play 755 0 0|' make.sh
LINUX_WORK=${LINUX_WORK:-$W/work} bash make.sh "$O"
