# The look: a dark void with pale, cold light. Colours live in settings.nix (theme).
# - shilp-term : the terminal, in Shilp colours
# - shilp-menu : the menus (launcher, choices), in Shilp colours
# - the veil   : the living particle scene, shown on the login/lock screen
# - shilp-look : reads ~/shilp/look.conf (changed in the Control Panel, LOOK page) for
#                everything that draws, so a change shows at once without a rebuild
{ pkgs, ... }:
let
  veil = pkgs.callPackage ../veil/package.nix { };
  lookLib = ../look/look-lib.sh;

  # shilp-look get KEY | colors [FACE] | face | veil-args [lock|wall]
  lookTool = pkgs.writeShellApplication {
    name = "shilp-look";
    runtimeInputs = with pkgs; [ coreutils gawk ];
    text = ''
      # shellcheck source=/dev/null
      source ${lookLib}
      face() { if [ "$(cat "$HOME/.cache/shilp/mode" 2>/dev/null)" = negative ]; then echo negative; else echo shadow; fi; }
      case "''${1:-}" in
        get) look_get "''${2:?key}" ;;
        face) face ;;
        colors) look_colors "''${2:-$(face)}" ;;
        veil-args)
          f=$(face); read -r v _ _ _ p <<< "$(look_colors "$f")"
          if [ "''${2:-lock}" = wall ]; then
            a=(--root --fps "$(look_get wall_fps)" --particles "$(look_get wall_motes)")
          else
            a=(--particles "$(look_get veil_motes)")
          fi
          a+=(--colors "$v,$p" --speed "$(look_get veil_speed)" --bright "$(look_get veil_bright)"
              --cycle "$(look_get veil_sigil_every)")
          [ "$(look_get veil_sigil)" = on ] || a+=(--no-sigil)
          [ "$(look_get veil_scan)" = on ] || a+=(--no-scan)
          printf '%s\n' "''${a[@]}" ;;
        *) echo "usage: shilp-look get KEY | colors [FACE] | face | veil-args [lock|wall]" >&2; exit 2 ;;
      esac
    '';
  };

  # The terminal follows the current face and the fonts in look.conf when it opens.
  term = pkgs.writeShellScriptBin "shilp-term" ''
    PATH=${lookTool}/bin:$PATH
    read -r v _ _ t p <<< "$(shilp-look colors)"
    if [ "$(shilp-look face)" = negative ]; then g="#b5b2aa"; else g="#3a3d48"; fi
    exec xterm -fa "$(shilp-look get term_font)" -fs "$(shilp-look get term_size)" -b 14 \
      -bg "$v" -fg "$t" -cr "$p" \
      -xrm "XTerm*color0: $v"  -xrm "XTerm*color8: $g" \
      -xrm "XTerm*color7: $t"  -xrm "XTerm*color15: $p" \
      -xrm "XTerm*color4: #4d5878"    -xrm "XTerm*color12: #8e9bc0" \
      -xrm "XTerm*color6: #5f7f86"    -xrm "XTerm*color14: #9fc3c9" \
      -xrm "XTerm*color1: #7a3b3b"    -xrm "XTerm*color9: #c46a6a" \
      -xrm "XTerm*pointerColor: $p" \
      "$@"
  '';

  # Menus: a list rising from the bottom-left corner (rofi, Shilp theme).
  menu = pkgs.writeShellScriptBin "shilp-menu" ''
    exec ${pkgs.rofi}/bin/rofi -dmenu -theme /etc/shilp/rofi/shilp.rasi "$@"
  '';
in {
  fonts.packages = with pkgs; [ dejavu_fonts inter ];
  environment.etc."shilp/look.default.conf".source = ../look.conf;
  environment.etc."shilp/lib/look.sh".source = lookLib;
  environment.systemPackages = [ lookTool term menu veil pkgs.xterm pkgs.dmenu ];
}
