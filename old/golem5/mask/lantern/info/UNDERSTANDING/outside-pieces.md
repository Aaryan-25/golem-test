# The outside pieces

Everything Lantern uses that someone else made: what each piece is for, and whether it's inside this folder or has to come from your system. This is the list to put on your map, and to replace one by one if you ever want your own.

## Inside this folder (nothing to install)

| Piece | What it does | Where |
|---|---|---|
| stb_image | reads PNG and JPEG pictures (the menu's picture, details pictures) | `outside/code/stb_image.h` (top of Golem4) |
| stb_truetype | turns a font file into letters | `outside/code/stb_truetype.h` (top of Golem4) |

Both are single files of plain C you can read and change.

## From your system, to build and run lantern-menu

| Piece | What it does | Needed? |
|---|---|---|
| a C compiler, make, pkg-config | build it | to build |
| **SDL3** | opens the window, reads keys and the mouse, plays the small sounds | yes |
| **OpenGL ES 3** (Mesa, or your graphics driver) | draws the sand on the graphics chip | for sand only: without it, Lantern draws plain |
| the C library (libc, libm, pthread) | the basics every C program uses | yes (always there) |
| a font: DejaVu Serif Bold, or any TTF at `fonts/lantern.ttf` | the letters | yes |
| cmake and git | to build SDL3 from its source, where your system has no SDL3 package | sometimes |

## From your system, for the Lantern desktop (optional)

| Piece | What it does |
|---|---|
| **wlroots 0.19** | the heavy part of being a desktop: screens, windows, the graphics chip |
| wayland-server, wayland-protocols, wayland-scanner | the language programs use to ask for a window |
| xkbcommon | keyboard layouts |
| libinput | keyboards, mice and touchpads |
| pixman | drawing help that wlroots needs |

`make` builds the desktop only when it finds wlroots 0.19.

## From your system, for admin rows

| Piece | What it does |
|---|---|
| sudo (or doas) | lets lantern-admin run approved admin rows as the system |

## The tools the rows call

Lantern doesn't do any of this itself: these are the system's tools, called by the commands in your lantern.conf. A row whose tool is missing says so. The numbers are how often the two machine files (`configs/`) use each one.

| Tool | For | Uses |
|---|---|---|
| pactl (PipeWire or PulseAudio) | sound: volume, outputs, inputs | 73 |
| nmcli (NetworkManager) | Wi-Fi and networks | 65 |
| pacman / xbps-install | installing missing tools (Arch / Void) | 41 / 18 |
| systemctl | services, sleep, restart, shut down | 34 |
| bluetoothctl (BlueZ) | Bluetooth | 33 |
| brightnessctl | screen and keyboard brightness | 27 |
| wlsunset | night light | 18 |
| grim (and slurp) | screenshots | 13 |
| free, df, lsblk | memory and disks | 11, 8, 5 |
| timedatectl, localectl, hostnamectl | clock, language, the computer's name | 10, 6, 4 |
| swayidle | dimming and sleeping when idle | 7 |
| powerprofilesctl | power modes | 6 |
| lspci, lsusb | what hardware is there | 5, 2 |
| fwupdmgr | firmware updates | 5 |
| foot | the terminal the keys open | 5 |
| udisksctl | USB sticks and disks | 4 |
| acpi, upower | the battery | 4, 2 |
| sensors, smartctl | temperatures, disk health | 3, 3 |
| rfkill | radios on and off | 3 |
| loginctl, passwd, journalctl | sessions, your password, the system's log | 3, 3, 3 |
| wmctrl | CONTINUE on X11 desktops (not needed on the Lantern desktop) | 1 |

Your own lantern.conf may use fewer or others: any command you can type in a terminal can be a row.
