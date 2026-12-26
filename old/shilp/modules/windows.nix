# Windows (Phase B): tiling with bspwm underneath, our own pieces on top.
# - Gap 0, no titles, no borders except a 1 px pale line on the focused window.
# - Focus moves by keys only; new windows don't take focus (Shilp's panels do).
# - Each app remembers its workspace: send it once (Super+Shift+number) and it
#   opens there from then on (~/shilp/placements.conf).
# - Close asks first (a small popup). Layout presets on keys.
# - shilp-roster: the window switcher, a list of names like choosing a character.
# - shilp-alert: the red alert.
{ pkgs, ... }:
let
  c = (import ../settings.nix).theme;
  alertBin = pkgs.callPackage ../alert/package.nix { };
  rasi = "/etc/shilp/rofi/shilp.rasi";
  # the same menu, placed in the centre (for questions and the switcher)
  centre = ''window { location: center; anchor: center; x-offset: 0; y-offset: 0; }'';

  bspwmrc = pkgs.writeShellScript "shilp-bspwmrc" ''
    bspc monitor -d 1 2 3 4
    bspc config border_width 1
    bspc config window_gap 0
    bspc config focused_border_color "${c.pale}"
    bspc config normal_border_color "${c.void}"
    bspc config active_border_color "${c.void}"
    bspc config presel_feedback_color "${c.shade}"
    bspc config focus_follows_pointer false
    bspc config pointer_follows_focus false
    bspc config click_to_focus none          # focus by keys only
    bspc config ignore_ewmh_focus true       # apps can't grab focus by themselves
    bspc config single_monocle true          # one window = no border
    bspc config borderless_monocle true
    bspc config gapless_monocle true
    bspc config split_ratio 0.5
    bspc config external_rules_command "$(command -v shilp-placement)"
    shilp-mode apply                         # colours of the current face
    shilp-placement --watch &
  '';

  # Decides where a new window goes and whether it takes focus.
  placement = pkgs.writeShellApplication {
    name = "shilp-placement";
    runtimeInputs = with pkgs; [ bspwm coreutils gnused util-linux jq xprop ];
    text = ''
      PLACES="$HOME/shilp/placements.conf"
      if [ "''${1:-}" = --watch ]; then
        # Remember: when a window is sent to another workspace, its app goes there next time.
        bspc subscribe node_transfer | while read -r _ _ _ node _ dst_desk _; do
          cls=$(xprop -id "$node" WM_CLASS 2>/dev/null | sed -n 's/.*", "\(.*\)"/\1/p')
          num=$(bspc query -D -d "$dst_desk" --names 2>/dev/null)
          if [ -z "$cls" ] || [ -z "$num" ]; then continue; fi
          mkdir -p "$(dirname "$PLACES")"; touch "$PLACES"
          grep -v "^$cls " "$PLACES" > "$PLACES.tmp" || true
          echo "$cls $num" >> "$PLACES.tmp"; mv "$PLACES.tmp" "$PLACES"
          logger -t zone "WINDOW $cls now opens on workspace $num"
        done
        exit 0
      fi
      # Called by bspwm: <window id> <class> <instance> ...
      cls=''${2:-}; inst=''${3:-}
      case "$inst" in shilp-panel) echo "focus=on"; exit 0 ;; esac
      out="focus=off follow=off"
      if [ -f "$PLACES" ] && [ -n "$cls" ]; then
        num=$(awk -v c="$cls" '$1 == c { print $2 }' "$PLACES" | tail -n1)
        [ -n "$num" ] && out="desktop=^$num $out"
      fi
      echo "$out"
    '';
  };

  win = pkgs.writeShellApplication {
    name = "shilp-win";
    runtimeInputs = with pkgs; [ bspwm rofi xprop gnused util-linux procps ];
    text = ''
      name_of() { xprop -id "$1" WM_CLASS 2>/dev/null | sed -n 's/.*", "\(.*\)"/\1/p'; }
      case "''${1:-}" in
        close)
          id=$(bspc query -N -n focused.window) || exit 0
          n=$(name_of "$id"); n=''${n:-this window}
          a=$(printf 'no\nyes\n' | rofi -dmenu -i -p "CLOSE $n?" -theme ${rasi} \
                -theme-str '${centre} window { width: 300px; } listview { lines: 2; }') || exit 0
          if [ "$a" = yes ]; then bspc node "$id" -c; logger -t zone "WINDOW closed: $n"; fi ;;
        next)        bspc node -f next.local.!hidden.window ;;
        prev)        bspc node -f prev.local.!hidden.window ;;
        left)        bspc node -f west ;;
        right)       bspc node -f east ;;
        up)          bspc node -f north ;;
        down)        bspc node -f south ;;
        swap-left)   bspc node -s west ;;
        swap-right)  bspc node -s east ;;
        swap-up)     bspc node -s north ;;
        swap-down)   bspc node -s south ;;
        grow)        bspc node -z right 40 0 || bspc node -z left -40 0 ;;
        shrink)      bspc node -z right -40 0 || bspc node -z left 40 0 ;;
        fullscreen)  bspc node -t ~fullscreen ;;
        float)       bspc node -t ~floating ;;
        focus-mode)  bspc desktop -l next ;;
        rotate)      bspc node @/ -R 90 ;;
        preset)
          case "''${2:-even}" in
            even)  bspc desktop -l tiled; bspc node @/ -B ;;
            main)  bspc desktop -l tiled; bspc node @/ -B; bspc node @/ -r 0.62 ;;
            focus) bspc desktop -l monocle ;;
          esac
          logger -t zone "WINDOW preset ''${2:-even}" ;;
        desktop)     bspc desktop -f "^''${2:-1}" ;;
        send)        bspc node -d "^''${2:-1}" ;;
        reload)      pkill -USR1 -x sxhkd || true; bspc wm -r ;;
        logout)
          a=$(printf 'no\nyes\n' | rofi -dmenu -i -p "LOG OUT?" -theme ${rasi} \
                -theme-str '${centre} window { width: 300px; } listview { lines: 2; }') || exit 0
          [ "$a" = yes ] && bspc quit ;;
        *) echo "usage: shilp-win close|next|prev|left|right|up|down|swap-*|grow|shrink|fullscreen|float|focus-mode|rotate|preset even|main|focus|desktop N|send N|reload|logout" >&2; exit 2 ;;
      esac
    '';
  };

  # The window switcher: every open window as a name, like a roster of characters.
  roster = pkgs.writeShellApplication {
    name = "shilp-roster";
    runtimeInputs = with pkgs; [ bspwm rofi xprop gnused coreutils ];
    text = ''
      ids=(); rows=()
      while read -r id; do
        cls=$(xprop -id "$id" WM_CLASS 2>/dev/null | sed -n 's/.*", "\(.*\)"/\1/p')
        title=$(xprop -id "$id" _NET_WM_NAME 2>/dev/null | sed -n 's/^[^"]*"\(.*\)"$/\1/p')
        desk=$(bspc query -D -n "$id" --names 2>/dev/null)
        ids+=("$id")
        rows+=("$(printf '%-14s  %s   ·  %s' "''${cls^^}" "''${title:0:46}" "''${desk:-?}")")
      done < <(bspc query -N -n .window)
      [ ''${#ids[@]} -gt 0 ] || exit 0
      i=$(printf '%s\n' "''${rows[@]}" | rofi -dmenu -i -matching fuzzy -format i -p "CHOOSE" \
            -theme ${rasi} -theme-str '${centre} window { width: 720px; } * { font: "Inter 15"; } listview { lines: 9; } element { padding: 9px 14px; }') || exit 0
      bspc node "''${ids[$i]}" -f
    '';
  };

  alert = pkgs.writeShellApplication {
    name = "shilp-alert";
    runtimeInputs = [ alertBin pkgs.util-linux pkgs.gawk pkgs.alsa-utils ];
    text = ''
      # shilp-alert "message"   (dismiss key and presses: ~/shilp/alerts.conf)
      msg=''${1:-Alert}
      conf="$HOME/shilp/alerts.conf"
      key=$(awk -F= '$1 == "key" { print $2 }' "$conf" 2>/dev/null | tail -n1)
      n=$(awk -F= '$1 == "presses" { print $2 }' "$conf" 2>/dev/null | tail -n1)
      [[ "$n" =~ ^[0-9]+$ ]] || n=${toString (import ../settings.nix).alert.presses}
      snd=$(awk -F= '$1 == "sound" { print $2 }' "$conf" 2>/dev/null | tail -n1)
      vol=$(awk -F= '$1 == "sound_volume" { print $2 }' "$conf" 2>/dev/null | tail -n1)
      [[ "$vol" =~ ^[0-9]+$ ]] || vol=70
      [ "''${snd:-on}" = off ] && vol=0
      logger -t zone "ALERT shown: $msg"
      shilp-alert-bin "$msg" --key "''${key:-${(import ../settings.nix).alert.key}}" --presses "$n" --sound "$vol"
      logger -t zone "ALERT dismissed: $msg"
    '';
  };
in {
  environment.etc."shilp/bspwmrc".source = bspwmrc;
  environment.etc."shilp/rofi/shilp.rasi".source = ../look/shilp.rasi;
  environment.systemPackages = with pkgs; [
    bspwm sxhkd rofi xprop placement win roster alert
  ];
}
