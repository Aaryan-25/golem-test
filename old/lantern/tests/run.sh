#!/bin/sh
# tests/run.sh: Lantern on a virtual screen (no real screen or GPU needed), with pictures of each step in shots/.
# Needs: a build in build/ (meson setup build && ninja -C build), grim, foot.
set -u
here=$(cd "$(dirname "$0")/.." && pwd)
mkdir -p "$here/shots"
export XDG_RUNTIME_DIR=$(mktemp -d) HOME=$(mktemp -d)
export LC_ALL=C.UTF-8 LANG=C.UTF-8
export WLR_BACKENDS=headless WLR_RENDERER=pixman WLR_LIBINPUT_NO_DEVICES=1 LIBGL_ALWAYS_SOFTWARE=1
# the starter file, plus a live page (its rows come from a command), as a test of `rows` and `do`
T=$(mktemp -d); cat > "$T/test.conf" <<EOT
include $here/lantern.conf
tab TEST
  page Live
    about  Rows from a command.
    rows   printf 'row|Count|%s|more|Enter adds one\\ntext|Made at|%s||when the rows were made\\n' "\$(cat $T/n 2>/dev/null || echo 0)" "\$(date +%T)"
    do     echo \$(( \$(cat $T/n 2>/dev/null || echo 0) + 1 )) > $T/n && echo "added one ({action})"
EOT
export LANTERN_CONF="$T/test.conf" LANTERN_MENU="$here/build/lantern-menu" LANTERN_INFO="$here/docs"
export PATH="$here/build:$PATH"
fail=0
step() { printf '\n== %s\n' "$*"; }
shot() { grim "$here/shots/$1.png" && echo "picture: $1" || { echo "FAIL: no picture $1"; fail=1; }; }
ctl() { printf '%s' "$1" | socat - UNIX-CONNECT:"$XDG_RUNTIME_DIR/lantern.sock" 2>/dev/null || python3 -c "import socket,sys;s=socket.socket(socket.AF_UNIX);s.connect(sys.argv[1]);s.sendall(sys.argv[2].encode());s.shutdown(1);print(s.recv(8192).decode())" "$XDG_RUNTIME_DIR/lantern.sock" "$1"; }

step "lantern.conf has no mistakes"
lantern-menu --check || fail=1

step "Lantern starts, with lantern-menu"
lantern > "$here/shots/lantern.log" 2>&1 &
LP=$!
for _ in $(seq 1 40); do [ -S "$XDG_RUNTIME_DIR/lantern-menu.sock" ] && break; sleep 0.5; done
export WAYLAND_DISPLAY=$(ls "$XDG_RUNTIME_DIR" | grep -m1 '^wayland-[0-9]*$')
[ -n "$WAYLAND_DISPLAY" ] || { echo "FAIL: Lantern didn't start"; cat "$here/shots/lantern.log"; exit 1; }
[ -S "$XDG_RUNTIME_DIR/lantern-menu.sock" ] || { echo "FAIL: lantern-menu didn't start"; fail=1; }
sleep 6; shot 1-menu

step "FATE (the LANTERN word)"
lantern-menu --send fate; sleep 4; shot 2-fate
lantern-menu --send fate WEAVE / Sound; sleep 4; shot 3-sound
lantern-menu --send fate MIMIC; sleep 4; shot 4-mimic

lantern-menu --send fate TEST / Live; sleep 4; shot 4b-live-page
lantern-menu --send info; sleep 4; shot 4c-info

step "A program opens full screen"
ctl "exec env SHELL=/bin/sh foot > $here/shots/foot.log 2>&1"; sleep 6; shot 5-program
ctl list | tee "$here/shots/list.txt"
grep -q foot "$here/shots/list.txt" || { echo "FAIL: the program isn't on Lantern's list"; fail=1; }

step "The menu over it (what the Windows key does): CONTINUE is there now"
ctl show; sleep 5; shot 6-menu-over-program

step "Back to the program, then close it: the menu comes back by itself"
ctl hide; sleep 2; shot 7-back-to-program
id=$(head -n1 "$here/shots/list.txt" | cut -d' ' -f1); ctl "close $id"; sleep 4; shot 8-after-close

step "Lantern is still running"
kill -0 $LP 2>/dev/null || { echo "FAIL: Lantern stopped"; fail=1; }
ctl quit >/dev/null; sleep 1
tail -n 20 "$here/shots/lantern.log"
exit $fail
