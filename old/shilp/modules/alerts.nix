# Red alert triggers (settings in ~/shilp/alerts.conf, changed in the Control Panel).
#   battery  : on battery and at or below battery_at %  (once per time it runs down)
#   disk     : the pendrive at or above disk_at % full  (once per start)
# The dismiss key and the number of presses are in the same file.
{ pkgs, ... }:
{
  systemd.user.services.shilp-alertd = {
    description = "Shilp: red alert triggers";
    # Started by the desktop session after login (it needs the screen).
    path = with pkgs; [ coreutils gawk gnugrep ];
    script = ''
      conf="$HOME/shilp/alerts.conf"
      get() { awk -F= -v k="$1" '$1 == k { print $2 }' "$conf" 2>/dev/null | tail -n1; }
      batt_fired=0; disk_fired=0
      while true; do
        if [ "$(get battery)" = on ]; then
          cap=$(cat /sys/class/power_supply/BAT*/capacity 2>/dev/null | head -n1 || echo 100)
          st=$(cat /sys/class/power_supply/BAT*/status 2>/dev/null | head -n1 || echo Full)
          at=$(get battery_at); at=''${at:-5}
          if [ "$st" = Discharging ] && [ "''${cap:-100}" -le "$at" ]; then
            if [ "$batt_fired" = 0 ]; then batt_fired=1; /run/current-system/sw/bin/shilp-alert "Battery at $cap%. Plug in now." || true; fi
          else
            batt_fired=0
          fi
        fi
        if [ "$(get disk)" = on ] && [ "$disk_fired" = 0 ]; then
          used=$(df --output=pcent / | tail -n1 | tr -dc '0-9')
          at=$(get disk_at); at=''${at:-95}
          if [ "''${used:-0}" -ge "$at" ]; then
            disk_fired=1; /run/current-system/sw/bin/shilp-alert "The pendrive is $used% full." || true
          fi
        fi
        sleep 60
      done
    '';
  };
}
