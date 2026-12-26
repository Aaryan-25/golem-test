# The Shilp installer: a bootable pendrive image that already contains the whole
# finished Shilp system, so installing needs no internet.
# GitHub builds it; you flash it with Rufus and run:  sudo shilp-install
{ pkgs, lib, modulesPath, shilpSystem, recipe, ... }:
let
  s = import ../settings.nix;
  install = pkgs.writeShellApplication {
    name = "shilp-install";
    runtimeInputs = with pkgs; [
      gptfdisk dosfstools e2fsprogs util-linux parted gawk coreutils systemd
    ];
    text = builtins.replaceStrings
      [ "@system@" "@recipe@" "@user@" ]
      [ "${shilpSystem}" "${recipe}" s.user ]
      (builtins.readFile ./shilp-install.sh);
  };
in {
  imports = [ "${modulesPath}/installer/cd-dvd/installation-cd-minimal.nix" ];

  isoImage.storeContents = [ shilpSystem ];   # the finished system, inside the image

  # The installer copies itself into memory at start (about 2 minutes), so the pendrive
  # it came from is free: Shilp can be installed onto that same pendrive.
  boot.kernelParams = [ "copytoram" ];
  image.baseName = lib.mkForce "shilp-installer";
  networking.hostName = "shilp-installer";
  boot.supportedFilesystems.zfs = lib.mkForce false;   # not needed; keeps the image smaller
  # The installer works offline, so it needs no Wi-Fi firmware (Shilp itself has its own).
  hardware.enableRedistributableFirmware = lib.mkForce false;
  environment.systemPackages = [ install ];

  services.getty.helpLine = lib.mkForce ''

    ==============================================================
      Shilp installer. It is running from memory now, so it can
      install onto this same pendrive (or another one). Type:

          sudo shilp-install

      No internet needed. The laptop's SSD is never touched.
    ==============================================================
  '';
}
