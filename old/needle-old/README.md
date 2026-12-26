# The Needle

A plain notepad whose mods can change anything in it, from how a letter is typed to what the window is. It
comes with a **terminal** mod, so it opens as a terminal; switch that mod off and it's a notepad again. It shows
everything through an old monitor, drawn by the graphics chip in its own core, like cool-retro-term: curved
glass, bloom, burn-in, static, colour bleed, jitter, sync, flicker, scanlines or pixels, and the frame.

The Needle is Lite XL 2.1.8 (MIT) with a new `renwindow.c` (the CRT screen) and these mods. The terminal mod's
engine is adamharrison/lite-xl-terminal (MIT), in `vendor/terminal`. It's the terminal of Shadow Lantern
(github.com/Aaryan-25/shadow-lantern).

## Install (any Linux)
```
git clone https://github.com/Aaryan-25/needle && cd needle && ./install.sh
```
It builds Lite XL with the CRT screen and installs everything into `~/.local` (`./install.sh /usr/local` for
everyone, with sudo). What the build needs:

| Distro | Command |
|---|---|
| Debian 13+, Ubuntu 25.04+ | `sudo apt install git python3 meson ninja-build gcc pkg-config libsdl3-dev libfreetype-dev libpcre2-dev liblua5.4-dev libgl-dev` |
| Fedora 41+ | `sudo dnf install git python3 meson ninja-build gcc pkgconf SDL3-devel freetype-devel pcre2-devel lua-devel mesa-libGL-devel` |
| Arch | `sudo pacman -S git python meson ninja gcc pkgconf sdl3 freetype2 pcre2 lua mesa` |

Older distros without SDL3 can't build it yet. On those, the mods still work in a plain Lite XL from the distro
(copy `default/` to `~/.config/lite-xl/`). The CRT then falls back to a lighter look drawn without the graphics chip.

## Use
`needle` (a terminal), `needle FILE` (a notepad), `needle --safe` (no mods of yours, to fix one).
Your config: `~/.config/shadow/needle/init.lua`. Your mods: `~/.config/shadow/needle/mods/`. The screen:
`~/.config/shadow/needle/crt.conf`, or `needle-crt preset amber`.

## Guides
- [docs/needle.md](docs/needle.md): keys, every mod it comes with, the CRT screen
- [docs/modding.md](docs/modding.md): your first mod in 10 minutes, then the whole API
- [docs/lua.md](docs/lua.md): Lua in 30 minutes
