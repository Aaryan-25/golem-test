#!/bin/bash
# native-get.sh SEED ROUNDS: "mantle get" with memory guards on, against a GitHub that sends anything (native-get.c).
set -e
here=$(cd "$(dirname "$0")" && pwd); W=${W:-/tmp/native-get}; mkdir -p "$W"; cd "$W"
python3 "$here/../../builder/pack.py" "$here/../.." golem.c golem_all.c tree; sed -i 's/^u64 github(u8 \*way/static u64 github_real(u8 *way/; s/^typedef unsigned char u8;/&\nu64 github(u8 *way, u8 *repo, u8 *path, u8 *kind, u8 *send, u64 n);/' golem_all.c
gcc -g -O1 -std=gnu11 -w -fsanitize=address,undefined -fno-sanitize=alignment,shift,pointer-overflow -fno-sanitize-recover=undefined -I. -I"$here" "$here/native-get.c" -o native
ASAN_OPTIONS=detect_leaks=0:quarantine_size_mb=64 ./native "${1:-1}" "${2:-200}" $3
