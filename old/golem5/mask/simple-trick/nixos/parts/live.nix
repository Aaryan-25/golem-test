# Only for the live pendrive: turns the same system into a bootable image that runs in memory and touches nothing on
# the PC. flake.nix adds this file for golem5-live; the installed system never sees it.
{ lib, modulesPath, ... }:
{
  # NixOS's own "make a bootable image" part. It brings its own start-up menu and its own file system (the image
  # itself), which replace parts/disk.nix's laptop disk.
  imports = [ "${modulesPath}/installer/cd-dvd/iso-image.nix" ];

  isoImage.makeEfiBootable = true;   # starts on UEFI PCs (the Dell, the Asus)
  isoImage.makeUsbBootable = true;   # and from a pendrive: flash with Rufus (DD mode) or balenaEtcher
  # How the system inside the image is packed. zstd builds much quicker than the default (xz), a little bigger.
  isoImage.squashfsCompression = "zstd -Xcompression-level 6";

  # The image has its own start-up menu, so the laptop's (systemd-boot, from disk.nix) is switched off here.
  boot.loader.systemd-boot.enable = lib.mkForce false;

  # On the pendrive you're logged in as root straight away (no password asked).
  services.getty.autologinUser = "root";

  # The installer's menus open by themselves on the first screen (once; Esc leaves them, golem-setup brings them back).
  programs.bash.loginShellInit = ''
    if [ "$(tty)" = /dev/tty1 ] && [ ! -e /run/golem-setup-ran ]; then touch /run/golem-setup-ran; golem-setup; fi
  '';
}
