#!/bin/bash
# asus-seniors.sh: processors that aren't the Dell's: 2 MB lines that may not be run (W1), and the first fast store emptied before each way in (W6). "SENIORS9 1" = all good.
set -e
here=$(cd "$(dirname "$0")" && pwd); export W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; PACK=1 bash "$here/native.sh"; cd "$W"
sed 's/^int main(/int native_main(/; s/^    if(which==DO_TELL){/    if(pretend(which,a,b,c))return 0; &/; s/^u64 order(u64 which,u64 a,u64 b,u64 c)$/u64 pretend(u64,u64,u64,u64);\n&/' "$here/native.c" > native.c; cp "$here/pen.c" "$here/asus-seniors.c" .
gcc -g -O1 -std=gnu11 -w -fsanitize=address,undefined -fno-sanitize=alignment,shift,pointer-overflow -I. asus-seniors.c -o asus; ASAN_OPTIONS=detect_leaks=0 ./asus
