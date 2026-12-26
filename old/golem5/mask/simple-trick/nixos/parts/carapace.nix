# Carapace on Golem 5's NixOS. The code is Carapace's own, from ../../carapace (one copy, nothing changed here):
#   report   sends a report to your private golem-reports repo (folder golem6/), where Claude reads it:
#            report some words      cmd 2>&1 | report      report FILE
#   task     runs a task Claude put in golem-reports (golem6/tasks/), only after your yes, and reports the output
#   update   brings Simple Trick's newest code from GitHub, shows every change, switches only after your yes
#   check    health tests in plain words (disk, memory, battery, heat, network, drivers, services)
# Your GitHub token goes in /root/golem/token (on the live pendrive: again after every start, since it runs in memory).
{ lib, pkgs, ... }:
let
  carapace = pkgs.runCommand "carapace-report" { nativeBuildInputs = [ pkgs.makeWrapper ]; } ''
    mkdir -p $out/bin
    install -m 755 ${../../carapace/report} $out/bin/report
    install -m 755 ${../../carapace/golem-token} $out/bin/golem-token
    install -m 755 ${../../carapace/task} $out/bin/task
    install -m 755 ${../../carapace/update} $out/bin/update
    install -m 755 ${../../carapace/check} $out/bin/check
    # The scripts start with #!/bin/sh; this points them at the store's own sh, so they never depend on /bin.
    patchShebangs $out/bin
    # NixOS keeps programs in the store, not in /bin, so each one is told where its tools are
    # (the system's own PATH stays after them, for nixos-rebuild, nmcli, systemctl and the like).
    for p in report task update check; do
      wrapProgram $out/bin/$p --prefix PATH : ${lib.makeBinPath (with pkgs; [ curl coreutils inetutils gnugrep gnused
        gawk git less btrfs-progs procps kmod ])}:$out/bin
    done
  '';
in
{
  environment.systemPackages = [ carapace ];
}
