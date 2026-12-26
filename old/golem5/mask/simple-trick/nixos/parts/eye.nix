# Where is my eye on Golem 5's NixOS. The code is in ../../../where-is-my-eye:
#   eye        the command: see, change and rebuild the code of anything here (type `eye` for its list)
#   collect    gathers a program's exact code (GitHub uses it for everything; eye for programs newer than the pack)
#   recorder/  the recorder (what programs ask for and give, with the contents) and its cleaner
#   edits/     your changes to other people's programs, one small .patch file each, made by `eye build`
# This part installs the two commands, lays your edits on, downloads the rest of the code the first time the laptop is
# online, and runs the recorder.
{ config, lib, pkgs, ... }:
let
  folder = ../../../where-is-my-eye;
  eye = pkgs.callPackage (folder + "/package.nix") { nix = config.nix.package; };

  # ---- Your edits -------------------------------------------------------------------------------------------------
  # edits/less.patch  ->  "less": its place in NixOS's shelf. The same program, with your patch after NixOS's own ones.
  edits = map (lib.removeSuffix ".patch")
    (lib.filter (lib.hasSuffix ".patch") (builtins.attrNames (builtins.readDir (folder + "/edits"))));
  file = place: folder + "/edits/${place}.patch";
  original = place: lib.attrByPath (lib.splitString "." place) (throw "edits/${place}.patch: NixOS has no ${place} any more; remove the file") pkgs;
  mine = place: (original place).overrideAttrs (old: { patches = (old.patches or [ ]) ++ [ (file place) ]; });
  kernel = "linux_latest";

  rec' = config.golem.eye.record;
  recorder = pkgs.callPackage (folder + "/recorder/package.nix") { };
  limits = { RECORD = "/record"; RECORD_MB = toString rec'.limitMB; RECORD_DAYS = toString rec'.days; };
in
{
  options.golem.eye.record = {
    enable = lib.mkOption { type = lib.types.bool; default = true; description = "Record what every program asks for and gives, with the full contents, in /record."; };
    limitMB = lib.mkOption { type = lib.types.ints.positive; default = 2048; description = "The record never grows much past this many MB."; };
    days = lib.mkOption { type = lib.types.ints.positive; default = 7; description = "Older than this many days is deleted."; };
    quiet = lib.mkOption { type = lib.types.listOf lib.types.str; 
      # Virtual PCs (their whole disks would go by), Nix (it moves whole programs), and the programs whose job is your
      # password (they hand it to each other through pipes, so hiding it at the keyboard isn't enough).
      default = [ "qemu-system-x86_64" "nix" "nix-daemon" "nix-store" "login" "unix_chkpwd" "su" "sudo" "passwd" "chpasswd" "sshd" "sshd-session" "sshd-auth" ];
      description = "Programs whose asks are recorded but not their contents."; };
  };

  config = {
  environment.systemPackages = [ eye ];

  # Only the edited program is built again. Everything that uses it is copied with the new address written in
  # (NixOS calls this "replacing dependencies"), so changing even a deep library doesn't rebuild the whole system.
  # A program can have several folders (program, library, manual): each is swapped for its new one.
  system.replaceDependencies.replacements = lib.concatMap
    (place: map (o: { oldDependency = (original place).${o}; newDependency = (mine place).${o}; }) (original place).outputs)
    (lib.remove kernel edits);
  # The kernel is swapped the kernel's own way: its drivers have to be built together with it.
  boot.kernelPatches = lib.optional (lib.elem kernel edits) { name = "my-edits"; patch = file kernel; };

  # ---- The rest of the code ---------------------------------------------------------------------------------------
  # The pendrive holds only as much of /src/code.pack as fits. When the network comes up, NetworkManager starts this,
  # and it goes on from where it stopped until everything is there. Not on the live pendrive (/iso exists there), which
  # runs in memory: there eye downloads just the one program you open.
  systemd.services.eye-fetch = {
    description = "Where is my eye: download the rest of the code";
    unitConfig.ConditionPathExists = [ "!/iso" "/src/index.tsv" "/root/golem/token" ];
    path = [ "/run/current-system/sw" ];      # golem-token and curl
    serviceConfig = { Type = "oneshot"; ExecStart = "${eye}/bin/eye fetch"; Nice = 10; };
  };
  networking.networkmanager.dispatcherScripts = [{
    source = pkgs.writeShellScript "eye-fetch-when-online" ''
      [ "$2" = up ] && ${pkgs.systemd}/bin/systemctl start --no-block eye-fetch.service
      exit 0
    '';
  }];

  # ---- The recorder -----------------------------------------------------------------------------------------------
  # /record is a part of its own on the btrfs disk (a subvolume), only for root. Not on the live pendrive: it runs in
  # memory. The contents hold everything, private things too, so the record never leaves the laptop by itself.
  systemd.tmpfiles.rules = lib.mkIf rec'.enable [ "v /record 0700 root root -" ];
  systemd.services.eye-recorder = lib.mkIf rec'.enable {
    description = "Where is my eye: the recorder";
    wantedBy = [ "multi-user.target" ];
    after = [ "local-fs.target" "systemd-tmpfiles-setup.service" ];
    unitConfig.ConditionPathExists = "!/iso";
    environment = limits // { RECORD_CLEAN = "${recorder}/bin/record-clean"; };
    serviceConfig = { ExecStart = "${recorder}/bin/recorder /record ${lib.escapeShellArgs rec'.quiet}"; Restart = "on-failure"; RestartSec = 5; Nice = 5; };
  };
  systemd.services.eye-clean = lib.mkIf rec'.enable {
    description = "Where is my eye: the record's cleaner";
    startAt = "hourly";
    unitConfig.ConditionPathExists = "/record/asks";
    environment = limits;
    serviceConfig = { Type = "oneshot"; ExecStart = "${recorder}/bin/record-clean --wait"; Nice = 15; IOSchedulingClass = "idle"; };
  };
  };
}
