# The disk and the start-up menu, for Golem 5 installed on a laptop. (The live pendrive replaces both: parts/live.nix.)
#
# The installed laptop's disk needs two parts, found by their labels (names), so it doesn't matter which
# disk number they get:
#   golem5      btrfs: the whole system and your files
#   GOLEM-BOOT  a small FAT part the PC's firmware (UEFI) can read: the start-up menu lives here
{ ... }:
{
  boot.supportedFilesystems = [ "btrfs" ];

  fileSystems."/" = {
    device = "/dev/disk/by-label/golem5";
    fsType = "btrfs";
    # compress=zstd: files are packed smaller on the disk, unpacked as they're read (saves space, little cost).
    # noatime: don't write "last read at" on every read (fewer writes, faster).
    options = [ "compress=zstd" "noatime" ];
  };

  fileSystems."/boot" = {
    device = "/dev/disk/by-label/GOLEM-BOOT";
    fsType = "vfat";
    options = [ "umask=0077" ];   # only root can read the start-up files
  };

  # systemd-boot: the start-up menu. Every rebuild adds an entry, so older versions of the system stay choosable.
  boot.loader.systemd-boot.enable = true;
  # Lets the installer add "Golem 5" to the PC's own list of things to start from.
  boot.loader.efi.canTouchEfiVariables = true;
}
