#!/bin/sh
# install.sh: Lantern (FATE) for you, on any Linux. The program (with pipx, or pip --user), its helper
# commands in ~/.local/bin, and a starter fate.conf if you don't have one. Nothing outside your home.
set -e
here=$(cd "$(dirname "$0")" && pwd)
if command -v pipx >/dev/null 2>&1; then
  pipx install --force "$here"
else
  python3 -m pip install --user --upgrade "$here" 2>/dev/null || python3 -m pip install --user --upgrade --break-system-packages "$here"
fi
mkdir -p "$HOME/.local/bin"
for f in "$here"/helpers/*; do install -m 755 "$f" "$HOME/.local/bin/"; done
c="${XDG_CONFIG_HOME:-$HOME/.config}/shadow"
mkdir -p "$c"
[ -e "$c/fate.conf" ] || cp "$here/fate/fate.conf" "$c/fate.conf"
echo
echo "Lantern is installed. Start it once per login:   fate --daemon &"
echo "Then bind a key (the Windows key) to:            fate menu"
echo "Check your fate.conf:                            fate check"
case ":$PATH:" in *":$HOME/.local/bin:"*) ;; *) echo "Add ~/.local/bin to your PATH (most distros do it at the next login).";; esac
