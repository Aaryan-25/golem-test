# Developer guide

## How it's put together
- **NixOS 26.05**, from `flake.nix`. `nix/shadow.nix` is everything; `nix/disk.nix` adds what an installed
  system needs (its two disk parts by label, systemd-boot); `nix/live.nix` makes the pendrive ISO and carries
  the installed system inside it (`isoImage.storeContents`), so `system/install.sh` installs with
  `nixos-install --system` and no internet. `profiles/all-hardware.nix` and the free firmware make one image
  start on nearly any laptop.
- **The session**: LightDM logs `shadow` in at once into i3, which is made invisible (no bars, no borders,
  every window full screen). `shadow-session` applies your settings, makes the keys (`shadow-keys`: fate.conf's
  `keys` → `~/.config/i3/keys`; the Windows-key tap is xcape turning Super into F20), starts the idle timer
  (`shadow-idle`, a user service using xidlehook), the red-alert watcher and FATE.
- **FATE** (`fate/fate.py`) is one Python program (moderngl + GLFW) that stays running, hidden, so it opens at
  once; `fate ...` talks to it over `$XDG_RUNTIME_DIR/fate.sock`. The sand is the old Golem's realm shader,
  unchanged in spirit: grains fly from picture to picture. The panel is drawn sharp with Pillow into a texture;
  between pages, the old page becomes sand that gathers into the new one. `fate/fateconf.py` reads fate.conf
  and nothing else (no drawing), so `fate check` and tests need no screen.
- **The Needle** (`nix/packages.nix: needle`) is nixpkgs' Lite XL 2.1.8 with `LITE_USERDIR` set to
  `~/.config/shadow/needle`, whose `plugins` is a link to `mods`. The first start copies `needle/default/`
  there; later updates add new default mods but never overwrite yours.

## Build and test
- Every push to `main` builds the ISO on GitHub (`.github/workflows/build.yml`) and publishes it as a release.
- Locally with Nix: `nix build .#iso` (the pendrive), `nix build .#system` (the installed system),
  `nix build .#checks.x86_64-linux.fate-conf`.
- FATE without a screen (pictures for checking the look):
  `FATE_CONF=fate/fate.conf python3 fate/fate.py --shot out.png --size 1280x720 --do "key enter; wait 1.5; key e; wait 1"`
  (needs `pip install moderngl glfw numpy pillow` and EGL).
- `python3 -c "import sys; sys.path.insert(0,'fate'); import fateconf as f; print(f.report(f.load('fate/fate.conf')))"`.

## Known limits, and where to start on them
- **The Needle's CRT screen** is `needle/core/renwindow.c`, which replaces Lite XL's own (built with
  `-Drenderer=true`, so Lite XL draws into a surface first). `nix/packages.nix: lite-xl-crt` copies it in,
  adds `SDL_WINDOW_OPENGL`, makes `rencache.c` show a frame while effects move, and adds `renderer.set_crt`.
  Mouse clicks don't follow the curve yet: map the mouse through the same barrel formula in `api/system.c`.
- **NVIDIA's own driver** (the Asus): `hardware.nvidia` with `nixpkgs.config.allowUnfree = true` in
  `nix/shadow.nix`, behind a check for the card (the image grows by about 600 MB).
- **Secure Boot**: lanzaboote can sign the start-up files.
- **Dual boot** next to Windows isn't offered by the installer on purpose (shrinking Windows can destroy it).
