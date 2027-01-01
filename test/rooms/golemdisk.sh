#!/bin/bash
# golemdisk.sh PENDRIVE OUT.img: make the disk of "mantle golem" from a folder that looks like Golem's pendrive, and check it (fsck.fat; every file compared; nothing there that may not be). Needs clang, dosfstools, mtools.
set -e
here=$(cd "$(dirname "$0")" && pwd); P=$(realpath "$1"); O=$(realpath -m "$2"); W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; cp "$here/golemdisk.c" "$W"; cd "$W"
python3 "$here/../../builder/pack.py" "$here/../.." mantle.c mantle_all.c tree
sed -i 's/^u8 \*read_file(/u8 *read_file_real(/; s/^u64 next_in(/u64 next_in_real(/; s/\bopen(who, 1, 0, 0)/h_open(who)/; s/\bopen(from, 1, 0, 0)/h_open(from)/; s/\bopen(folder_, 1, 0, 0)/h_open(folder_)/; s/\bclose(h)/h_close(h)/g; s/\brename(/rename_(/g; s/(\*firmware_function)(/__attribute__((sysv_abi)) &/' mantle_all.c
clang -DHOST -O1 -w -c golemdisk.c -o h.o; clang -O1 -fno-builtin -w -no-pie -o t golemdisk.c h.o; ./t "$P" "$O"; fsck.fat -vn "$O" | tail -4
mkdir out; mcopy -s -i "$O" ::/ out/; (cd out; find . -type f | sort) > a.txt; wc -l < a.txt; bad=0; while read f; do [ "$f" = ./EFI/BOOT/BOOTX64.EFI ] && continue; cmp "out/$f" "$P/$f" || bad=1; case "$f" in *.c|*/newest.efi) ;; *) echo "NOT ALLOWED: $f"; bad=1;; esac; done < a.txt
(cd "$P"; find . -name "*.c" | grep -E "^./(golem|needle|lantern|eye|spider|mantle|carapace|drivers)(/|.c)" | sort) > b.txt; grep '\.c$' a.txt | diff - b.txt | head && [ $bad = 0 ] && echo "OK: golem's disk"
