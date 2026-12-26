# Shadow Lantern: everything both the pendrive and the installed system have.
{ config, pkgs, lib, modulesPath, version, ... }:
let
  p = import ./packages.nix { inherit pkgs version; };
  user = "shadow";
  i3config = pkgs.writeText "i3-shadow" ''
    # Shadow Lantern's window manager: invisible. Every window fills the screen; FATE floats above.
    font pango:DejaVu Sans 10
    default_border none
    default_floating_border none
    hide_edge_borders both
    focus_follows_mouse no
    workspace_auto_back_and_forth yes
    for_window [class=".*"] fullscreen enable
    for_window [class="fate"] fullscreen disable, floating enable
    include ~/.config/i3/keys
    exec --no-startup-id shadow-session
  '';
  session = pkgs.writeShellScriptBin "shadow-session" ''
    # Everything that starts with you: your settings, your keys, the idle timer, red alerts, and FATE.
    xset s off -dpms
    xsetroot -solid black
    shadow-apply
    shadow-keys
    systemctl --user import-environment DISPLAY XAUTHORITY
    systemctl --user restart shadow-idle.service
    shadow-alertd &
    exec fate --daemon
  '';
  update = pkgs.writeShellScriptBin "shadow-update" ''
    # shadow-update: the newest Shadow Lantern from GitHub, built and switched to. Your files and settings stay.
    exec nixos-rebuild switch --flake "''${1:-github:Aaryan-25/shadow-lantern}#shadow-lantern" --refresh
  '';
in
{
  imports = [ "${modulesPath}/profiles/all-hardware.nix" ];   # drivers for nearly every laptop, chosen at start

  system.stateVersion = "26.05";
  nix.settings.experimental-features = [ "nix-command" "flakes" ];
  environment.etc."shadow-lantern/version".text = version;
  environment.etc."shadow-lantern/fate.conf".source = ../fate/fate.conf;

  # ---- start: quiet and quick
  boot.kernelPackages = pkgs.linuxPackages_latest;
  boot.kernelParams = [ "quiet" "udev.log_level=3" ];
  boot.consoleLogLevel = lib.mkDefault 3;
  boot.initrd.verbose = false;
  boot.loader.timeout = lib.mkDefault 1;

  # ---- the parts of the laptop
  hardware.enableRedistributableFirmware = true;
  hardware.cpu.intel.updateMicrocode = true;
  hardware.cpu.amd.updateMicrocode = true;
  hardware.graphics.enable = true;
  hardware.bluetooth = { enable = true; powerOnBoot = false; };
  services.power-profiles-daemon.enable = true;
  services.upower.enable = true;
  services.libinput.enable = true;
  services.pipewire = { enable = true; pulse.enable = true; alsa.enable = true; wireplumber.enable = true; };
  security.rtkit.enable = true;
  networking.networkmanager.enable = true;
  networking.hostName = "shadow-lantern";
  zramSwap.enable = true;
  services.logind.settings.Login = { HandleLidSwitch = "suspend"; HandlePowerKey = "suspend"; };

  # ---- you: one account, no password asked for anything in FATE (sudo never asks)
  users.users.${user} = {
    isNormalUser = true;
    description = "Shadow Lantern";
    extraGroups = [ "wheel" "networkmanager" "video" "audio" "input" ];
    initialPassword = "arise";
  };
  security.sudo.wheelNeedsPassword = false;
  time.timeZone = null;                                   # set by the installer and FATE (timedatectl)

  # A quiet prompt in the shadow realm's greys: the folder, then ›
  programs.bash.promptInit = ''
    PS1='\[\e[38;5;245m\]\w\[\e[0m\] \[\e[97m\]›\[\e[0m\] '
  '';

  # ---- the screen: X11, an invisible i3, logged in straight away
  services.xserver = {
    enable = true;
    xkb.layout = "us";
    displayManager.lightdm = { enable = true; greeter.enable = false; };
    windowManager.i3 = { enable = true; configFile = i3config; };
  };
  services.displayManager = { autoLogin = { enable = true; inherit user; }; defaultSession = "none+i3"; };
  services.xserver.displayManager.lightdm.greeters.gtk.enable = lib.mkForce false;
  programs.i3lock.enable = true;
  fonts.packages = [ p.runes pkgs.dejavu_fonts ];
  environment.variables = {
    GOLEM_RUNES = "${p.runes}/share/fonts/truetype/GolemRunes.ttf";
    NEEDLE_MONO = "${pkgs.dejavu_fonts}/share/fonts/truetype/DejaVuSansMono.ttf";
    FATE_LIB = "${p.fate}/share/fate";
    EDITOR = "needle";
  };

  environment.systemPackages = [ p.fate p.needle p.lite-xl-crt p.helpers session update ] ++ (with pkgs; [
    i3 xcape xmodmap xset xsetroot xinput setxkbmap xrandr
    xidlehook brightnessctl pamixer pulseaudio alsa-utils bluez networkmanager power-profiles-daemon
    procps psmisc gawk coreutils util-linux pciutils usbutils git curl htop file unzip
  ]);

  systemd.user.services.shadow-idle = {
    description = "Dim, lock and sleep after your idle times";
    serviceConfig = { ExecStart = "${p.helpers}/bin/shadow-idle"; Restart = "on-failure"; };
    path = [ p.helpers pkgs.xidlehook pkgs.brightnessctl pkgs.i3lock pkgs.systemd pkgs.coreutils pkgs.gawk ];
  };

  # What you set in FATE that must survive a restart: the laptop's name, the charge limit, the time zone.
  systemd.services.shadow-keep = {
    description = "Shadow Lantern: put back what you set in FATE";
    wantedBy = [ "multi-user.target" ];
    after = [ "systemd-timedated.service" ];
    serviceConfig.Type = "oneshot";
    path = [ pkgs.coreutils pkgs.nettools pkgs.systemd ];
    script = ''
      d=/var/lib/shadow
      [ -s $d/hostname ] && hostname "$(cat $d/hostname)"
      for b in /sys/class/power_supply/BAT*/charge_control_end_threshold; do
        [ -s $d/charge-limit ] && [ -w "$b" ] && cat $d/charge-limit > "$b" || true
      done
      if [ -s $d/timezone ]; then timedatectl set-timezone "$(cat $d/timezone)" && rm $d/timezone; fi
      true
    '';
  };

  # Every new account starts with FATE's starter file.
  system.activationScripts.shadowFate = {
    deps = [ "users" ];
    text = ''
      for h in /home/*; do
        [ -d "$h" ] || continue
        u=$(stat -c %U "$h"); g=$(stat -c %G "$h")
        install -d -o "$u" -g "$g" "$h/.config" "$h/.config/shadow"
        [ -e "$h/.config/shadow/fate.conf" ] || install -m 644 -o "$u" -g "$g" ${../fate/fate.conf} "$h/.config/shadow/fate.conf"
      done
    '';
  };
}
