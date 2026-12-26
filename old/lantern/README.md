# Lantern

A game menu (sand, a lamp for a cursor, a carved diamond, the moon, dust in the air) and a settings panel
whose tabs, pages and rows all come from one text file, `fate.conf`. Lantern knows nothing about Wi-Fi or
sound: every value is read by a command and every change runs one, so anything a command can do can be a row.
It was called FATE; the program and its file still use that name for now. It comes from the old Golem's realm
and Control Panel, and it's the desktop of Shadow Lantern (github.com/Aaryan-25/shadow-lantern).

## Install (any Linux)
```
git clone https://github.com/Aaryan-25/lantern && cd lantern && ./install.sh
```
It needs **Python 3.9+** with pip (or pipx) and **OpenGL 3.3**. The Python parts (moderngl, glfw, numpy,
pillow, python-xlib) are installed for you. If pip can't build glfw, install your distro's GLFW first:

| Distro | Command |
|---|---|
| Debian, Ubuntu, Mint | `sudo apt install python3-pip pipx libglfw3 libgl1` |
| Fedora | `sudo dnf install python3-pip pipx glfw mesa-libGL` |
| Arch | `sudo pacman -S python-pip python-pipx glfw` |
| openSUSE | `sudo zypper install python3-pip python3-pipx libglfw3` |

**X11** works fully: the menu floats over everything and takes the keyboard like a game. On **Wayland** it
runs through XWayland as a full-screen window.

## Use
```
fate --daemon &        # start it once per login (put it in your desktop's autostart)
fate menu              # the menu: bind this to the Windows key in your desktop's keyboard settings
fate                   # straight into the settings panel
fate check             # every mistake in fate.conf, with its line
fate set Brightness 40 # change a row without opening it
```

## The starter fate.conf
`~/.config/shadow/fate.conf`. Its rows use common tools; install the ones you want rows for:
`pamixer` (sound), `NetworkManager`/`nmcli` (Wi-Fi), `brightnessctl` (screen), `bluez` (Bluetooth),
`power-profiles-daemon`, and for the idle and keys rows `xidlehook`, `i3lock`, `xcape`, `i3`. A row whose
tool is missing shows the error in red; everything else still works. Change or delete any row: it's your file.

The helper commands it uses (`shadow-set`, `shadow-get`, `shadow-driver`, ...) are in `helpers/`, installed
to `~/.local/bin`. Rows marked `admin` run with `sudo -n`, so they work only where sudo needs no password.

## Guides
- [docs/fate.md](docs/fate.md): using it, the look tab (MIMIC), keys
- [docs/fate-conf.md](docs/fate-conf.md): every row kind and every line of fate.conf, with examples

## Pictures without a screen
`FATE_CONF=fate/fate.conf python3 fate/fate.py --shot out.png --size 1280x720 --do "key enter; wait 1.5; key e; wait 1"`
