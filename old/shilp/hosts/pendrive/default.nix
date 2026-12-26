# Things specific to running from a pendrive.
{ ... }:
{
  networking.hostName = "shilp-pendrive";

  # Boot loader lives only on the pendrive ("removable" mode) and never
  # writes boot entries into the laptop's firmware.
  boot.loader.grub = {
    enable = true;
    device = "nodev";
    efiSupport = true;
    efiInstallAsRemovable = true;
  };
  boot.loader.efi.canTouchEfiVariables = false;

  # Drivers needed to start from USB on any PC.
  boot.initrd.availableKernelModules = [
    "xhci_pci" "ehci_pci" "ahci" "usb_storage" "uas" "sd_mod" "sdhci_pci"
  ];

  # The pendrive's two partitions, found by their labels (made by shilp-install).
  fileSystems."/" = {
    device = "/dev/disk/by-partlabel/shilp-root";
    fsType = "ext4";
    options = [ "noatime" "commit=60" ];   # fewer writes = longer pendrive life
  };
  fileSystems."/boot" = {
    device = "/dev/disk/by-partlabel/shilp-boot";
    fsType = "vfat";
    options = [ "umask=0077" ];
  };

  system.stateVersion = "26.05";
}
