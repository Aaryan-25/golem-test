# Power and hardware keys.
#   shilp-power       the power menu (Super+Escape): lock, sleep, restart, shut down, log out.
#                     "cancel" is first; it shows which apps are still open.
#   shilp-volume      up | down | mute | mic   (5% steps, never above 100%)
#   shilp-brightness  up | down                (10% steps, never fully dark)
{ pkgs, ... }:
let
  s = import ../settings.nix;
  rasi = "/etc/shilp/rofi/shilp.rasi";

  power = pkgs.writeShellApplication {
    name = "shilp-power";
    runtimeInputs = with pkgs; [ rofi bspwm systemd xprop gnused coreutils util-linux ];
    text = ''
      open=()
      while read -r id; do
        n=$(xprop -id "$id" WM_CLASS 2>/dev/null | sed -n 's/.*", "\(.*\)"/\1/p')
        [ -n "$n" ] && open+=("$n")
      done < <(bspc query -N -n .window 2>/dev/null)
      if [ ''${#open[@]} -gt 0 ]; then
        mesg="Still open: $(printf '%s, ' "''${open[@]}" | sed 's/, $//')"
      else
        mesg="No apps are open."
      fi
      c=$(printf '%s\n' cancel lock sleep restart "shut down" "log out" \
          | rofi -dmenu -i -p "POWER" -mesg "$mesg" -theme ${rasi} \
              -theme-str 'window { location: center; anchor: center; x-offset: 0; y-offset: 0; width: 360px; } listview { lines: 6; }') || exit 0
      case "$c" in
        lock)        exec shilp-lock key ;;
        sleep)       logger -t zone "POWER sleep"; systemctl suspend ;;
        restart)     logger -t zone "POWER restart"; systemctl reboot ;;
        "shut down") logger -t zone "POWER shut down"; systemctl poweroff ;;
        "log out")   logger -t zone "POWER log out"; bspc quit ;;
        *) exit 0 ;;
      esac
    '';
  };

  volume = pkgs.writeShellApplication {
    name = "shilp-volume";
    runtimeInputs = with pkgs; [ wireplumber ];
    text = ''
      case "''${1:-}" in
        up)   wpctl set-volume -l 1.0 @DEFAULT_AUDIO_SINK@ 5%+ ;;
        down) wpctl set-volume @DEFAULT_AUDIO_SINK@ 5%- ;;
        mute) wpctl set-mute @DEFAULT_AUDIO_SINK@ toggle ;;
        mic)  wpctl set-mute @DEFAULT_AUDIO_SOURCE@ toggle ;;
        *) echo "usage: shilp-volume up|down|mute|mic" >&2; exit 2 ;;
      esac
    '';
  };

  brightness = pkgs.writeShellApplication {
    name = "shilp-brightness";
    runtimeInputs = with pkgs; [ brightnessctl ];
    text = ''
      case "''${1:-}" in
        up)   brightnessctl -q set 10%+ ;;
        down) brightnessctl -q -n 5% set 10%- ;;
        *) echo "usage: shilp-brightness up|down" >&2; exit 2 ;;
      esac
    '';
  };
in {
  environment.systemPackages = [ power volume brightness ];
  # Lets you change the screen brightness without admin rights.
  services.udev.packages = [ pkgs.brightnessctl ];
  users.users.${s.user}.extraGroups = [ "video" ];
}
