# The desktop. Power on -> the login screen (the veil). Type your password -> the desktop.
# No bars, no icons. Windows tile (modules/windows.nix). Keys are in ~/shilp/keys.conf.
{ pkgs, ... }:
let

  # The Control Panel (modules/panel.nix) runs in the GREEN zone, so it shows up in
  # Running apps and in the truth log like any app. Super+K opens it on the KEYS page.
  keysWindow = pkgs.writeShellScriptBin "shilp-keys-window" ''
    exec shilp-control-window keys
  '';
  panel = pkgs.writeShellScriptBin "shilp-panel" ''
    exec zone green shilp-control-window "$@"
  '';

  showKeys = pkgs.writeShellScriptBin "shilp-keys" ''
    exec shilp-term -name shilp-panel -T "Keys" -geometry 74x28 -e ${pkgs.bash}/bin/bash -c \
      'cat "$HOME/.cache/shilp/keys.txt"; printf "\n  Press any key to close."; read -rsn1'
  '';

  # The launcher (bottom left). Type:
  #   an app name   -> opens it in its zone (an app with no settings asks its zone once)
  #   12*18 or =... -> a calculation
  #   /name         -> finds files by name and opens their folder
  #   >command      -> runs a command in a terminal (logged)
  # Matching is forgiving: letters in order are enough ("ffx" finds firefox).
  launch = pkgs.writeShellApplication {
    name = "shilp-launch";
    runtimeInputs = with pkgs; [ coreutils dmenu findutils bc util-linux ];
    text = ''
      say() { rofi -e "$1" -theme /etc/shilp/rofi/shilp.rasi; }
      q=$(dmenu_path | shilp-menu -i -matching fuzzy -p "OPEN" \
            -mesg "app   ·   12*18   ·   /file   ·   >command") || exit 0
      sum_re='^[0-9.(][0-9 .+*/^%()-]*[-+*/^%][0-9 .+*/^%()-]*$'
      only_re='^[0-9 .+*/^%()-]+$'
      kind=$q
      if [[ "$q" =~ $sum_re ]]; then kind="=$q"; fi
      case "$kind" in
        "") exit 0 ;;
        "="*)
          e=''${q#=}
          if [[ "$e" =~ $only_re ]]; then
            say "$e  =  $(printf '%s\n' "$e" | bc -l 2>/dev/null | sed 's/\.\?0*$//')"
          else say "Not a calculation: $e"; fi ;;
        /*)
          s=''${q#/}; [ -n "$s" ] || exit 0
          f=$(find "$HOME" \( -path "$HOME/.cache" -o -path "$HOME/.zones" \) -prune -o \
                -iname "*$s*" -print 2>/dev/null | head -300 | sed "s|^$HOME|~|" \
              | shilp-menu -i -matching fuzzy -p "FIND $s") || exit 0
          f=''${f/#\~/$HOME}
          if [ -d "$f" ]; then d=$f; else d=$(dirname "$f"); fi
          exec zone pcmanfm "$d" ;;
        ">"*)
          cmd=''${q#>}
          logger -t zone "COMMAND from the launcher: $cmd"
          exec shilp-term -T "$cmd" -e bash -c "$cmd; echo; read -rsn1 -p '  Press any key to close.'" ;;
        *)
          app=''${q%% *}
          if ! [[ "$app" =~ ^[A-Za-z0-9._+-]+$ ]] || ! command -v "$app" >/dev/null; then
            say "Nothing called $q. (Use >$q to run it as a command.)"; exit 0
          fi
          z=$(zone --which "$app")
          if [ -z "$z" ]; then
            z=$(printf '%s\n' red offline yellow green | shilp-menu -i -p "ZONE FOR $app") || exit 0
            zone --remember "$z" "$app"
          fi
          exec zone "$app" ;;
      esac
    '';
  };

  status = pkgs.writeShellApplication {
    name = "shilp-status";
    runtimeInputs = with pkgs; [ coreutils networkmanager gawk procps ];
    text = ''
      bat=$(cat /sys/class/power_supply/BAT*/capacity 2>/dev/null || echo "?")
      st=$(cat /sys/class/power_supply/BAT*/status 2>/dev/null || echo "")
      wifi=$(nmcli radio wifi 2>/dev/null || echo "?")
      net=$(nmcli -t -f NAME connection show --active 2>/dev/null | head -n1)
      mem=$(free -m | awk '/Mem:/ {print $3 " / " $2 " MB"}')
      printf '%s\n' "$(date '+%a, %d %b   %I:%M:%S %p')" "BATTERY  $bat%  $st" \
        "WI-FI  $wifi  ''${net:-}" "RAM  $mem" | shilp-menu -l 4 -p "STATUS" >/dev/null || true
    '';
  };
in {
  services.xserver = {
    enable = true;
    displayManager.startx = { enable = true; generateScript = true; };
    windowManager.session = [{
      name = "shilp";
      start = ''
        shilp-mode start                         # the face chosen in look.conf
        shilp-panel-ctl display-apply || true    # your screen settings (Control Panel, DISPLAY)
        xsetroot -cursor_name left_ptr
        xset s off; xset dpms 0 0 600            # screen off after 10 min, never auto-lock
        # Login: nothing else starts until the password is right. If the lock
        # screen can't start, the session ends instead of opening unlocked.
        shilp-lock login || exit 1
        shilp-keys-apply
        shilp-mode apply
        shilp-wallpaper &                        # on or off: look.conf (Control Panel, LOOK)
        systemctl --user import-environment DISPLAY XAUTHORITY
        systemctl --user restart shilp-alertd
        xss-lock -- shilp-sleep-lock &
        sxhkd -c "$HOME/.cache/shilp/sxhkdrc" &
        bspwm -c /etc/shilp/bspwmrc &
        waitPID=$!
      '';
    }];
  };
  services.displayManager.defaultSession = "none+shilp";

  # After the automatic login on the first screen, the graphical session starts.
  environment.loginShellInit = ''
    if [ "$(tty)" = /dev/tty1 ] && [ -z "''${DISPLAY:-}" ]; then exec startx >/dev/null 2>&1; fi
  '';

  environment.systemPackages = with pkgs; [
    xsetroot xset keysWindow panel showKeys launch status
    firefox pcmanfm   # browser (YELLOW) and file manager (GREEN)
  ];
}
