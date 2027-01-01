# desk.sh: test/part/desk.c with this folder's carapace/part.c. No pretend PC needed, a few seconds.
W=$(mktemp -d); D=$(cd "$(dirname "$0")/../.." && pwd)
sed 's/^u8 \*part_find()$/u8 *part_find_real()/' <(python3 "$D/test/tree.py" carapace/part.c) > $W/part.c && cc -w -O1 "-DPART=\"$W/part.c\"" -o $W/desk "$D/test/part/desk.c" && $W/desk; r=$?; rm -r $W; exit $r
