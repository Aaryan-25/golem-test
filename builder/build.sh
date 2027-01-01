#!/bin/sh
# build.sh: a note for the computer that builds Golem for update (GitHub's). On the laptop, Golem's own "build" does it.
#   build.sh OUTFOLDER   ->  golem.efi, needle.efi, lantern.efi, eye.efi, spider.efi and mantle.efi (what update fetches) and golem6.img (the pendrive image)
# Needs: clang, lld, python3, mtools, dosfstools, sfdisk.
set -eu
here=$(cd "$(dirname "$0")" && pwd); code=${CODE:-$here/..}; O=$1; mkdir -p "$O"; W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
for who in golem needle lantern eye spider mantle danger; do
    [ -f "$code/$who.c" ] || { [ $who = danger ] && continue; }      # (some tests only bring the six)
    # 1. All scripts of the program in one text, and that -> a program that the PC's firmware can start.
    python3 "$here/pack.py" "$code" "$who.c" "$W/$who.c" "$W/tree"
    #    (The extensions that come along behind Needle aren't part of it: see needle.c.)
    sed '/^\/\/#script needle\/own\//,$d' "$W/$who.c" > "$W/$who-only.c"
    clang -target x86_64-unknown-windows -std=gnu11 -O1 -ffreestanding -fno-builtin -fno-stack-protector -mno-stack-arg-probe -mno-sse \
        -Wall -Wextra -Werror -Wno-pointer-sign -c "$W/$who-only.c" -o "$W/$who.obj"
    lld-link -subsystem:efi_application -entry:efi_main -nodefaultlib -timestamp:0 -out:"$W/program" "$W/$who.obj"
    # 2. Put the scripts behind it, and the 32 bytes with the fingerprint (golem/code/programs.c says how it looks).
    python3 - "$W/program" "$W/$who.c" "$O/$who.efi" <<'PY'
import sys, struct
p, c = open(sys.argv[1], "rb").read(), open(sys.argv[2], "rb").read()
b = p + c + b"GOLEMEND" + struct.pack("<QQ", len(p), len(c))
h = 0xcbf29ce484222325
for x in b: h = (h ^ x) * 0x100000001b3 & 0xffffffffffffffff
open(sys.argv[3], "wb").write(b + struct.pack("<Q", h))
PY
done
# 3. The pendrive image: one FAT part called GOLEM6, which Windows can open too. (Its kind is "ordinary data": Windows hides start-up parts.)
F=$W/fat; mkdir -p "$F/EFI/BOOT" "$F/tasks" "$F/reports" "$F/update" "$F/golem" "$F/needle" "$F/lantern" "$F/eye" "$F/spider" "$F/mantle"
cp "$O/golem.efi" "$F/EFI/BOOT/BOOTX64.EFI"; cp "$O/needle.efi" "$F/needle/newest.efi"; cp "$O/lantern.efi" "$F/lantern/newest.efi"; cp "$O/eye.efi" "$F/eye/newest.efi"; cp "$O/spider.efi" "$F/spider/newest.efi"; cp "$O/mantle.efi" "$F/mantle/newest.efi"; cp -r "$W/tree/." "$F/"
# (the guides and the map, all in one text: update fetches it too)
mkdir -p "$F/guides"; python3 "$here/guidepack.py" "$O/guides.txt" "$code" || exit 1; cp "$O/guides.txt" "$F/guides/"
# (his dancing pig: a file of its own, lantern/avatar/pig.c)
if [ -f "$code/lantern/avatar/pig.bin" ]; then cp "$code/lantern/avatar/pig.bin" "$F/lantern/"; fi      # (some tests only bring the scripts)
printf '# The first task: a look at this PC. It changes nothing.\r\ninfo\r\nlist\r\nlist golem\r\n' > "$F/tasks/2026-12-23_first-look.txt"
truncate -s 64M "$W/part"; mkfs.fat -F 32 -s 1 -n GOLEM6 "$W/part" >/dev/null
MTOOLS_SKIP_CHECK=1 mcopy -s -i "$W/part" "$F"/* ::/
rm -f "$O/golem6.img"; truncate -s 66M "$O/golem6.img"
printf 'label: gpt\nstart=2048, size=131072, type=EBD0A0A2-B9E5-4433-87C0-68B6B72699C7, name="GOLEM6"\n' | sfdisk -q "$O/golem6.img"
dd if="$W/part" of="$O/golem6.img" bs=1M seek=1 conv=notrunc status=none
# 4. Danger mode's own pendrive: a folder to copy onto an empty one (FAT32). Never onto Golem's.
if [ -f "$O/danger.efi" ]; then D=$O/danger; rm -rf "$D"; mkdir -p "$D/EFI/BOOT" "$D/mantle/disks" "$D/mantle/rooms"; mv "$O/danger.efi" "$D/EFI/BOOT/BOOTX64.EFI"
[ -f "$code/mantle/linux/linux.bin" ] && cp "$code/mantle/linux/linux.bin" "$D/mantle/linux.bin"; fi
ls -l "$O"
