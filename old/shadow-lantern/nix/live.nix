# The pendrive: Shadow Lantern runs from it; INSTALL in the menu puts it on the laptop's disk, offline.
{ pkgs, lib, modulesPath, diskSystem, version, ... }:
let
  install = pkgs.writeShellApplication {
    name = "shadow-install";
    runtimeInputs = with pkgs; [ util-linux parted dosfstools e2fsprogs coreutils gnugrep gawk nixos-install-tools ];
    text = builtins.replaceStrings [ "@diskSystem@" ] [ "${diskSystem}" ] (builtins.readFile ../system/install.sh);
  };
  installWindow = pkgs.writeShellScriptBin "shadow-install-window" ''
    exec ${pkgs.xterm}/bin/xterm -fullscreen -bg black -fg '#dcdcdc' -fa 'DejaVu Sans Mono' -fs 15 \
      -title "Install Shadow Lantern" -e sudo ${install}/bin/shadow-install
  '';
in
{
  imports = [ "${modulesPath}/installer/cd-dvd/iso-image.nix" ];
  image.baseName = lib.mkForce "shadow-lantern-${version}";
  isoImage = {
    volumeID = "SHADOW_LANTERN";
    makeEfiBootable = true;
    makeUsbBootable = true;
    squashfsCompression = "zstd -Xcompression-level 15";
    storeContents = [ diskSystem ];                        # the whole installed system rides on the pendrive
  };
  environment.etc."shadow-lantern/live".text = "yes";
  environment.systemPackages = [ install installWindow ];
  boot.loader.timeout = lib.mkForce 1;
}
