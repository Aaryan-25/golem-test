# Simple Trick as a custom NixOS

You change one file: **`configuration.nix`** (your choices). How each part works lives in `parts/` (kernel, disk,
network, carapace, switches, live). `flake.nix` says where NixOS's pre-made pieces come from and gives the versions:
`golem5` (installed), `golem5-live` (the pendrive), `golem5-switches` (a test with every switch on). `flake.lock` pins
the exact NixOS. Nothing is compiled: everything comes ready-built from NixOS.

| | |
|---|---|
| Kernel | the newest NixOS has (`linuxPackages_latest`) |
| Firmware | all of it |
| Disk | btrfs (`golem5`), plus a small FAT start-up part (`GOLEM-BOOT`) |
| Users | root only (first password `golem`: change it with `passwd`); on the pendrive, root logs in by itself |
| Screen | text; `lantern` opens the desktop |
| Network | Wi-Fi (`nmtui`), cable, phone tethering: NetworkManager |
| Time | India (`Asia/Kolkata`) |
| Reports | Carapace's `report` (from `../carapace`), to golem-reports; token in `/root/golem/token` |
| Off until you switch them on | `golem.mantle.enable` (rooms), `golem.nvidia.enable`, `golem.vm.enable` (KVM/QEMU), `golem.vfio.enable` + `golem.vfio.ids` |

## The pendrive

Actions → **Golem 6 NixOS pendrive** → **Run workflow** (tick the box to also test the switches). When it's done: Releases → newest `golem6-nixos-N` →
`golem6-nixos.iso`. Flash it with Rufus (DD mode) or balenaEtcher, start the PC from it (Dell: F12).

## Switching something on

Change `false` to `true` on its `golem.….enable` line in `configuration.nix` (for vfio, also put the card's ids from `lspci -nn` in
`golem.vfio.ids`), then rebuild: `nixos-rebuild switch --flake .#golem5`. The old system stays in the start-up menu.

## Installing onto a laptop (from the pendrive)

The installer's menus open by themselves when the pendrive starts (Esc leaves them; `golem-setup` brings them back):
disk → how (**beside Windows**: it shrinks Windows, you pick the size / empty space / **erase** the whole disk) →
name → password → time zone → switches → Wi-Fi → GitHub token → summary → install.

- Before shrinking Windows: in Windows switch off Fast Startup and BitLocker, and shut down fully.
- The token: save it as `golem-token.txt` on Windows' Desktop and the installer finds it, or type it.
- Offline it copies the ready-made system; online it builds yours from your choices (switches need internet).
- Afterwards: Golem's code is in `/root/golem5`, the code of every program in `/src` (type `eye`), your choices written into its `configuration.nix`.

How it works: `parts/installer.nix`, `parts/installer/golem-setup` (menus), `parts/installer/golem-install` (engine).

## Where is my eye, Mantle of Lies, Lantern, Needle

`eye` ([guide](../../where-is-my-eye/README.md)), `mantle` ([guide](../../mantle-of-lies/README.md)), `lantern` (ROOMS shows Mantle
of Lies; Super+N opens Needle, Super+Return a terminal), and in Needle Ctrl+Alt+E opens the eye.

## Carapace

`report` (to golem-reports), `task` (runs a task Claude left in golem-reports, after your yes, and reports back),
`update` (brings the newest Simple Trick from GitHub, shows every change, switches after your yes), `check` (health
tests in plain words). Code: `../carapace`.
