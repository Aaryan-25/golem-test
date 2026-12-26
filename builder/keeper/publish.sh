#!/bin/bash
# publish.sh "message": for KEEPER only. Pushes main, and only if GitHub has exactly this, builds it HERE and gives it to update (the branch "ready").
# Why here: GitHub's minutes were used up on 23 Dec 2026. It does the same as the job "give" in .github/workflows/golem.yml, only without a Release.
# Needs: clang, lld, mtools, dosfstools, fdisk, python3-cryptography.
# It never puts an older main over a newer one: what is given to update now says which commit it was made from ("from ..." in its message), and that one
# must be a part of what goes out. (Two KEEPERs, or a forgotten folder: the second one is refused, and pulls first.)
R=$(cd "$(dirname "$0")/../.." && pwd); cd "$R" || exit 1
# THE MUST RULE (his words, 24 Dec 2026): no update goes out without redoing the third stage: clean code, explained logic, true guides (guides/DEVELOPER.md, chapter 1).
python3 builder/guides.py --look || { echo "REFUSED: first redo the third stage"; exit 1; }
# THE GUARD (25 Dec 2026): Eye may not say anything false (test/eye.py says what is looked at)
python3 test/eye.py || { echo "REFUSED: Eye says something false"; exit 1; }
git add -A; git diff --cached --quiet || git commit -qm "$1"
for i in 1 2 3; do git push -q origin HEAD:main 2>/dev/null && break; git pull -q --no-rebase --no-edit || { echo "NOTES CLASH:"; git diff --name-only --diff-filter=U; exit 1; }; done
git fetch -q; [ "$(git rev-parse HEAD)" = "$(git rev-parse origin/main)" ] || { echo "NOT PUSHED"; exit 1; }
# newer: is what lies in "ready" (now at $READY) made from something that we don't have? Without "from" (older ones) only the version can be compared.
git fetch -q origin '+refs/heads/ready:refs/remotes/origin/ready'      # (some copies don't fetch this branch by themselves)
v=$(grep -o 'VERSION = [0-9]*' golem.c | grep -o '[0-9]*'); READY=$(git rev-parse -q --verify origin/ready); there=$(git log -1 --format=%s origin/ready 2>/dev/null)
from=$(sed -n 's/.*, from \([0-9a-f]\{40\}\).*/\1/p' <<<"$there"); had=$(sed -n 's/.*version \([0-9]*\).*/\1/p' <<<"$there")
if [ -n "$from" ]; then git merge-base --is-ancestor "$from" HEAD 2>/dev/null || { echo "REFUSED: update gives out something newer (Golem $had, from ${from:0:7}), and it isn't in this main. Pull first."; exit 1; }
elif [ -n "$had" ] && [ "$v" -lt "$had" ]; then echo "REFUSED: update gives out Golem $had, and this is only $v. Pull first."; exit 1; fi
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; git clone -q "$R" "$W/code" && cd "$W/code" && git checkout -q "$(git -C "$R" rev-parse HEAD)" || exit 1
sh builder/build.sh "$W/out" >"$W/log" 2>&1 || { echo "BUILD FAILED"; tail -20 "$W/log"; exit 1; }
python3 test/compiler.py >"$W/log" 2>&1 || { echo "GOLEM'S OWN COMPILER SAYS NO"; tail -8 "$W/log"; exit 1; }
P="golem needle lantern eye spider mantle"; mkdir "$W/ready"; for w in $P; do cp "$W/out/$w.efi" "$W/ready/"; done; cp "$W/out/guides.txt" lantern/avatar/pig.bin "$W/ready/"
python3 -c 'import sys
for w in sys.argv[2:]: print("%016x" % int.from_bytes(open(sys.argv[1] + "/" + w + ".efi", "rb").read()[-8:], "little"))
print(open(sys.argv[1] + "/guides.txt", "rb").read()[-17:].decode().strip())' "$W/out" $P > "$W/ready/fingerprint.txt"      # (the seventh line: the guides)
git log -12 --format='* %s' -- golem.c needle.c lantern.c eye.c spider.c mantle.c golem carapace drivers needle lantern eye spider mantle > "$W/ready/changes.txt"
H=$(git rev-parse HEAD); cd "$W/ready" && git init -q -b ready && git add -A && git -c user.name=golem -c user.email=golem@users.noreply.github.com commit -qm "golem 6, version $v, built by KEEPER, from $H"
git push -q --force-with-lease="ready:$READY" "$(git -C "$R" remote get-url origin)" ready || { echo "ready NOT PUSHED (did somebody else publish meanwhile?)"; exit 1; }
cd "$R"; git fetch -q; echo "published: Golem $v from $(git log -1 --format=%h), $(git log origin/ready -1 --format='%ad' --date=iso)"; cat "$W/ready/fingerprint.txt" | tr '\n' ' '; echo
