# The two faces of the realm.
#   Shadow   (default): light on the void.
#   Negative          : ink on pale paper.
# Super+I switches. Menus, the desktop, window lines and the lock screen follow at once;
# terminals and panels opened after the switch follow too.
#
# The living wallpaper: the veil drifts on the desktop, but only while you can see it.
# It pauses (using no CPU) when the workspace has windows on it, and on battery below 20%.
# Colours, the focus line, the veil and the wallpaper come from ~/shilp/look.conf
# (Control Panel, LOOK). When that file changes, shilp-mode apply runs by itself.
{ pkgs, ... }:
let
  veil = pkgs.callPackage ../veil/package.nix { };

  mode = pkgs.writeShellApplication {
    name = "shilp-mode";
    runtimeInputs = with pkgs; [ coreutils bspwm xsetroot util-linux procps ];
    text = ''
      f="$HOME/.cache/shilp/mode"; mkdir -p "$(dirname "$f")"
      cur=$(cat "$f" 2>/dev/null || echo shadow)
      case "''${1:-apply}" in
        toggle)   if [ "$cur" = shadow ]; then cur=negative; else cur=shadow; fi ;;
        shadow|negative) cur=$1 ;;
        start)    cur=$(shilp-look get face) ;;      # the face chosen in look.conf
        get)      echo "$cur"; exit 0 ;;
        apply)    ;;
        *) echo "usage: shilp-mode toggle|shadow|negative|start|get|apply" >&2; exit 2 ;;
      esac
      echo "$cur" > "$f"
      read -r void shade mist text pale <<< "$(shilp-look colors "$cur")"
      fc=$(shilp-look get focus_color)
      case "$fc" in pale) fc=$pale ;; text) fc=$text ;; mist) fc=$mist ;; shade) fc=$shade ;; esac
      printf '* { void: %s; shade: %s; mist: %s; text: %s; pale: %s; shilpfont: "%s %s"; }\n' \
        "$void" "$shade" "$mist" "$text" "$pale" \
        "$(shilp-look get font)" "$(shilp-look get font_size)" > "$HOME/.cache/shilp/colors.rasi"
      if [ -n "''${DISPLAY:-}" ]; then
        xsetroot -solid "$void" 2>/dev/null || true
        bspc config border_width "$(shilp-look get focus_width)" 2>/dev/null || true
        bspc config focused_border_color "$fc" 2>/dev/null || true
        bspc config normal_border_color "$void" 2>/dev/null || true
        bspc config active_border_color "$void" 2>/dev/null || true
        pkill -USR1 -f shilp-wallpaper 2>/dev/null || true     # wallpaper restarts with the new look
      fi
      case "''${1:-apply}" in apply|start) ;; *) logger -t zone "MODE $cur" ;; esac
    '';
  };

  # The lock screen's living scene, with the look's veil settings.
  saver = pkgs.writeShellScriptBin "shilp-veil-saver" ''
    PATH=/run/current-system/sw/bin:$PATH
    mapfile -t a < <(shilp-look veil-args lock)
    exec ${veil}/bin/shilp-veil "''${a[@]}"
  '';

  wallpaper = pkgs.writeShellApplication {
    name = "shilp-wallpaper";
    runtimeInputs = with pkgs; [ coreutils bspwm procps xsetroot ];
    text = ''
      pid=""
      start() {
        if [ -n "$pid" ]; then kill -CONT "$pid" 2>/dev/null; kill "$pid" 2>/dev/null; fi
        pid=""; paused=0
        if [ "$(shilp-look get wall)" != on ]; then          # LOOK: wallpaper off = plain void
          read -r v _ <<< "$(shilp-look colors)"; xsetroot -solid "$v" 2>/dev/null || true; return 0
        fi
        mapfile -t a < <(shilp-look veil-args wall)
        ${veil}/bin/shilp-veil "''${a[@]}" &
        pid=$!
      }
      trap start USR1
      trap '[ -n "$pid" ] && kill "$pid"; exit 0' TERM INT
      start
      while true; do
        busy=0
        if [ "$(shilp-look get wall_pause_covered)" = on ] &&
           [ -n "$(bspc query -N -n .window -d focused 2>/dev/null)" ]; then busy=1; fi
        cap=$(cat /sys/class/power_supply/BAT*/capacity 2>/dev/null | head -n1 || echo 100)
        st=$(cat /sys/class/power_supply/BAT*/status 2>/dev/null | head -n1 || echo Full)
        [ "$st" = Discharging ] && [ "''${cap:-100}" -lt "$(shilp-look get wall_pause_battery)" ] && busy=1
        [ -n "$pid" ] || busy=0
        if [ "$busy" = 1 ] && [ "$paused" = 0 ]; then kill -STOP "$pid" 2>/dev/null; paused=1; fi
        if [ "$busy" = 0 ] && [ "$paused" = 1 ]; then kill -CONT "$pid" 2>/dev/null; paused=0; fi
        sleep 2 & wait $! || true
      done
    '';
  };
in {
  environment.systemPackages = [ mode saver wallpaper veil ];

  # Watcher: when look.conf changes (Control Panel, LOOK), the new look shows at once.
  systemd.user.paths.shilp-look = {
    wantedBy = [ "default.target" ];
    pathConfig.PathChanged = "%h/shilp/look.conf";
  };
  systemd.user.services.shilp-look = {
    description = "Apply ~/shilp/look.conf";
    path = [ "/run/current-system/sw" ];
    serviceConfig = { Type = "oneshot"; ExecStart = "${mode}/bin/shilp-mode apply"; };
  };
}
