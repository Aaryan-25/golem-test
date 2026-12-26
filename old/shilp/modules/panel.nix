# The graphical Control Panel (Super+Z): a full-screen pause menu over the veil.
#   ZONES    every app's zone and limits
#   RUNNING  apps running in zones now (close them)
#   KEYS     what every key does (press the new keys to change one)
#   STATUS   battery, Wi-Fi, RAM, pendrive, CPU, heat, brightness, volume (like a game HUD)
#   ALERT    when the red alert appears, how it is dismissed, its sound (~/shilp/alerts.conf)
#   LOOK     palettes, colours, veil, wallpaper, lock screen, effects, fonts, focus line
#            (~/shilp/look.conf; applies at once, no rebuild)
#   TRUTH    the truth log: filters, search, any of the last 30 days, live
#   SERVICES what runs in the background; start/stop after your password (system ones hidden)
# Keyboard only. Changes wait until you press A and type your password.
# Game effects: pages dissolve into motes that gather into the next page, a sigil
# behind each page, zone icons, soft sounds. Each can be turned off on the LOOK page.
#
# - shilp-control         draws the panel (panel/panel.c)
# - shilp-panel-ctl       does every read and change, with the same rules (shared libs)
#                         as the text panels, so both always agree
# - shilp-control-window  opens the panel in the current face (Shadow or Negative).
#                         If it ever fails to open, a red alert says so (and the truth log).
# - shilp-svc             a tiny root helper: starts/stops SYSTEM services after your password.
{ pkgs, config, ... }:
let
  s = import ../settings.nix;
  control = pkgs.callPackage ../panel/package.nix { };

  # shilp-svc: the panel's root helper, only after your password is right. It can: start,
  # stop or restart a SYSTEM service; set the CPU mode; choose or delete a save slot (never
  # the newest three or the one in use); free space. Every use goes to the truth log.
  svcHelper = pkgs.writeShellScript "shilp-svc" ''
    export PATH=${pkgs.lib.makeBinPath (with pkgs; [ coreutils systemd util-linux gnugrep gnused findutils nix ])}
    read -r -t 10 pw || exit 0
    read -r -t 10 a u || exit 0
    P=/nix/var/nix/profiles/system
    case "$a" in
      start|stop|restart) [[ "$u" =~ ^[A-Za-z0-9@._:-]+\.service$ ]] || { echo "Not a service name."; exit 0; } ;;
      governor) g=/sys/devices/system/cpu/cpu0/cpufreq/scaling_available_governors
                if ! { [ -e "$g" ] && grep -qw -- "$u" "$g"; }; then echo "This CPU has no mode called $u."; exit 0; fi ;;
      slot-boot|slot-delete) if ! { [[ "$u" =~ ^[0-9]+$ ]] && [ -e "$P-$u-link" ]; }; then echo "No such save slot."; exit 0; fi ;;
      gc) ;;
      *) echo "Not something Shilp does from the panel."; exit 0 ;;
    esac
    if ! printf '%s\0' "$pw" | ${config.security.pam.package}/bin/unix_chkpwd ${s.user} nonull >/dev/null 2>&1; then
      sleep 2; logger -t zone "PASSWORD wrong (Control Panel, $a)"; echo NO; exit 0
    fi
    unset pw
    case "$a" in
      start|stop|restart)
        if systemctl "$a" "$u" >/dev/null 2>&1; then
          case "$a" in stop) w=stopped ;; start) w=started ;; *) w=restarted ;; esac
          logger -t zone "SERVICE $w (system): $u"; echo OK
        else
          logger -t zone "SERVICE could not $a (system): $u"; echo "systemd could not $a $u."
        fi ;;
      governor)
        for g in /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor; do echo "$u" > "$g"; done
        logger -t zone "PANEL CPU mode set to $u"; echo OK ;;
      slot-boot)
        if nix-env -p "$P" --switch-generation "$u" >/dev/null 2>&1 && "$P/bin/switch-to-configuration" boot >/dev/null 2>&1; then
          logger -t zone "PANEL save slot $u will start next time"; echo OK
        else echo "Could not make slot $u the next one."; fi ;;
      slot-delete)
        newest=$(find /nix/var/nix/profiles -maxdepth 1 -name 'system-*-link' | sed 's/.*system-\([0-9]*\)-link/\1/' | sort -n | tail -n 3)
        cur=$(readlink -f /run/current-system); boot=$(readlink -f /run/booted-system); def=$(readlink -f "$P")
        me=$(readlink -f "$P-$u-link")
        if grep -qx "$u" <<< "$newest" || [ "$me" = "$cur" ] || [ "$me" = "$boot" ] || [ "$me" = "$def" ]; then
          echo "Slot $u is one of the newest three, or in use. It stays."; exit 0
        fi
        if nix-env -p "$P" --delete-generations "$u" >/dev/null 2>&1 && "$P/bin/switch-to-configuration" boot >/dev/null 2>&1; then
          logger -t zone "PANEL save slot $u deleted"; echo OK
        else echo "Could not delete slot $u."; fi ;;
      gc)
        if systemd-run --no-block --unit=shilp-gc --description="Shilp: free space (nix-store --gc)" nix-store --gc >/dev/null 2>&1; then
          logger -t zone "PANEL freeing space started"; echo OK
        else echo "Freeing space is already running."; fi ;;
    esac
  '';

  ctl = pkgs.writeShellApplication {
    name = "shilp-panel-ctl";
    excludeShellChecks = [ "SC2154" "SC2088" ];   # P_*/KK from the libs; "~/" matched on purpose
    runtimeInputs = with pkgs; [ coreutils systemd gnused gnugrep diffutils gawk socat util-linux
                                 procps wireplumber pulseaudio jq xorg.xrandr brightnessctl git findutils ];
    # shilp-alert (the test alert) comes from the system's own PATH
    text = builtins.readFile ../panel/panel-ctl.sh;
  };

  # shilp-outside: the few things the panel asks for that the GREEN sandbox can't reach
  # (it blocks the system bus): Wi-Fi, power, the system's services list. A fixed list;
  # nothing else. The panel runs it with systemd-run --user, so it is logged as a unit.
  outside = pkgs.writeShellApplication {
    name = "shilp-outside";
    runtimeInputs = with pkgs; [ coreutils networkmanager systemd gawk util-linux bspwm ];
    text = ''
      case "''${1:-}" in
        wifi-state) printf '%s\t%s\n' "$(nmcli radio wifi 2>/dev/null || echo unknown)" \
                      "$(nmcli -t -f NAME,TYPE connection show --active 2>/dev/null | awk -F: '$2 != "loopback" { print $1; exit }')" ;;
        system-services) systemctl --system list-units --type=service --all --plain --no-legend 2>/dev/null |
                      awk '$2 == "loaded" { u = $1; st = $3 "/" $4; $1 = $2 = $3 = $4 = ""; sub(/^ +/, ""); print u "\t" st "\t" $0 }' ;;
        wifi-toggle) exec /run/current-system/sw/bin/shilp-wifi ;;
        lock) exec /run/current-system/sw/bin/shilp-lock key ;;
        sleep) logger -t zone "POWER sleep (Control Panel)"; exec systemctl suspend ;;
        restart) logger -t zone "POWER restart (Control Panel)"; exec systemctl reboot ;;
        poweroff) logger -t zone "POWER shut down (Control Panel)"; exec systemctl poweroff ;;
        logout) logger -t zone "POWER log out (Control Panel)"; exec bspc quit ;;
        mode-toggle) exec /run/current-system/sw/bin/shilp-mode toggle ;;
        *) echo "shilp-outside: not allowed: ''${1:-}" >&2; exit 2 ;;
      esac
    '';
  };

  window = pkgs.writeShellApplication {
    name = "shilp-control-window";
    runtimeInputs = with pkgs; [ coreutils util-linux alsa-utils ];   # aplay: the panel's sounds
    text = ''
      tab=''${1:-zones}
      flag=(); [ "$(cat "$HOME/.cache/shilp/mode" 2>/dev/null)" = negative ] && flag=(--negative)
      rc=0
      ${control}/bin/shilp-control --tab "$tab" "''${flag[@]}" || rc=$?
      [ "$rc" = 0 ] && exit 0
      logger -t zone "PANEL could not open (error $rc)"
      shilp-alert "The Control Panel could not open (error $rc). The truth log (Super+T) has more." || true
    '';
  };
in {
  environment.systemPackages = [ control ctl window outside ];
  environment.etc."shilp/codex.txt".source = ../panel/codex.txt;

  systemd.sockets.shilp-svc = {
    description = "Shilp: service starter for the Control Panel";
    wantedBy = [ "sockets.target" ];
    listenStreams = [ "/run/shilp-svc.sock" ];
    socketConfig = { Accept = true; SocketUser = s.user; SocketMode = "0600"; MaxConnections = 2; };
  };
  systemd.services."shilp-svc@" = {
    description = "Shilp: start/stop a service (password checked)";
    serviceConfig = {
      ExecStart = svcHelper;
      StandardInput = "socket";
      StandardOutput = "socket";
      StandardError = "journal";
      PrivateNetwork = true;
    };
  };
}
