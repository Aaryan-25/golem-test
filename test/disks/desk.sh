# desk.sh [seeds]: tries mantle/drives/disk.c, big.c, back.c and keep.c on Linux, with a folder as the pendrive: disks of 20 GB in several files, and the power cut at every step. No pretend PC, about a minute. "DESK 1" = good.
set -e
W=$(mktemp -d /tmp/wdisk-desk.XXXX); trap 'rm -rf "$W"' EXIT; D=$(cd "$(dirname "$0")/../.." && pwd)
cd "$W"; python3 "$D/builder/pack.py" "$D" mantle.c "$W/all.c" tree
sed -i 's/^u64 ask(u64 list, u64 slot, u64 a, u64 b, u64 c, u64 d, u64 e, u64 f)$/u64 ask(u64 list, u64 slot, u64 a, u64 b, u64 c, u64 d, u64 e, u64 f); u64 ask_real(u64 list, u64 slot, u64 a, u64 b, u64 c, u64 d, u64 e, u64 f)/' "$W/all.c"
clang -std=gnu11 -O1 -ffreestanding -fno-builtin -fno-stack-protector -fno-pic -mno-sse -w -c "$W/all.c" -o "$W/all.o"; objcopy --prefix-symbols=g_ "$W/all.o"
T=$(grep -o "DO_TICKS = [0-9]*" "$D/mantle/chips/orders.c" | cut -d" " -f3)
clang -O1 -w -DTICKS=$T -fno-pie -no-pie -o "$W/desk" "$D/test/disks/desk.c" "$W/all.o"; mkdir "$W/pen"; "$W/desk" "$W/pen" "${1:-3}"
