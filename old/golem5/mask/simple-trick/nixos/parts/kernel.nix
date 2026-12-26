# The kernel, firmware and drivers: why Golem 5 "just works" on the Dell, the Asus or a friend's PC.
{ pkgs, modulesPath, ... }:
{
  # NixOS's own list of drivers for (almost) every PC, loaded at start-up when the hardware is found. Without it,
  # a system set up on one laptop might not find the disk or keyboard of another.
  imports = [ "${modulesPath}/profiles/all-hardware.nix" ];

  # The newest Linux kernel NixOS has ready-built. (The default is an older, long-supported one.)
  boot.kernelPackages = pkgs.linuxPackages_latest;

  # Every firmware file NixOS has: the small programs that Wi-Fi cards, Bluetooth, GPUs and CPUs need loaded
  # into them before they work. Some of them aren't open source, so "unfree" has to be allowed for them
  # (that same permission is what lets NVIDIA's driver in, when its switch is on).
  hardware.enableAllFirmware = true;
  nixpkgs.config.allowUnfree = true;
}
