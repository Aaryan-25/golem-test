# Shadow Lantern Handbook

## 1. Make the pendrive
1. On this repo's GitHub page, open **Releases** and download `shadow-lantern.iso` from the newest one.
   If it came in parts (`.part00`, `.part01`): join them first.
   Windows: `copy /b shadow-lantern.iso.part00+shadow-lantern.iso.part01 shadow-lantern.iso`.
   Linux: `cat shadow-lantern.iso.part* > shadow-lantern.iso`.
2. Write it to a pendrive (8 GB or more; everything on it is erased):
   **balenaEtcher** (any system), or **Rufus** on Windows (choose *DD image mode* when it asks), or on Linux
   `sudo dd if=shadow-lantern.iso of=/dev/sdX bs=4M status=progress conv=fsync`.

## 2. Start from it
1. Plug it in, switch the laptop on, and press the boot-menu key: **F12** on a Dell, **Esc** or **F8** on an Asus.
2. Choose the pendrive (it may say *UEFI: ...*).
3. **Secure Boot must be off** (BIOS → Boot or Security → Secure Boot → Disabled). Shadow Lantern doesn't sign
   its start-up files, so a laptop with Secure Boot on refuses to start it.

Shadow Lantern starts straight into the menu. Everything works from the pendrive; nothing on the laptop is touched.

## 3. Install it on the laptop
In the menu choose **INSTALL** (only shown on the pendrive). A black screen asks, in order:
1. **Which disk.** USB drives and the pendrive are never offered.
2. **The laptop's name** and **time zone** (press Enter for the suggestion).
3. **Type `ERASE`.** Everything on that disk is erased: Windows and all files. Anything else stops, and nothing changes.

It then copies the whole system from the pendrive: **no internet needed**. When it says DONE, press Enter, take
the pendrive out as it restarts, and Shadow Lantern starts from the laptop's own disk.

**Drivers:** the system carries drivers and free firmware for nearly every laptop and turns on what it finds at
every start. Intel and AMD laptops (the Dell, the Asus) work at once: screen, Wi-Fi, sound, touchpad, Bluetooth.
Known limits: NVIDIA's own driver isn't included (the Asus uses its Intel graphics; the NVIDIA card sleeps), and
a few Broadcom Wi-Fi cards need a closed driver that isn't included.

## 4. Every day
| Key | Does |
|---|---|
| **Windows key** (tap) | the menu: FATE, NEEDLE, SLUMBER |
| Windows + F | FATE |
| Windows + Enter | the Needle |
| Windows + L | lock (password: `arise` until you change it with `passwd`) |
| Windows + Backspace | SLUMBER: sleep, restart, switch off |
| Volume and brightness keys | work as usual |

All of these are lines in `fate.conf` under `keys`: change them there (see [fate-conf.md](fate-conf.md#keys)).

There's no password for settings: FATE and admin rows just work. The one password is for the lock screen and
the text consoles.

## 5. Updates
FATE → SPELL → **Update** → *Update now* (needs the internet). It builds the newest version from GitHub and
switches to it; your files and settings stay. *Go back to the version before* undoes it. The start menu (hold
**Space** while the laptop starts) also lists the last 10 versions: choose an older one if a new one won't start.
From the Needle's terminal: `sudo shadow-update`.
(The repo must be public for this, or the laptop must be logged in to GitHub.)

## 6. Rescue
- **FATE looks wrong or won't open:** the Needle still works (Windows + Enter). Run `fate check` to see mistakes in
  `fate.conf`, or start fresh: `mv ~/.config/shadow/fate.conf ~/fate.old` (the starter comes back by itself).
- **A Needle mod broke it:** `needle --safe` starts it without your mods; fix or remove the mod in
  `~/.config/shadow/needle/mods/`.
- **Nothing on the screen:** Ctrl+Alt+F2 gives a text console (user `shadow`, password `arise`).
- **The new version won't start:** hold Space at start and choose an older version.
- **Erase and reinstall:** start from the pendrive and INSTALL again.

## 7. Where your things live
| Path | What |
|---|---|
| `~/.config/shadow/fate.conf` | FATE: tabs, pages, rows, keys, look |
| `~/.config/shadow/settings` | values FATE's rows save (`shadow-set KEY VALUE`) |
| `~/.config/shadow/needle/init.lua` | the Needle's config |
| `~/.config/shadow/needle/mods/` | the Needle's mods |
| `/var/lib/shadow/` | what must survive a restart (laptop name, charge limit) |
