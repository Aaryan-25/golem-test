# Shadow Lantern on a laptop's own disk (made by shadow-install): two parts, found by their names.
{ lib, ... }:
{
  fileSystems."/" = { device = "/dev/disk/by-label/shadow-lantern"; fsType = "ext4"; options = [ "noatime" ]; };
  fileSystems."/boot" = { device = "/dev/disk/by-label/SHADOW-BOOT"; fsType = "vfat"; options = [ "umask=0077" ]; };
  boot.loader.systemd-boot = { enable = true; configurationLimit = 10; editor = false; };
  boot.loader.efi.canTouchEfiVariables = false;           # starts by the standard path, never touches the BIOS
}
