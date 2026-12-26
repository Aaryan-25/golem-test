#!/bin/sh
# install.sh [PREFIX]: builds the Needle (Lite XL 2.1.8 with the CRT screen in its core) and its mods, and
# installs them into PREFIX (default ~/.local: nothing outside your home). Takes about a minute.
set -e
P=${1:-$HOME/.local}
here=$(cd "$(dirname "$0")" && pwd)
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
echo "1/4 Getting Lite XL 2.1.8 ..."
git clone -q --depth 1 -b v2.1.8 https://github.com/lite-xl/lite-xl "$w/lite-xl"
echo "2/4 Putting the CRT screen into its core ..."
python3 "$here/core/patch.py" "$w/lite-xl"
echo "3/4 Building ..."
(cd "$w/lite-xl" && meson setup build --prefix="$P" --buildtype=release -Drenderer=true >/dev/null && meson install -C build >/dev/null)
cc -O2 -fPIC -I"$here/vendor/terminal/src" "$here"/vendor/terminal/src/*.c -shared -o "$w/libterminal.so" -lutil
echo "4/4 Installing the Needle and its mods ..."
d="$P/share/needle/default"
rm -rf "$d" && mkdir -p "$d" "$P/bin"
cp -r "$here/default/." "$d/"
cp "$w/libterminal.so" "$d/mods/terminal/libterminal.so"
sed "s|/run/current-system/sw/share/needle/default|$d|" "$here/bin/needle" > "$P/bin/needle"
sed "s|/run/current-system/sw/share/needle/default|$d|" "$here/bin/needle-crt" > "$P/bin/needle-crt"
chmod +x "$P/bin/needle" "$P/bin/needle-crt"
echo
echo "The Needle is installed: run  needle"
case ":$PATH:" in *":$P/bin:"*) ;; *) echo "Add $P/bin to your PATH (most distros do it for ~/.local/bin at the next login).";; esac
