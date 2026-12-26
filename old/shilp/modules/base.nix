# The base system: hardware, network, user, and "nothing happens behind your back".
{ pkgs, ... }:
let
  s = import ../settings.nix;

  # Firmware for the Dell Latitude 3180 only: Intel AC-7265 Wi-Fi + Bluetooth,
  # Intel HD 500 (Apollo Lake) graphics. The build fails if the Wi-Fi file is missing.
  laptopFirmware = pkgs.runCommand "shilp-firmware" { } ''
    src=${pkgs.linux-firmware}/lib/firmware
    mkdir -p $out/lib/firmware
    cd $src
    # Files are found wherever they live (their folders have moved between versions);
    # names and links are kept as they are, so the kernel finds them.
    find . \( -name 'iwlwifi-7265*' -o -path '*i915/bxt_*' -o -name 'ibt-hw-37.8*' \) \
      \( -type f -o -type l \) | while read -r f; do
        install -D -m 644 "$f" "$out/lib/firmware/$f"   # follows links, keeps the name
      done
    echo "Firmware kept:"; (cd $out/lib/firmware && find . -type f | sort)
    find $out/lib/firmware -name 'iwlwifi-7265*' | grep -q .
  '';
in {
  nixpkgs.hostPlatform = "x86_64-linux";

  # --- Hardware: Dell Latitude 3180 (all Intel) ---
  # Only the firmware this laptop needs (Wi-Fi, Bluetooth, graphics) - keeps Shilp small.
  hardware.enableRedistributableFirmware = false;
  hardware.firmware = [ laptopFirmware ];
  hardware.wirelessRegulatoryDatabase = true;
  hardware.cpu.intel.updateMicrocode = true;
  hardware.graphics.enable = true;                # Intel HD 500
  hardware.graphics.extraPackages = [ pkgs.intel-media-driver ];
  boot.kernelModules = [ "kvm-intel" ];

  # 4 GB RAM: compressed swap in RAM, no swapping to the pendrive.
  zramSwap.enable = true;
  zramSwap.memoryPercent = 50;

  # --- Network: OFF until you turn it on (Super+N); nothing listens from outside ---
  networking.networkmanager.enable = true;
  systemd.services.shilp-wifi-off = {
    description = "Shilp: Wi-Fi off at startup";
    wantedBy = [ "multi-user.target" ];
    after = [ "NetworkManager.service" ];
    wants = [ "NetworkManager.service" ];
    serviceConfig = { Type = "oneshot"; ExecStart = "${pkgs.networkmanager}/bin/nmcli radio wifi off"; };
  };
  services.timesyncd.enable = false;      # no time sync over the internet
  networking.firewall.enable = true;      # all incoming connections refused
  networking.firewall.allowPing = false;

  # --- Silent boot: no menu, no text. Hold Shift (or press Esc) at power-on for the
  # menu of older versions. ---
  boot.loader.timeout = 1;               # nothing is shown; 1 second to catch Shift/Esc
  boot.loader.grub.timeoutStyle = "hidden";
  boot.consoleLogLevel = 0;
  boot.initrd.verbose = false;
  boot.kernelParams = [
    "quiet" "loglevel=3" "systemd.show_status=false" "rd.systemd.show_status=false"
    "udev.log_level=3" "rd.udev.log_level=3" "vt.global_cursor_default=0"
  ];

  # --- Time, language, keyboard ---
  time.timeZone = s.timeZone;
  i18n.defaultLocale = "en_IN";
  console.keyMap = s.keyboardLayout;
  services.xserver.xkb.layout = s.keyboardLayout;

  # --- Sound ---
  services.pipewire = { enable = true; pulse.enable = true; alsa.enable = true; };
  security.rtkit.enable = true;

  # --- Your account ---
  users.mutableUsers = true;   # password is set by you during install
  users.users.${s.user} = {
    isNormalUser = true;
    uid = 1000;
    extraGroups = [ "wheel" "networkmanager" "systemd-journal" ];
  };

  # Admin rights: password asked EVERY time, never remembered.
  security.sudo.execWheelOnly = true;
  security.sudo.extraConfig = "Defaults timestamp_timeout=0";

  # --- Truthful system: no automatic anything ---
  system.autoUpgrade.enable = false;   # updates only when you run shilp-rebuild
  nix.gc.automatic = false;            # cleanup only when you run shilp-clean
  services.printing.enable = false;
  services.avahi.enable = false;
  services.geoclue2.enable = false;
  nix.settings.experimental-features = [ "nix-command" "flakes" ];
  nix.settings.auto-optimise-store = true;

  environment.systemPackages = with pkgs; [
    git nano mc htop brightnessctl
    (writeShellScriptBin "shilp-rebuild" ''
      # Apply your recipe: everything in ~/shilp becomes the running system.
      set -e
      cd "$HOME/shilp"
      git add -A
      sudo nixos-rebuild switch --flake "$HOME/shilp#pendrive"
      git commit -qm "rebuild $(date '+%F %T')" || true
      echo "Done. Previous versions stay in the boot menu if anything breaks."
    '')
    (writeShellScriptBin "shilp-clean" ''
      # Delete old system versions you no longer need (frees pendrive space).
      sudo nix-collect-garbage --delete-older-than 14d
    '')
    (writeShellScriptBin "shilp-wifi" ''
      # Wi-Fi on/off (Super+N).
      if [ "$(nmcli radio wifi)" = enabled ]; then
        nmcli radio wifi off && logger -t zone "WIFI off"
      else
        nmcli radio wifi on && logger -t zone "WIFI on"
      fi
    '')
  ];
}
