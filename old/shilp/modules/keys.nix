# Keys: one plain file (~/shilp/keys.conf) decides what every key does.
# - shilp-keys-apply  turns it into the window manager's config and reloads it.
#                    It runs by itself whenever keys.conf changes (watcher below).
# - The Control Panel (KEYS page, Super+K) changes keys.conf; it runs in the GREEN zone.
{ pkgs, ... }:
let
  keysLib = pkgs.writeText "shilp-keys-lib.sh" ''
    KEYS_FILE="$HOME/shilp/keys.conf"

    trim() { local s=$1; s=''${s#"''${s%%[![:space:]]*}"}; s=''${s%"''${s##*[![:space:]]}"}; printf '%s' "$s"; }

    # key_to_sxhkd "Super+Shift+Q" -> "super + shift + q" (also the canonical form for
    # conflict checks: modifiers always in the order ctrl, alt, super, shift)
    key_to_sxhkd() {
      local combo=$1 part key="" mc="" mm="" m4="" ms="" k
      IFS='+' read -r -a parts <<< "$combo"
      [ ''${#parts[@]} -ge 1 ] || return 1
      for part in "''${parts[@]::''${#parts[@]}-1}"; do
        case "''${part,,}" in
          super|win|windows) m4="super + " ;;  alt) mm="alt + " ;;
          ctrl|control) mc="ctrl + " ;;        shift) ms="shift + " ;;
          *) return 1 ;;
        esac
      done
      k=''${parts[-1]}
      case "''${k,,}" in
        [a-z0-9]) key=''${k,,} ;;
        enter|return) key=Return ;;   space) key=space ;;   tab) key=Tab ;;
        esc|escape) key=Escape ;;     backspace) key=BackSpace ;;  delete|del) key=Delete ;;
        up) key=Up ;; down) key=Down ;; left) key=Left ;; right) key=Right ;;
        home) key=Home ;; end) key=End ;; pageup) key=Prior ;; pagedown) key=Next ;;
        print|printscreen) key=Print ;;
        equal) key=equal ;; minus) key=minus ;; comma) key=comma ;; period) key=period ;;
        slash) key=slash ;; semicolon) key=semicolon ;; apostrophe) key=apostrophe ;;
        bracketleft) key=bracketleft ;; bracketright) key=bracketright ;;
        backslash) key=backslash ;; grave) key=grave ;;
        f[1-9]|f1[0-2]) key=F''${k:1} ;;
        volumeup) key=XF86AudioRaiseVolume ;;   volumedown) key=XF86AudioLowerVolume ;;
        mute) key=XF86AudioMute ;;              micmute) key=XF86AudioMicMute ;;
        brightnessup) key=XF86MonBrightnessUp ;; brightnessdown) key=XF86MonBrightnessDown ;;
        *) return 1 ;;
      esac
      # plain letters/digits/Enter etc. without a modifier would break typing
      if [ -z "$mc$mm$m4$ms" ]; then
        case "$key" in F*|Print|XF86*) ;; *) return 1 ;; esac
        printf '%s' "$key"; return 0
      fi
      printf '%s' "$mc$mm$m4$ms$key"
    }

    # legacy_cmd: older keys.conf files used the old window manager's action names
    legacy_cmd() {
      case "$1" in
        window-close) echo "shilp-win close" ;;     window-cycle) echo "shilp-roster" ;;
        window-rcycle) echo "shilp-win prev" ;;     window-fullscreen) echo "shilp-win fullscreen" ;;
        window-maximize) echo "shilp-win focus-mode" ;;  restart) echo "shilp-win reload" ;;
        quit) echo "shilp-win logout" ;;           shilp-launch) echo "shilp-launch" ;;
        *) echo "$1" ;;
      esac
    }

    # keys_load: fills arrays KK (keys) KD (description) KC (command)
    keys_load() {
      KK=(); KD=(); KC=()
      local line a b c
      [ -f "$KEYS_FILE" ] || return 0
      while IFS= read -r line || [ -n "$line" ]; do
        case "$(trim "$line")" in ""|"#"*) continue ;; esac
        IFS='|' read -r a b c <<< "$line"
        KK+=("$(trim "$a")"); KD+=("$(trim "$b")"); KC+=("$(trim "$c")")
      done < "$KEYS_FILE"
      return 0
    }

    keys_save() {
      local i
      {
        echo "# Shilp keys. Change them with the Keys panel (Super+K), or edit this file by hand."
        echo "# Format:   Keys | What it does | Command"
        echo "# Modifiers: Super (Windows key), Alt, Ctrl, Shift.   Example: Super+Shift+Q"
        echo "# No key is locked. If you ever lose the Control Panel key, type shilp-panel in a terminal."
        for i in "''${!KK[@]}"; do
          printf '%-14s| %-38s| %s\n' "''${KK[$i]}" "''${KD[$i]}" "''${KC[$i]}"
        done
      } > "$KEYS_FILE"
    }
  '';

  apply = pkgs.writeShellApplication {
    name = "shilp-keys-apply";
    excludeShellChecks = [ "SC2154" ];
    runtimeInputs = with pkgs; [ coreutils procps util-linux ];
    text = ''
      # shellcheck source=/dev/null
      source ${keysLib}
      out="$HOME/.cache/shilp"; mkdir -p "$out"
      [ -f "$KEYS_FILE" ] || { mkdir -p "$HOME/shilp"; cp /etc/shilp/keys.default.conf "$KEYS_FILE"; chmod u+w "$KEYS_FILE"; }
      keys_load

      rc="$out/sxhkdrc.new"; help="$out/keys.txt.new"
      echo "# Made from ~/shilp/keys.conf by shilp-keys-apply. Edit keys.conf, not this." > "$rc"
      {
        echo; echo "  Shilp keys                      (Super = Windows key)"
        echo "  ---------------------------------------------------------------"
      } > "$help"

      seen="|"; ok=0; bad=0
      for i in "''${!KK[@]}"; do
        k=''${KK[$i]}; d=''${KD[$i]}; c=''${KC[$i]}
        if ! cw=$(key_to_sxhkd "$k"); then
          logger -t zone "KEYS ignored '$k': not a valid key"; bad=$((bad+1)); continue; fi
        case "$seen" in *"|$cw|"*)
          logger -t zone "KEYS ignored '$k': key used twice"; bad=$((bad+1)); continue ;; esac
        case "$c" in ""|*\"*) logger -t zone "KEYS ignored '$k': empty or bad command"; bad=$((bad+1)); continue ;; esac
        seen="$seen$cw|"
        printf '%s\n\t%s\n' "$cw" "$(legacy_cmd "$c")" >> "$rc"
        printf '  %-16s  %s\n' "$k" "$d" >> "$help"
        ok=$((ok+1))
      done
      {
        echo; echo "  In menus: type to filter, Up/Down to move, Enter = choose, Esc = cancel."
        echo "  Change keys in the Keys panel (Super+K). Zones panel: Super+Z."
      } >> "$help"

      mv "$rc" "$out/sxhkdrc"; mv "$help" "$out/keys.txt"
      logger -t zone "KEYS applied: $ok keys, $bad ignored"
      pkill -USR1 -x sxhkd || true    # the key reader re-reads its keys
    '';
  };

in {
  environment.etc."shilp/keys.default.conf".source = ../keys.conf;
  environment.etc."shilp/lib/keys.sh".source = keysLib;   # shared with the graphical panel
  environment.systemPackages = [ apply ];

  # Watcher: when keys.conf changes, apply it right away.
  systemd.user.paths.shilp-keys = {
    wantedBy = [ "default.target" ];
    pathConfig.PathChanged = "%h/shilp/keys.conf";
  };
  systemd.user.services.shilp-keys = {
    description = "Apply ~/shilp/keys.conf";
    serviceConfig = { Type = "oneshot"; ExecStart = "${apply}/bin/shilp-keys-apply"; };
  };
}
