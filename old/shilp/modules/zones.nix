# The zones. Every app you start goes through `zone`, which decides what it may touch.
#
#   zone <app>           use the app's saved settings (or RED if it has none)
#   zone red     <app>   nothing: no internet, files, USB, camera, sound; wiped on close
#   zone offline <app>   no internet, sees only ~/.zones/offline/<app> (or a folder you choose)
#   zone yellow  <app>   internet if allowed, sees only ~/.zones/yellow/<app>
#   zone green   <app>   trusted: your files; internet/USB/camera if allowed
#
# Per-app settings live in ~/shilp/apps/<app>.conf and are edited in the Control
# Panel (ZONES). The settings decide (allowed / never); nothing is asked at launch.
{ pkgs, ... }:
let
  s = import ../settings.nix;
  L = s.limits;

  lib = pkgs.writeText "shilp-lib.sh" ''
    SHILP_APPS="$HOME/shilp/apps"

    is_zone() { case "$1" in red|offline|yellow|green) return 0 ;; esac; return 1; }
    valid_name() { [[ "$1" =~ ^[A-Za-z0-9._+-]+$ ]]; }

    # zone_defaults <zone>: the starting settings for an app in that zone
    zone_defaults() {
      P_zone=$1; P_folder=""
      case "$1" in
        red)     P_ram=${L.red.memory};     P_cpu=${L.red.cpu}
                 P_internet=never; P_camera=never; P_usb=never; P_sound=off ;;
        offline) P_ram=${L.offline.memory}; P_cpu=${L.offline.cpu}
                 P_internet=never; P_camera=never; P_usb=never; P_sound=on ;;
        yellow)  P_ram=${L.yellow.memory};  P_cpu=${L.yellow.cpu}
                 P_internet=allowed; P_camera=never; P_usb=never; P_sound=on ;;
        green)   P_ram=${L.green.memory};   P_cpu=${L.green.cpu}
                 P_internet=never; P_camera=never; P_usb=never; P_sound=on ;;
      esac
    }

    # load_profile <app>: zone defaults, then the app's saved settings (if any)
    load_profile() {
      local f="$SHILP_APPS/$1.conf" k v z=""
      [ -f "$f" ] && z=$(sed -n 's/^zone=//p' "$f" | tail -n1)
      is_zone "$z" || z=red
      zone_defaults "$z"
      [ -f "$f" ] || return 0
      while IFS='=' read -r k v; do
        case "$k" in
          ram)    [[ "$v" =~ ^[0-9]+[MG]$ ]] && P_ram=$v ;;
          cpu)    [[ "$v" =~ ^[0-9]+%$ ]] && P_cpu=$v ;;
          # anything that isn't exactly "allowed" / "on" means never / off (default = deny)
          internet|camera|usb) if [ "$v" = allowed ]; then v=allowed; else v=never; fi
                               printf -v "P_$k" '%s' "$v" ;;
          sound)  if [ "$v" = on ]; then P_sound=on; else P_sound=off; fi ;;
          folder) P_folder=$v ;;
        esac
      done < "$f"
      return 0
    }

    save_profile() {
      mkdir -p "$SHILP_APPS"
      printf '%s\n' "zone=$P_zone" "ram=$P_ram" "cpu=$P_cpu" "internet=$P_internet" \
        "camera=$P_camera" "usb=$P_usb" "sound=$P_sound" "folder=$P_folder" \
        > "$SHILP_APPS/$1.conf"
    }

  '';

  zone = pkgs.writeShellApplication {
    name = "zone";
    excludeShellChecks = [ "SC2154" ];   # P_* settings come from the shared lib
    runtimeInputs = with pkgs; [ systemd coreutils util-linux gnused ];
    text = ''
      # shellcheck source=/dev/null
      source ${lib}
      FJ=/run/wrappers/bin/firejail

      usage() { echo "usage: zone [red|offline|yellow|green] <program> [args...]" >&2; exit 2; }

      if [ "''${1:-}" = --which ]; then          # used by the launcher: zone, or empty if none set
        n=$(basename "''${2:-x}"); [ -f "$SHILP_APPS/$n.conf" ] || exit 0
        load_profile "$n"; echo "$P_zone"; exit 0
      fi
      if [ "''${1:-}" = --remember ]; then       # used by the launcher: save a first zone choice
        n=$(basename "''${3:-x}"); valid_name "$n" && is_zone "''${2:-}" || exit 1
        [ -f "$SHILP_APPS/$n.conf" ] && exit 0
        zone_defaults "$2"; save_profile "$n"
        logger -t zone "SETTINGS $n: first launch, zone ''${2^^} saved"; exit 0
      fi
      [ $# -ge 1 ] || usage
      z=""; if is_zone "$1"; then z=$1; shift; fi
      [ $# -ge 1 ] || usage
      prog=$1; name=$(basename "$prog")
      command -v "$prog" >/dev/null || { echo "zone: '$prog' not found" >&2; exit 1; }

      load_profile "$name"
      # A zone typed by hand that differs from the app's setting: use that zone's defaults.
      if [ -n "$z" ] && [ "$z" != "$P_zone" ]; then zone_defaults "$z"; fi
      z=$P_zone
      # What the zone itself forbids, no setting can allow.
      if [ "$z" = red ]; then P_internet=never; P_camera=never; P_usb=never; P_sound=off; fi
      if [ "$z" = offline ]; then P_internet=never; fi

      base=(--noprofile --quiet --caps.drop=all --nonewprivs --seccomp --dbus-system=none)

      pick_dir() {   # $1 = default folder; P_folder (inside your home) overrides
        local d=$1 f
        if [ -n "$P_folder" ]; then
          f=''${P_folder/#\~/$HOME}
          case "$f" in *..*) echo "zone: bad folder '$P_folder'" >&2; exit 1 ;; esac
          case "$f" in "$HOME"/?*) d=$f ;; *) echo "zone: folder must be inside your home" >&2; exit 1 ;; esac
        fi
        mkdir -p "$d"; echo "$d"
      }

      case "$z" in
        red)     opts=(--private --private-tmp --private-dev --nogroups --no3d
                       --dbus-user=none --x11=xorg --machine-id) ;;
        offline) dir=$(pick_dir "$HOME/.zones/offline/$name")
                 opts=(--private="$dir" --private-tmp --private-dev --nogroups --dbus-user=none) ;;
        yellow)  dir=$(pick_dir "$HOME/.zones/yellow/$name")
                 opts=(--private="$dir" --private-tmp --private-dev --nogroups) ;;
        green)   opts=() ;;
      esac

      # The app's settings decide. Nothing is asked.
      net=off; if [ "$P_internet" = allowed ]; then net=on; else opts+=(--net=none); fi
      cam=off; if [ "$P_camera" = allowed ]; then cam=on; else opts+=(--novideo); fi
      snd=off; if [ "$P_sound" = on ]; then snd=on; else opts+=(--nosound); fi
      usb=off; if [ "$P_usb" = allowed ]; then usb=on
               else opts+=(--blacklist=/run/media --blacklist=/media --blacklist=/mnt); fi

      desc="''${z^^} $name | internet:$net camera:$cam sound:$snd usb:$usb | RAM<=$P_ram CPU<=$P_cpu"
      logger -t zone "START $desc"

      # Hard limits (RAM/CPU/process count) so no app can freeze the PC.
      systemd-run --user --scope --quiet --collect \
        --unit="zone-$z-$name-$$" --description="$desc" \
        -p MemoryMax="$P_ram" -p MemorySwapMax=256M -p CPUQuota="$P_cpu" -p TasksMax=256 \
        -- "$FJ" "''${base[@]}" "''${opts[@]}" -- "$@" && rc=0 || rc=$?
      logger -t zone "END   ''${z^^} $name (exit $rc)"
      exit "$rc"
    '';
  };
in {
  programs.firejail.enable = true;
  environment.systemPackages = [ zone pkgs.xauth pkgs.dmenu ];
  environment.etc."shilp/lib/zones.sh".source = lib;   # shared with the graphical panel
}
