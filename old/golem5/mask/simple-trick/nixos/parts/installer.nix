# The installer, packed for the pendrive. Its code is the two shell files in installer/:
#   golem-setup    the menus (arrow keys): disk, how (beside Windows / empty space / erase), size, name, password,
#                  time zone, switches, Wi-Fi, GitHub token, summary. Opens by itself when the pendrive starts.
#   golem-install  the engine: does what the menus decided (shrinks Windows, makes the parts, installs).
# Online, the installed system is built from your choices (configuration.nix, with your answers written in).
# Offline, the ready-made system on the pendrive is copied in as it is.
{ pkgs, lib, system, source, rev }:
pkgs.runCommand "golem-installer" { nativeBuildInputs = [ pkgs.makeWrapper ]; } ''
  mkdir -p $out/bin
  for s in golem-install golem-setup; do
    install -m 755 ${./installer}/$s $out/bin/$s
    patchShebangs $out/bin/$s
    # Each script is told where its tools are, and (set at build time) where things are on the pendrive:
    #   GOLEM_SYSTEM the ready-made installed system, GOLEM_SOURCE Golem's code (mask/),
    #   GOLEM_REV which GitHub version this pendrive was built from, GOLEM_ZONEINFO the list of time zones.
    wrapProgram $out/bin/$s \
      --prefix PATH : ${lib.makeBinPath (with pkgs; [ util-linux gptfdisk dosfstools btrfs-progs ntfs3g coreutils
        gnugrep gnused gawk findutils git curl systemd nix nixos-install-tools pciutils dialog networkmanager ])}:$out/bin \
      --set GOLEM_SYSTEM ${system} --set GOLEM_SOURCE ${source} --set GOLEM_REV ${rev} \
      --set GOLEM_ZONEINFO ${pkgs.tzdata}/share/zoneinfo
  done
''
