#!/bin/bash
# decode.sh: does Mantle do an order exactly as the processor does (mantle/chips/steps.c)? Random orders, some seconds. Needs clang on a 64-bit Linux.
set -e
here=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; cp "$here/decode.c" "$W"; cd "$W"
python3 "$here/../../builder/pack.py" "$here/../.." mantle.c mantle_all.c tree
clang -O1 -fno-builtin -w -no-pie -o t decode.c; timeout 120 ./t
