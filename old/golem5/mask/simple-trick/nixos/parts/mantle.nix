# Mantle of Lies on Golem 5's NixOS: turns golem.rooms (configuration.nix) into real rooms. Off until golem.mantle.enable.
#
# How a room comes to be:
#   1 "options" below says what can be written about a room, and what it gets when you write nothing (nothing allowed).
#   2 each room becomes a virtual PC: a small NixOS of its own (kind "golem", built by microvm.nix), or an empty PC you
#     install another system on (kind "other", e.g. Windows).
#   3 its settings are written to /etc/mantle/NAME, which `mantle` and `room` read.
#   4 each room becomes a service, room-NAME, that runs ../../../mantle-of-lies/room. Behind walls: even if something
#     broke out of the virtual PC, it would land in a corner that sees only this room's save and shared folders.
#   5 the mainframe gets the two switches the rooms are plugged into, and the rules between them.
{ config, lib, pkgs, microvm, ... }:
let
  inherit (lib) mkOption mkEnableOption types;
  cfg = config.golem.mantle;
  code = ../../../mantle-of-lies;
  yes = b: if b then "1" else "0";

  # ---- 1. What can be written about a room ---------------------------------------------------------------------------
  perm = what: mkOption { type = types.bool; default = false; description = "May use ${what}."; };
  words = example: description: mkOption { type = types.listOf types.str; default = [ ]; inherit example description; };
  number' = default: description: mkOption { type = types.ints.positive; inherit default description; };
  folder = { config, ... }: {
    options = {
      path = mkOption { type = types.str; description = "The folder on the mainframe."; };
      write = mkOption { type = types.bool; default = false; description = "May change what's in it."; };
      at = mkOption { type = types.str; default = "/shared/${baseNameOf config.path}"; description = "Where the room sees it."; };
    };
  };
  roomOptions = {
    options = {
      kind = mkOption { type = types.enum [ "golem" "other" ]; default = "golem"; description = "golem: a small NixOS. other: an empty PC for another system (Windows...)."; };
      memory = number' 1024 "MB of memory.";
      processors = number' 2 "How many processor cores.";
      disk = number' 10 "GB its disk can grow to (it takes only what's used).";
      keep = mkOption { type = types.bool; default = true; description = "false: throwaway, every change is gone when it stops."; };
      internet = perm "the internet, through the net room";
      sound = perm "sound (listening only)";
      mic = perm "the microphone (needs sound)";
      camera = perm "the camera";
      gpu = perm "the graphics card set aside by golem.vfio.ids";
      pci = words [ "8086:095a" ] "Other cards it gets whole, by id (lspci -nn).";
      usb = words [ "046d:c52b" ] "USB devices it gets, by id (lsusb).";
      folders = mkOption { type = types.listOf (types.submodule folder); default = [ ]; description = "The mainframe's folders it sees, in /shared/NAME (golem rooms)."; };
      programs = words [ "git" "python3" ] "Programs in it, by their NixOS name.";
      config = mkOption { type = types.deferredModule; default = { }; description = "Any other NixOS lines for the inside of the room."; };
    };
  };

  # ---- 2. The rooms ----------------------------------------------------------------------------------------------------
  # The net room is a room like the others, made here because every Golem 5 has the same one.
  net = {
    kind = "golem"; memory = 384; processors = 1; disk = 1; keep = true; internet = true;
    sound = false; mic = false; camera = false; gpu = false; pci = [ ]; usb = [ ]; programs = [ ];
    folders = [ { path = "/rooms/net/.wifi"; write = false; at = "/wifi"; } { path = "/rooms/net/.record"; write = true; at = "/record"; } ];
    config = code + "/net-room.nix";
  };
  rooms = config.golem.rooms // { inherit net; };
  names = lib.attrNames config.golem.rooms;
  # Every room has a number: its private line (vsock), its cable's name and its card's address come from it. net is 3.
  number = n: if n == "net" then 3 else 10 + lib.lists.findFirstIndex (x: x == n) 0 names;
  tap = n: "vm${toString (number n)}";
  card = n: "02:60:1e:00:00:${lib.fixedWidthString 2 "0" (lib.toLower (lib.toHexString (number n)))}";
  hands = n: r: r.gpu || r.pci != [ ] || r.usb != [ ] || r.camera || r.sound || n == "net";    # gets real hardware

  # A golem room's inside: a small NixOS. Root's door is only the private line from the mainframe, so it has no password.
  inside = n: r: { lib, pkgs, ... }: {
    networking.hostName = n;
    time.timeZone = config.time.timeZone;
    system.stateVersion = config.system.stateVersion;
    nix.enable = false;
    boot.kernelPackages = config.boot.kernelPackages;
    # Loaded by name at start. (Otherwise the room has to discover its cards first, and on a very slow PC that failed.)
    boot.kernelModules = [ "virtio_net" ];
    environment.systemPackages = map (p: lib.attrByPath (lib.splitString "." p) (throw "golem.rooms.${n}: NixOS has no program called ${p}") pkgs) r.programs;
    users.users.root.initialHashedPassword = "";
    security.pam.services.sshd.allowNullPassword = true;
    services.openssh = {
      enable = true;
      openFirewall = false;
      listenAddresses = [{ addr = "127.0.0.1"; }];
      settings = { PermitRootLogin = "yes"; PermitEmptyPasswords = true; };
    };
    systemd.network.networks."20-net" = lib.mkIf (n != "net") { matchConfig.Name = "en* eth*"; networkConfig.DHCP = "ipv4"; };
    microvm = {
      hypervisor = "qemu";
      mem = if r.memory == 2048 then 2049 else r.memory;       # QEMU hangs at exactly 2048 (microvm.nix issue 171)
      vcpu = r.processors;
      cpu = lib.mkIf (!cfg.kvm) "max";
      # q35: an ordinary modern PC. (microvm.nix's own smaller kind starts a second sooner, but can't take every kind of
      # hardware, and didn't always start in our tests.) The line below is what microvm.nix would write by itself, with
      # two changes: a q35 has a keyboard chip of its own, and microvm.nix always adds one. With two of them the room's
      # kernel hangs while starting, so q35's own is switched off. And without kvm (GitHub's test) the processor's help
      # isn't used even where it's offered.
      qemu.machine = "q35";
      qemu.machineOpts = { accel = if cfg.kvm then "kvm:tcg" else "tcg"; mem-merge = "on"; acpi = "on"; i8042 = "off"; };
      qemu.package = pkgs.qemu_kvm;
      socket = "${n}.sock";
      vsock.cid = number n;
      extraArgsScript = "${pkgs.coreutils}/bin/cat /run/rooms/${n}.args";
      # Its disk is the save. Its programs are on a second, read-only disk of their own, so it never sees the
      # mainframe's /nix/store.
      volumes = [{ image = "disk.img"; mountPoint = "/"; size = r.disk * 1024; fsType = "ext4"; }];
      storeOnDisk = true;
      interfaces = lib.optional r.internet { type = "tap"; id = tap n; mac = card n; }
        ++ lib.optional (n == "net") { type = "tap"; id = "up0"; mac = "02:60:1e:00:01:03"; };
      shares = lib.imap0 (i: f: {
        proto = "9p"; tag = "share${toString i}"; source = f.path; mountPoint = f.at; readOnly = !f.write; securityModel = "none";
      }) r.folders;
    };
  };
  # A room with the graphics card gets NVIDIA's driver inside, for AI work.
  aiInside = r: { config, lib, ... }: lib.mkIf r.gpu {
    hardware.graphics.enable = true;
    services.xserver.videoDrivers = [ "nvidia" ];
    hardware.nvidia.open = true;
    hardware.nvidia.package = config.boot.kernelPackages.nvidiaPackages.stable;
  };
  golemRoom = n: r: (import (pkgs.path + "/nixos/lib/eval-config.nix") {
    system = null;
    modules = [ microvm.nixosModules.microvm { nixpkgs.pkgs = pkgs; } (inside n r) (aiInside r) r.config ];
  }).config;

  # An empty PC for another system. Put its install image at /rooms/NAME/install.iso and it starts from that.
  # Everything in it is of a kind Windows knows without extra drivers. uefi/tpm: Windows 11 insists on both.
  otherRunner = n: r: pkgs.writeShellScript "room-${n}" ''
    PATH=${lib.makeBinPath [ pkgs.coreutils pkgs.swtpm pkgs.qemu_kvm ]}
    [ -e disk.img ] || truncate -s ${toString r.disk}G disk.img
    [ -e uefi.fd ] || install -m 600 ${pkgs.OVMFFull.fd}/FV/OVMF_VARS.fd uefi.fd
    mkdir -p tpm
    swtpm socket --tpm2 --tpmstate dir=tpm --ctrl type=unixio,path=tpm.sock --daemon
    cd=""; [ -e /rooms/${n}/install.iso ] && cd="-drive file=/rooms/${n}/install.iso,media=cdrom,readonly=on"
    exec qemu-system-x86_64 -name ${n} -nodefaults -sandbox on \
      -machine q35,smm=on,accel=${if cfg.kvm then "kvm" else "tcg"} \
      -cpu ${if cfg.kvm then "host,hv_relaxed,hv_vapic,hv_spinlocks=0x1fff,hv_time" else "max"} \
      -smp ${toString r.processors} -m ${toString r.memory}M \
      -global driver=cfi.pflash01,property=secure,value=on \
      -drive if=pflash,format=raw,readonly=on,file=${pkgs.OVMFFull.fd}/FV/OVMF_CODE.fd \
      -drive if=pflash,format=raw,file=uefi.fd \
      -drive id=disk,if=none,format=raw,file=disk.img,discard=unmap -device nvme,serial=golem,drive=disk $cd \
      -chardev socket,id=tpm,path=tpm.sock -tpmdev emulator,id=tpm0,chardev=tpm -device tpm-crb,tpmdev=tpm0 \
      ${lib.optionalString r.internet "-netdev tap,id=net,ifname=${tap n},script=no,downscript=no -device e1000e,netdev=net,mac=${card n}"} \
      -device qemu-xhci,id=input -device usb-tablet,bus=input.0 -device usb-kbd,bus=input.0 \
      -vga std -display none -vnc unix:screen.sock -qmp unix:${n}.sock,server,nowait \
      $(cat /run/rooms/${n}.args)
  '';

  # ---- 3. Its settings, for mantle and room ------------------------------------------------------------------------------
  settings = n: r: lib.toShellVars {
    KIND = r.kind; MEMORY = toString r.memory; PROCESSORS = toString r.processors; KEEP = yes r.keep; INTERNET = yes r.internet;
    SOUND = yes r.sound; MIC = yes r.mic; CAMERA = yes r.camera; OWNS_WIFI = yes (n == "net" && cfg.netOwnsWifi);
    PCI = toString (r.pci ++ lib.optionals r.gpu config.golem.vfio.ids);
    USB = toString r.usb;
    STAYS = toString config.golem.vfio.ids;
    FOLDERS = lib.concatMapStringsSep " " (f: f.path + (if f.write then "(rw)" else "(r)")) r.folders;
    TAP = tap n; CID = toString (number n); MAINFRAME_KEEPS = toString cfg.mainframeKeeps;
    RUNNER = toString (if r.kind == "golem" then (golemRoom n r).microvm.declaredRunner + "/bin/microvm-run" else otherRunner n r);
    SSH_PROXY = "${pkgs.systemd}/lib/systemd/systemd-ssh-proxy";
  } + "\n";

  tools = pkgs.runCommand "mantle-of-lies" { nativeBuildInputs = [ pkgs.makeWrapper ]; buildInputs = [ pkgs.bash ]; } ''
    mkdir -p $out/bin
    for p in mantle room; do
      install -m 755 ${code}/$p $out/bin/$p; patchShebangs $out/bin/$p
      wrapProgram $out/bin/$p --prefix PATH : ${lib.makeBinPath (with pkgs; [ coreutils findutils gnugrep gnused gawk iproute2
        pciutils kmod btrfs-progs socat openssh systemd networkmanager util-linux nix wlvncc foot ])}:$out/bin \
        --set CONFIG_AWK ${code}/config.awk
    done
  '';

  # ---- 4. The services ------------------------------------------------------------------------------------------------------
  outside = "+${pkgs.util-linux}/bin/nsenter --target 1 --mount -- ${tools}/bin/room";
  others = n: map (o: "room-${o}.service") (lib.remove n names);
  service = n: r: {
    description = "Mantle of Lies: room ${n}";
    # One save at a time: starting a room stops the one before. Only the net room runs beside it.
    conflicts = lib.optionals (n != "net") (others n);
    after = [ "network.target" "systemd-tmpfiles-setup.service" ] ++ lib.optionals (n != "net") (others n ++ [ "room-net.service" ]);
    wants = lib.optional (n != "net" && r.internet) "room-net.service";
    wantedBy = lib.optional (n == "net") "multi-user.target";
    restartIfChanged = n == "net";      # a rebuild never kills the room you're in
    serviceConfig = {
      # "outside": up and down are the mainframe's own work, so they run outside the walls ("+": with full rights;
      # nsenter: seeing the mainframe's real folders). The virtual PC itself runs inside the walls.
      ExecStartPre = "${outside} up ${n}";
      ExecStart = "${tools}/bin/room run ${n}";
      ExecStop = "${tools}/bin/room off ${n}";
      ExecStopPost = "${outside} down ${n}";
      TimeoutStopSec = 90;
      Restart = if n == "net" then "on-failure" else "no";
      RestartSec = 5;
      # The walls: the whole system read-only; your files (/root, /home, /src) not there at all, except its shared folders.
      ProtectSystem = "strict";
      ProtectHome = "tmpfs";
      TemporaryFileSystem = [ "/rooms" "/src" ];
      BindPaths = [ "/rooms/${n}" ] ++ map (f: f.path) (lib.filter (f: f.write) r.folders);
      BindReadOnlyPaths = map (f: f.path) (lib.filter (f: !f.write) r.folders);
      PrivateTmp = true;
      NoNewPrivileges = true;
      ProtectKernelModules = true;
      ProtectKernelTunables = !(hands n r);      # real hardware is handed over through /sys
      ProtectControlGroups = true;
      ProtectClock = true;
      RestrictSUIDSGID = true;
      RestrictRealtime = true;
      RestrictNamespaces = true;
      LockPersonality = true;
      RestrictAddressFamilies = [ "AF_UNIX" "AF_NETLINK" ];   # it can't open the mainframe's network, only its own cable
      # Limits, held by the mainframe: its memory plus a little for QEMU itself, and its cores.
      MemoryMax = "${toString (r.memory + 768)}M";
      CPUQuota = "${toString (r.processors * 100 + 50)}%";
      LimitMEMLOCK = "infinity";
    };
  };
in
{
  options.golem.mantle = {
    enable = mkEnableOption "Mantle of Lies: rooms (virtual PCs) for everything that isn't the mainframe";
    mainframeKeeps = mkOption { type = types.ints.unsigned; default = 700; description = "MB of memory the mainframe always keeps for itself."; };
    netOwnsWifi = mkOption { type = types.bool; default = true; description = "The net room takes the Wi-Fi card (when this PC can hand it over; it comes back when the net room stops)."; };
    kvm = mkOption { type = types.bool; default = true; internal = true; description = "false: without the processor's help, very slow (GitHub's test)."; };
  };
  options.golem.rooms = mkOption { type = types.attrsOf (types.submodule roomOptions); default = { }; description = "The rooms."; };

  config = lib.mkMerge [
  # The command is always there; while Mantle is off it says how to switch it on.
  { environment.systemPackages = [ tools ]; }
  (lib.mkIf cfg.enable {
    golem.vm.enable = lib.mkForce true;     # rooms are virtual PCs: whatever that switch says, KVM/QEMU is needed
    assertions = lib.concatLists (lib.mapAttrsToList (n: r: [
      { assertion = n != "net" && n != "mainframe" && builtins.match "[a-z][a-z0-9-]*" n != null; message = "golem.rooms.${n}: a room's name has small letters, numbers and - (net and mainframe are taken)."; }
      { assertion = r.gpu -> config.golem.vfio.enable; message = "golem.rooms.${n}.gpu: switch on golem.vfio and put the card's ids in golem.vfio.ids."; }
      { assertion = r.mic -> r.sound; message = "golem.rooms.${n}.mic needs sound = true too."; }
      { assertion = r.kind == "other" -> r.folders == [ ] && r.programs == [ ]; message = "golem.rooms.${n}: folders and programs work in golem rooms only."; }
    ]) config.golem.rooms);

    environment.etc = lib.mapAttrs' (n: r: lib.nameValuePair "mantle/${n}" { text = settings n r; }) rooms
      # What is inside each golem room, so `eye` shows the rooms' programs on the map too.
      // lib.mapAttrs' (n: r: lib.nameValuePair "mantle/.inside/${n}" { source = (golemRoom n r).system.build.toplevel; })
        (lib.filterAttrs (_: r: r.kind == "golem") rooms)
      // { "mantle/.mainframe".text = "MAINFRAME_KEEPS=${toString cfg.mainframeKeeps}\n"; };
    systemd.services = lib.mapAttrs' (n: r: lib.nameValuePair "room-${n}" (service n r)) rooms;
    systemd.tmpfiles.rules = [ "d /rooms 0700 root root -" "d /run/rooms 0700 root root -" "d /src 0755 root root -" ]
      ++ map (n: "d /rooms/${n} 0700 root root -") (names ++ [ "net" ])
      ++ lib.concatLists (lib.mapAttrsToList (_: r: map (f: "d ${f.path} - - - -") r.folders) rooms);

    boot.kernelModules = [ "vhost_vsock" "tun" ];
    # The walls between devices, needed to hand over the Wi-Fi card (Intel's are off unless asked for).
    boot.kernelParams = [ "intel_iommu=on" "iommu=pt" ];

    # ---- 5. The two switches (bridges), and the rules --------------------------------------------------------------------
    # Their high route number means: the mainframe goes out through the net room only when it has no connection of its
    # own left, i.e. when the net room owns the Wi-Fi card.
    networking.networkmanager.unmanaged = [ "interface-name:vm*" "interface-name:up0" ];
    networking.networkmanager.ensureProfiles.profiles = {
      rooms = {
        connection = { id = "rooms"; type = "bridge"; interface-name = "rooms"; autoconnect = true; };
        bridge.stp = false;
        ipv6.method = "disabled";
        ipv4 = { method = "manual"; address1 = "10.5.0.2/24,10.5.0.1"; dns = "10.5.0.1;"; dns-priority = 200; route-metric = 5000; };
      };
      uplink = {
        connection = { id = "uplink"; type = "bridge"; interface-name = "uplink"; autoconnect = true; };
        bridge.stp = false;
        ipv6.method = "disabled";
        ipv4 = { method = "manual"; address1 = "10.6.0.1/24"; never-default = true; };
      };
    };
    boot.kernel.sysctl."net.ipv4.ip_forward" = 1;
    networking.nftables.enable = true;
    networking.nftables.tables.mantle = {
      family = "inet";
      content = ''
        # Rooms never pass through the mainframe, only through the net room.
        chain through { type filter hook forward priority -5;
          iifname "rooms" drop
          oifname "rooms" drop
        }
        chain out { type nat hook postrouting priority 100; iifname "uplink" masquerade; }
      '';
    };
  })
  ];
}
