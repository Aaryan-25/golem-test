# shilp-panel-ctl: the plain-words worker behind the graphical Control Panel.
# The panel only draws; every read and change goes through here, using the same
# rules (shared libs) as the text panels, so both always agree.
#
# Changes go to pending copies first. "apply" (with your password) makes them real.
# Output: one line per item, fields separated by TAB. Errors: "ERR<TAB>message", exit 1.
#
#   begin                       start fresh pending copies (apps + keys)
#   apps                        name zone ram cpu internet camera sound usb folder
#   app-add NAME ZONE | app-del NAME | app-set NAME FIELD VALUE
#   running                     unit description MB      |  stop UNIT
#   keys                        index combo description command
#   key-add COMBO DESC CMD | key-del I | key-set I COMBO | key-desc I DESC | key-cmd I CMD
#   key-reset                   back to the original keys
#   conf alerts|look            key value (what the page shows: yours, or the starting value)
#   conf-set alerts|look KEY VALUE
#   palettes                    name label 10 colours     |  palette NAME  |  look-reset
#   alert-test                  shows a test red alert
#   truth DAY                   that day's truth log: time text  (DAY = YYYY-MM-DD)
#   status                      key value: battery, Wi-Fi, RAM, pendrive, CPU, heat...
#   services                    scope unit state description  (scope: yours|shilp|system)
#   svc start|stop|restart user|system UNIT   reads your password from stdin: OK or WRONG
#   changes                     what is waiting to be applied (empty = nothing)
#   apply                       reads your password from stdin: OK or WRONG
#   discard                     forget the pending changes

LIBS=${SHILP_LIB_DIR:-/etc/shilp/lib}
# shellcheck source=/dev/null
source "$LIBS/zones.sh"
# shellcheck source=/dev/null
source "$LIBS/keys.sh"
# shellcheck source=/dev/null
source "$LIBS/look.sh"

REAL_APPS=$SHILP_APPS
REAL_KEYS=$KEYS_FILE
DEFAULT_KEYS=${SHILP_DEFAULT_KEYS:-/etc/shilp/keys.default.conf}
PEND=$HOME/.cache/shilp
SHILP_APPS=$PEND/pending-apps
KEYS_FILE=$PEND/pending-keys.conf
REAL_ALERTS=$HOME/shilp/alerts.conf
ALERTS=$PEND/pending-alerts.conf          # the same copy the text panel uses
REAL_LOOK=$LOOK_FILE
LOOK_PEND=$PEND/pending-look.conf
ALERT_KEYS=(key presses battery battery_at disk disk_at sound sound_volume)
declare -A ALERT_DEFAULT=([key]=space [presses]=3 [battery]=off [battery_at]=5 [disk]=off [disk_at]=95
                          [sound]=on [sound_volume]=70)

# Realm palettes: name | label | shadow void shade mist text pale | negative void shade mist text pale
PALETTES=(
  "silver-void|Silver Void|#050506 #14161c #6f7484 #c8ccd8 #e6e9f2|#eceae4 #d6d3ca #7a776f #26252a #0b0b0d"
  "spectral-serpent|Spectral Serpent|#050409 #151027 #6a5f8a #cfc6e6 #c7a6ff|#ece8f3 #d8d1e6 #7a6f96 #2a2140 #3d1f7a"
  "abyss|Abyss|#03050a #0e1626 #50627f #b8c8e2 #8fd0ff|#e6ecf2 #cfd9e4 #6c7d93 #1b2638 #08213f"
  "jade-ghost|Jade Ghost|#030605 #0f1a16 #5a7a6c #bcd8cb #8ff0c8|#e7efe9 #d0ded5 #6a8577 #1d2e26 #0b3b2a"
  "ember|Ember|#070404 #1c1210 #7d5d52 #e0c6b8 #ffb08a|#efe6dc #ddd0c2 #8a6e60 #3a2018 #7a2a10"
  "blood-moon|Blood Moon|#060203 #1a0c0f #7a4a52 #dcc0c4 #ff5a6a|#f0e6e6 #dfcdcd #8a6066 #3a161c #6e0f1c"
)

err() { printf 'ERR\t%s\n' "$1"; exit 1; }
ok() { echo OK; exit 0; }

ensure() {   # pending copies exist (made by begin; recreated if missing)
  mkdir -p "$PEND" "$REAL_APPS"
  if [ ! -d "$SHILP_APPS" ]; then
    mkdir -p "$SHILP_APPS"; cp -a "$REAL_APPS"/. "$SHILP_APPS"/ 2>/dev/null || true
  fi
  if [ ! -f "$KEYS_FILE" ]; then
    cp "$REAL_KEYS" "$KEYS_FILE" 2>/dev/null || cp "$DEFAULT_KEYS" "$KEYS_FILE"
    chmod u+w "$KEYS_FILE"
  fi
  if [ ! -f "$ALERTS" ]; then
    if [ -f "$REAL_ALERTS" ]; then cp "$REAL_ALERTS" "$ALERTS"; else : > "$ALERTS"; fi
    chmod u+w "$ALERTS"
  fi
  if [ ! -f "$LOOK_PEND" ]; then
    if [ -f "$REAL_LOOK" ]; then cp "$REAL_LOOK" "$LOOK_PEND"; else cp "$LOOK_DEFAULT" "$LOOK_PEND"; fi
    chmod u+w "$LOOK_PEND"
  fi
}

# set_in FILE KEY VALUE: change the line KEY=..., or add it at the end
set_in() {
  local t; t=$(mktemp)
  awk -v k="$2" -v v="$3" 'BEGIN { done = 0 }
    { split($0, a, "="); if (a[1] == k && $0 !~ /^#/) { if (!done) print k "=" v; done = 1; next } print }
    END { if (!done) print k "=" v }' "$1" > "$t"
  cat "$t" > "$1"; rm -f "$t"
}

# the keys look.conf knows, in the order of the starting file
look_keys() { awk -F= '/^[a-z_]+=/ { print $1 }' "$LOOK_DEFAULT"; }

# look_pending_get KEY: the pending value if valid, else the starting value
look_pending_get() { LOOK_FILE=$LOOK_PEND look_get "$1"; }

app_exists() { valid_name "$1" && [ -f "$SHILP_APPS/$1.conf" ]; }
key_index() { [[ "$1" =~ ^[0-9]+$ ]] && [ "$1" -lt "${#KK[@]}" ]; }

# combo_ok COMBO [skip-index]: usable and not taken by another key
combo_ok() {
  local cw j
  cw=$(key_to_sxhkd "$1") || err "$1 can't be used. Letters and digits need Super, Alt or Ctrl too."
  for j in "${!KK[@]}"; do
    [ "$j" = "${2:-x}" ] && continue
    if [ "$(key_to_sxhkd "${KK[$j]}" 2>/dev/null)" = "$cw" ]; then
      err "$1 is already used for: ${KD[$j]}"
    fi
  done
}
cmd_ok() { case "$1" in ""|*\"*|*"|"*) err "A command can't be empty or contain \" or |" ;; esac; }

# norm_keys FILE: one "Key|words|command" line per key, spacing removed
norm_keys() {
  local a b c line
  while IFS= read -r line || [ -n "$line" ]; do
    case "$(trim "$line")" in ""|"#"*) continue ;; esac
    IFS='|' read -r a b c <<< "$line"
    printf '%s|%s|%s\n' "$(trim "$a")" "$(trim "$b")" "$(trim "$c")"
  done < "$1"
}

# prof DIR APP: the app's settings as they take effect (so equal meaning = equal text)
prof() {
  local SHILP_APPS=$1
  load_profile "$2"
  echo "$P_zone $P_ram $P_cpu $P_internet $P_camera $P_sound $P_usb $P_folder"
}

changes() {
  local f a line k list=""
  if ! diff -rq "$REAL_APPS" "$SHILP_APPS" >/dev/null 2>&1; then
    for f in "$SHILP_APPS"/*.conf; do
      [ -e "$f" ] || continue; a=$(basename "$f" .conf)
      if [ ! -f "$REAL_APPS/$a.conf" ]; then echo "$a added"
      elif [ "$(prof "$REAL_APPS" "$a")" != "$(prof "$SHILP_APPS" "$a")" ]; then echo "$a changed"; fi
    done
    for f in "$REAL_APPS"/*.conf; do
      [ -e "$f" ] || continue; a=$(basename "$f" .conf)
      [ -f "$SHILP_APPS/$a.conf" ] || echo "$a removed"
    done
  fi
  if ! cmp -s "$ALERTS" "${REAL_ALERTS}" && { [ -s "$ALERTS" ] || [ -f "$REAL_ALERTS" ]; }; then
    echo "red alert settings changed"
  fi
  local ncol=0
  for k in $(look_keys); do
    [ "$(LOOK_FILE=$REAL_LOOK look_get "$k")" = "$(look_pending_get "$k")" ] && continue
    case "$k" in
      *_void|*_shade|*_mist|*_text|*_pale) ncol=$((ncol + 1)) ;;
      palette) list="$list palette_$(look_pending_get palette)" ;;
      *) list="$list $k" ;;
    esac
  done
  [ "$ncol" = 0 ] || list="$list ${ncol}_colours"
  list=${list# }; list=${list// /, }
  [ -z "$list" ] || echo "look: ${list//_/ }"
  if [ ! -f "$REAL_KEYS" ]; then echo "keys file created"; return 0; fi
  # compare keys by meaning (key, words, command), not by spacing in the file
  local real pend k
  real=$(norm_keys "$REAL_KEYS"); pend=$(norm_keys "$KEYS_FILE")
  [ "$real" = "$pend" ] && return 0
  while IFS= read -r line; do
    k=${line%%|*}
    if grep -q "^$k|" <<< "$pend"; then echo "$k changed"; else echo "$k removed"; fi
  done < <(comm -23 <(sort <<< "$real") <(sort <<< "$pend"))
  while IFS= read -r line; do
    k=${line%%|*}
    grep -q "^$k|" <<< "$real" || echo "$k added"
  done < <(comm -13 <(sort <<< "$real") <(sort <<< "$pend"))
}

DISPLAY_CONF=$HOME/shilp/display.conf
LOADOUT_DIR=$HOME/shilp/loadouts
QUESTS=$HOME/shilp/quests.conf
# Built-in loadouts: name | label | summary | key=value ... (look and alert.* settings)
LOADOUTS=(
  "full-show|Full show|every effect, smooth wallpaper|fx_transitions=on fx_sigil=on fx_icons=on fx_sound=on wall=on wall_fps=25 wall_motes=2600 veil_sigil=on veil_scan=on lock=veil"
  "battery-saver|Battery saver|no wallpaper, no effects, plain lock|wall=off fx_transitions=off fx_sigil=off fx_sound=off lock=plain veil_motes=1200"
  "quiet|Quiet|no panel sounds, soft alarm|fx_sound=off alert.sound_volume=30"
  "focus|Focus|wallpaper off, quiet, icons kept|wall=off fx_sigil=off fx_sound=off fx_icons=on"
)

# outside CMD: ask shilp-outside (outside the sandbox) through your own service manager
outside() { systemd-run --user --quiet --pipe --wait --collect -- shilp-outside "$@" 2>/dev/null; }

# remember KIND A B: a screen setting for next login (display.conf)
remember() {
  mkdir -p "$(dirname "$DISPLAY_CONF")"; touch "$DISPLAY_CONF"
  local t; t=$(mktemp)
  if [ "$1" = night ]; then grep -v '^night ' "$DISPLAY_CONF" > "$t" || true; echo "night $2" >> "$t"
  else grep -v "^$1 $2 " "$DISPLAY_CONF" > "$t" || true; echo "$1 $2 $3" >> "$t"; fi
  cat "$t" > "$DISPLAY_CONF"; rm -f -- "${t:?}"
}

# apply_pair KEY VALUE: one loadout setting into the pending look or alerts
apply_pair() {
  case "$1" in
    alert.*) if alerts_valid "${1#alert.}" "$2"; then set_in "$ALERTS" "${1#alert.}" "$2"; fi ;;
    *) if look_valid "$1" "$2"; then set_in "$LOOK_PEND" "$1" "$2"; fi ;;
  esac
  return 0
}

clean() { local t=${1//|/-}; t=${t//$'\t'/ }; printf '%s' "${t:0:120}"; }
quests_count() {   # done | open: quests whose steps are all done (and have steps), or not
  [ -f "$QUESTS" ] || { echo 0; return; }
  awk -F'|' -v want="$1" 'function fin() { if (q) { if (n > 0 && d == n) D++; else O++ } }
    $1 == "Q" { fin(); q = 1; n = 0; d = 0 } $1 == "S" { n++; if ($2 == 1) d++ } END { fin(); print (want == "done") ? D + 0 : O + 0 }' "$QUESTS"
}
# quest_edit OP Q [ARG]: rewrite quests.conf with one change
quest_edit() {
  [ -f "$QUESTS" ] || err "No quests yet."
  [[ "${2:-}" =~ ^[0-9]+$ ]] || err "No such quest."
  if [ "$1" = step-toggle ] || [ "$1" = step-del ]; then [[ "${3:-}" =~ ^[0-9]+$ ]] || err "No such step."; fi
  if [ "$1" = rename ] || [ "$1" = step-add ]; then [ -n "${3:-}" ] || err "Write a few words."; fi
  local t; t=$(mktemp)
  awk -F'|' -v op="$1" -v qi="$2" -v a="${3:-}" 'BEGIN { OFS = "|" }
    $1 == "Q" { if (q == qi + 1 && op == "step-add") print "S", 0, a; q++; s = 0
                if (q - 1 == qi) { if (op == "del") { skip = 1; next } skip = 0; if (op == "rename") $2 = a } else skip = 0
                print; next }
    $1 == "S" { if (skip) next; if (q - 1 == qi) { if (s == a + 0 && op == "step-del") { s++; next }
                if (s == a + 0 && op == "step-toggle") $2 = ($2 == 1) ? 0 : 1 } s++; print; next }
    { print }
    END { if (q == qi + 1 && op == "step-add") print "S", 0, a }' "$QUESTS" > "$t"
  cat "$t" > "$QUESTS"; rm -f -- "${t:?}"; ok
}

cmd=${1:-}; shift || true
case "$cmd" in
  begin)
    rm -rf "$SHILP_APPS" "$KEYS_FILE" "$ALERTS" "$LOOK_PEND"; ensure; ok ;;
  apps)
    ensure
    for f in "$SHILP_APPS"/*.conf; do
      [ -e "$f" ] || continue
      a=$(basename "$f" .conf); valid_name "$a" || continue
      load_profile "$a"
      printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$a" "$P_zone" "$P_ram" "$P_cpu" \
        "$P_internet" "$P_camera" "$P_sound" "$P_usb" "$P_folder"
    done ;;
  app-add)
    ensure; a=$(basename "${1:-}")
    valid_name "$a" || err "Not a valid program name."
    command -v "$a" >/dev/null || err "'$a' is not installed."
    [ -f "$SHILP_APPS/$a.conf" ] && err "$a already has settings."
    is_zone "${2:-}" || err "Unknown zone."
    zone_defaults "$2"; save_profile "$a"; ok ;;
  app-del)
    ensure; app_exists "${1:-}" || err "No such app."
    rm -f "$SHILP_APPS/$1.conf"; ok ;;
  app-set)
    ensure; a=${1:-}; k=${2:-}; v=${3:-}
    app_exists "$a" || err "No such app."
    load_profile "$a"
    case "$k" in
      zone) is_zone "$v" || err "Unknown zone."; zone_defaults "$v" ;;
      ram) [[ "$v" =~ ^[0-9]+[MG]$ ]] || err "Use a number followed by M or G, e.g. 800M or 1G"; P_ram=$v ;;
      cpu) if ! [[ "$v" =~ ^[0-9]+%?$ ]]; then err "Use 10% to 200%"; fi
           v=${v%\%}; { [ "$v" -ge 10 ] && [ "$v" -le 200 ]; } || err "Use 10% to 200%"; P_cpu="$v%" ;;
      internet|camera|usb) case "$v" in never|allowed) ;; *) err "never or allowed";; esac
                           printf -v "P_$k" '%s' "$v" ;;
      sound) case "$v" in on|off) ;; *) err "on or off";; esac; P_sound=$v ;;
      folder) case "$v" in ""|"~/"[!.]*|"$HOME"/[!.]*) ;; *) err "The folder must be inside your home, e.g. ~/projects/photos" ;; esac
              case "$v" in *..*) err "The folder can't contain .." ;; esac
              P_folder=$v ;;
      *) err "Unknown setting." ;;
    esac
    save_profile "$a"; ok ;;
  running)
    systemctl --user list-units --type=scope --state=active --plain --no-legend 'zone-*' 2>/dev/null \
      | awk '{print $1}' | while read -r u; do
        desc=$(systemctl --user show -p Description --value "$u")
        mem=$(systemctl --user show -p MemoryCurrent --value "$u")
        if [[ "$mem" =~ ^[0-9]+$ ]]; then mem=$((mem / 1048576)); else mem="?"; fi
        printf '%s\t%s\t%s\n' "$u" "$desc" "$mem"
      done ;;
  stop)
    [[ "${1:-}" =~ ^zone-[A-Za-z0-9._+@-]+\.scope$ ]] || err "Not a zone app."
    systemctl --user stop "$1" || err "Could not close it."
    logger -t zone "CLOSED from panel: $1"; ok ;;
  keys)
    ensure; keys_load
    for i in "${!KK[@]}"; do printf '%s\t%s\t%s\t%s\n' "$i" "${KK[$i]}" "${KD[$i]}" "${KC[$i]}"; done ;;
  key-add)
    ensure; keys_load
    combo_ok "${1:-}"; cmd_ok "${3:-}"
    d=${2:-$3}; d=${d//|/-}
    KK+=("$1"); KD+=("$d"); KC+=("$3"); keys_save; ok ;;
  key-del)
    ensure; keys_load; key_index "${1:-}" || err "No such key."
    unset 'KK[$1]' 'KD[$1]' 'KC[$1]'; KK=("${KK[@]}"); KD=("${KD[@]}"); KC=("${KC[@]}")
    keys_save; ok ;;
  key-set)
    ensure; keys_load; key_index "${1:-}" || err "No such key."
    combo_ok "${2:-}" "$1"; KK[$1]=$2; keys_save; ok ;;
  key-desc)
    ensure; keys_load; key_index "${1:-}" || err "No such key."
    d=${2:-}; d=${d//|/-}; [ -n "$d" ] || err "Write a few words."
    KD[$1]=$d; keys_save; ok ;;
  key-cmd)
    ensure; keys_load; key_index "${1:-}" || err "No such key."
    cmd_ok "${2:-}"; KC[$1]=$2; keys_save; ok ;;
  key-reset)
    ensure; cat "$DEFAULT_KEYS" > "$KEYS_FILE"; ok ;;
  conf)
    ensure
    case "${1:-}" in
      alerts) for k in "${ALERT_KEYS[@]}"; do
                v=$(_conf_raw "$ALERTS" "$k"); alerts_valid "$k" "$v" || v=${ALERT_DEFAULT[$k]}
                printf '%s\t%s\n' "$k" "$v"
              done ;;
      look) for k in $(look_keys); do printf '%s\t%s\n' "$k" "$(look_pending_get "$k")"; done ;;
      *) err "conf alerts|look" ;;
    esac ;;
  conf-set)
    ensure; n=${1:-}; k=${2:-}; v=${3:-}
    case "$n" in
      alerts) alerts_valid "$k" "$v" || err "That value is not allowed for $k."
              set_in "$ALERTS" "$k" "$v" ;;
      look) look_valid "$k" "$v" || err "That value is not allowed for ${k//_/ }."
            set_in "$LOOK_PEND" "$k" "$v"
            case "$k" in *_void|*_shade|*_mist|*_text|*_pale) set_in "$LOOK_PEND" palette custom ;; esac ;;
      *) err "conf-set alerts|look KEY VALUE" ;;
    esac
    ok ;;
  palettes)
    for p in "${PALETTES[@]}"; do
      IFS='|' read -r n l a b <<< "$p"; printf '%s\t%s\t%s %s\n' "$n" "$l" "$a" "$b"
    done ;;
  palette)
    ensure
    for p in "${PALETTES[@]}"; do
      IFS='|' read -r n _ a b <<< "$p"
      [ "$n" = "${1:-}" ] || continue
      read -r -a A <<< "$a"; read -r -a B <<< "$b"; i=0
      for c in void shade mist text pale; do
        set_in "$LOOK_PEND" "shadow_$c" "${A[$i]}"; set_in "$LOOK_PEND" "negative_$c" "${B[$i]}"; i=$((i+1))
      done
      set_in "$LOOK_PEND" palette "$n"; ok
    done
    err "No such palette." ;;
  look-reset)
    ensure; cat "$LOOK_DEFAULT" > "$LOOK_PEND"; ok ;;
  alert-test)
    setsid -f shilp-alert "This is a test of the red alert." >/dev/null 2>&1 || err "Could not show the alert."
    ok ;;
  truth)
    [[ "${1:-}" =~ ^[0-9]{4}-[0-9]{2}-[0-9]{2}$ ]] || err "truth YYYY-MM-DD"
    shilp-truth --text --day "$1" 2>/dev/null | awk '/^[0-9]{4}-[0-9]{2}-[0-9]{2} [0-9:]{5} / {
      t = substr($2, 1, 5); sub(/^[^ ]+ [^ ]+ +/, ""); print t "\t" $0 }' || true ;;
  status)
    bat=$(cat /sys/class/power_supply/BAT*/capacity 2>/dev/null | head -n1 || true)
    bst=$(cat /sys/class/power_supply/BAT*/status 2>/dev/null | head -n1 || true)
    left=""
    en=$(cat /sys/class/power_supply/BAT*/energy_now 2>/dev/null | head -n1 || true)
    pw=$(cat /sys/class/power_supply/BAT*/power_now 2>/dev/null | head -n1 || true)
    if [[ "$en" =~ ^[0-9]+$ ]] && [[ "$pw" =~ ^[0-9]+$ ]] && [ "$pw" -gt 0 ] && [ "$bst" = Discharging ]; then
      m=$((en * 60 / pw)); left="$((m / 60))h $((m % 60))m left"
    fi
    printf 'battery\t%s\nbattery_state\t%s\nbattery_left\t%s\n' "${bat:-}" "${bst:-}" "$left"
    IFS=$'\t' read -r wf nw < <(outside wifi-state || printf 'unknown\t\n') || true
    printf 'wifi\t%s\nnetwork\t%s\n' "${wf:-unknown}" "${nw:-}"
    free -m | awk '/^Mem:/ { printf "ram_used\t%d\nram_total\t%d\n", $3, $2 } /^Swap:/ { printf "swap_used\t%d\nswap_total\t%d\n", $3, $2 }'
    df -m --output=used,size / | awk 'NR == 2 { printf "disk_used\t%d\ndisk_total\t%d\n", $1, $2 }'
    read -r l1 _ < /proc/loadavg; printf 'load\t%s\ncores\t%s\n' "$l1" "$(nproc)"
    tmax=0; for z in /sys/class/thermal/thermal_zone*/temp; do
      [ -r "$z" ] || continue; v=$(cat "$z" 2>/dev/null || echo 0); [ "$v" -gt "$tmax" ] && tmax=$v; done
    printf 'temp\t%s\n' "$((tmax / 1000))"
    b=""; for d in /sys/class/backlight/*; do
      [ -r "$d/brightness" ] || continue; b=$(( $(cat "$d/brightness") * 100 / $(cat "$d/max_brightness") )); break; done
    printf 'brightness\t%s\n' "$b"
    vol=$(wpctl get-volume @DEFAULT_AUDIO_SINK@ 2>/dev/null || true)   # "Volume: 0.45 [MUTED]"
    v=$(awk '{ printf "%d", $2 * 100 }' <<< "$vol"); [[ "$vol" == *MUTED* ]] && v="$v muted"
    printf 'volume\t%s\n' "$v"
    printf 'uptime\t%s\n' "$(uptime -p 2>/dev/null | sed 's/^up //' || true)"
    printf 'zone_apps\t%s\n' "$(systemctl --user list-units --type=scope --state=active --plain --no-legend 'zone-*' 2>/dev/null | wc -l)"
    printf 'face\t%s\n' "$(cat "$HOME/.cache/shilp/mode" 2>/dev/null || echo shadow)" ;;
  services)
    list() {   # $1 = --user or --system
      systemctl "$1" list-units --type=service --all --plain --no-legend 2>/dev/null |
        awk '$2 == "loaded" { u = $1; st = $3 "/" $4; $1 = $2 = $3 = $4 = ""; sub(/^ +/, ""); print u "\t" st "\t" $0 }'
    }
    list --user | while IFS=$'\t' read -r u st desc; do printf 'yours\t%s\t%s\t%s\n' "$u" "$st" "$desc"; done
    outside system-services | while IFS=$'\t' read -r u st desc; do
      case "$u" in shilp*) k=shilp ;; *) k=system ;; esac
      printf '%s\t%s\t%s\t%s\n' "$k" "$u" "$st" "$desc"
    done ;;
  svc)
    a=${1:-}; sc=${2:-}; u=${3:-}
    case "$a" in start|stop|restart) ;; *) err "start, stop or restart" ;; esac
    [[ "$u" =~ ^[A-Za-z0-9@._:-]+\.service$ ]] || err "Not a service name."
    IFS= read -r pw || err "No password."
    if [ "$sc" = user ]; then
      r=$(printf '%s\n' "$pw" | socat -t 10 - UNIX-CONNECT:/run/shilp-auth.sock 2>/dev/null) || r=""
      unset pw
      [ "$r" = OK ] || { echo WRONG; exit 0; }
      systemctl --user "$a" "$u" || err "systemd could not $a $u."
      logger -t zone "SERVICE ${a/%p/pp}ed (yours): $u"
      ok
    elif [ "$sc" = system ]; then
      # system services: the small root helper checks the password and does it
      r=$(printf '%s\n%s %s\n' "$pw" "$a" "$u" | socat -t 30 - UNIX-CONNECT:/run/shilp-svc.sock 2>/dev/null) || r=""
      unset pw
      case "$r" in OK) ok ;; NO) echo WRONG; exit 0 ;; *) err "${r:-The service helper did not answer.}" ;; esac
    fi
    err "user or system" ;;
  quick)
    case "${1:-}" in
      wifi-toggle|lock|sleep|restart|poweroff|logout|mode-toggle) outside "$1" >/dev/null 2>&1 & ok ;;
      volume-up) wpctl set-volume -l 1.0 @DEFAULT_AUDIO_SINK@ 5%+ || err "No sound device."; ok ;;
      volume-down) wpctl set-volume @DEFAULT_AUDIO_SINK@ 5%- || err "No sound device."; ok ;;
      mute) wpctl set-mute @DEFAULT_AUDIO_SINK@ toggle || err "No sound device."; ok ;;
      mic) wpctl set-mute @DEFAULT_AUDIO_SOURCE@ toggle || err "No microphone."; ok ;;
      bright-up) brightnessctl -q set 10%+ || err "No screen brightness control."; ok ;;
      bright-down) brightnessctl -q -n 5% set 10%- || err "No screen brightness control."; ok ;;
      *) err "Unknown quick action." ;;
    esac ;;
  audio)
    # kind id name volume muted default   (kind: out | in | app)
    ds=$(pactl get-default-sink 2>/dev/null || true); dm=$(pactl get-default-source 2>/dev/null || true)
    pactl -f json list sinks 2>/dev/null | jq -r --arg d "$ds" '.[] | ["out", (.index|tostring), (.description // .name),
      ((.volume | to_entries[0].value.value_percent // "0%") | sub("%"; "")), (if .mute then "1" else "0" end),
      (if .name == $d then "1" else "0" end), .name] | @tsv' || true
    pactl -f json list sources 2>/dev/null | jq -r --arg d "$dm" '.[]
      | select((.name | test("monitor$")) | not) | ["in", (.index|tostring), (.description // .name),
      ((.volume | to_entries[0].value.value_percent // "0%") | sub("%"; "")), (if .mute then "1" else "0" end),
      (if .name == $d then "1" else "0" end), .name] | @tsv' || true
    pactl -f json list sink-inputs 2>/dev/null | jq -r '.[] | ["app", (.index|tostring),
      (.properties["application.name"] // .properties["media.name"] // "an app"),
      ((.volume | to_entries[0].value.value_percent // "0%") | sub("%"; "")), (if .mute then "1" else "0" end), "0", ""] | @tsv' || true ;;
  audio-set)
    k=${1:-}; id=${2:-}; what=${3:-}; v=${4:-}
    [[ "$id" =~ ^[0-9]+$ ]] || err "Not a sound device."
    case "$k" in out) t=sink ;; in) t=source ;; app) t=sink-input ;; *) err "out, in or app" ;; esac
    case "$what" in
      volume) { [[ "$v" =~ ^[0-9]+$ ]] && [ "$v" -le 100 ]; } || err "0 to 100"; pactl "set-$t-volume" "$id" "$v%" || err "Could not change it." ;;
      mute) pactl "set-$t-mute" "$id" toggle || err "Could not change it." ;;
      default) [ "$k" != app ] || err "Apps have no default."
               n=$(pactl -f json list "${t}s" | jq -r --argjson i "$id" '.[] | select(.index == $i) | .name')
               { [ -n "$n" ] && pactl "set-default-$t" "$n"; } || err "Could not change it." ;;
      *) err "volume, mute or default" ;;
    esac
    ok ;;
  display)
    # out NAME connected|disconnected CURRENT primary(1/0) | mode OUT MODE current(1/0) | brightness N | night N
    xrandr --query 2>/dev/null | awk '
      /^[A-Za-z0-9-]+ (connected|disconnected)/ { o = $1; st = $2; pr = ($3 == "primary") ? 1 : 0; cur = ""
        for (i = 3; i <= NF; i++) if ($i ~ /^[0-9]+x[0-9]+\+/) { cur = $i; sub(/\+.*/, "", cur) }
        print "out\t" o "\t" st "\t" cur "\t" pr; next }
      /^   [0-9]+x[0-9]+/ && o != "" { c = ($0 ~ /\*/) ? 1 : 0; print "mode\t" o "\t" $1 "\t" c }' || true
    printf 'brightness\t%s\n' "$(brightnessctl -m 2>/dev/null | awk -F, '{ gsub("%", "", $4); print $4; exit }')"
    printf 'night\t%s\n' "$(awk '$1 == "night" { v = $2 } END { print v + 0 }' "$DISPLAY_CONF" 2>/dev/null || echo 0)" ;;
  display-mode)
    o=${1:-}; m=${2:-}
    { [[ "$o" =~ ^[A-Za-z0-9-]+$ ]] && [[ "$m" =~ ^[0-9]+x[0-9]+i?$ ]]; } || err "Not a screen or size."
    xrandr --output "$o" --mode "$m" 2>/dev/null || err "That screen can't use $m."
    remember mode "$o" "$m"; logger -t zone "PANEL screen $o set to $m"; ok ;;
  display-place)
    o=${1:-}; w=${2:-}
    [[ "$o" =~ ^[A-Za-z0-9-]+$ ]] || err "Not a screen."
    main=$(xrandr --query | awk '/ connected primary/ { p = $1 } / connected/ && !m { m = $1 } END { print (p ? p : m) }')
    case "$w" in
      mirror) xrandr --output "$o" --auto --same-as "$main" ;;
      left) xrandr --output "$o" --auto --left-of "$main" ;;
      right) xrandr --output "$o" --auto --right-of "$main" ;;
      above) xrandr --output "$o" --auto --above "$main" ;;
      off) [ "$o" != "$main" ] || err "The laptop's own screen stays on."; xrandr --output "$o" --off ;;
      *) err "mirror, left, right, above or off" ;;
    esac || err "That screen could not be placed."
    remember place "$o" "$w"; logger -t zone "PANEL screen $o: $w"; ok ;;
  night)
    n=${1:-0}; { [[ "$n" =~ ^[0-9]+$ ]] && [ "$n" -le 100 ]; } || err "0 to 100"
    g=$(awk -v n="$n" 'BEGIN { printf "1:%.2f:%.2f", 1 - 0.22 * n / 100, 1 - 0.55 * n / 100 }')
    xrandr --query | awk '/ connected/ { print $1 }' | while read -r o; do xrandr --output "$o" --gamma "$g" 2>/dev/null || true; done
    remember night "$n" ""; ok ;;
  brightness)
    n=${1:-}; { [[ "$n" =~ ^[0-9]+$ ]] && [ "$n" -ge 5 ] && [ "$n" -le 100 ]; } || err "5 to 100"
    brightnessctl -q set "$n%" || err "No screen brightness control."; ok ;;
  display-apply)   # at login: your saved screen settings
    [ -f "$DISPLAY_CONF" ] || exit 0
    while read -r k a b; do
      case "$k" in
        mode) if [[ "$a" =~ ^[A-Za-z0-9-]+$ ]] && [[ "$b" =~ ^[0-9]+x[0-9]+i?$ ]]; then xrandr --output "$a" --mode "$b" 2>/dev/null || true; fi ;;
        place) if [[ "$a" =~ ^[A-Za-z0-9-]+$ ]]; then bash "$0" display-place "$a" "$b" >/dev/null 2>&1 || true; fi ;;
        night) if [[ "$a" =~ ^[0-9]+$ ]]; then bash "$0" night "$a" >/dev/null 2>&1 || true; fi ;;
      esac
    done < "$DISPLAY_CONF"
    exit 0 ;;
  perf)
    c=/sys/devices/system/cpu/cpu0/cpufreq
    printf 'governor\t%s\n' "$(cat $c/scaling_governor 2>/dev/null || echo unknown)"
    printf 'governors\t%s\n' "$(cat $c/scaling_available_governors 2>/dev/null || true)"
    printf 'freq\t%s\n' "$(( $(cat $c/scaling_cur_freq 2>/dev/null || echo 0) / 1000 ))"
    printf 'freq_max\t%s\n' "$(( $(cat $c/cpuinfo_max_freq 2>/dev/null || echo 0) / 1000 ))"
    awk '/^SwapTotal/ { t = $2 } /^SwapFree/ { f = $2 } /^MemAvailable/ { a = $2 } END {
         printf "swap_used\t%d\nswap_total\t%d\nram_free\t%d\n", (t - f) / 1024, t / 1024, a / 1024 }' /proc/meminfo
    systemctl --user list-units --type=scope --state=active --plain --no-legend 'zone-*' 2>/dev/null | awk '{ print $1 }' |
    while read -r u; do
      printf 'app\t%s\t%s\t%s\t%s\n' "$u" "$(systemctl --user show -p Description --value "$u")" \
        "$(systemctl --user show -p MemoryCurrent --value "$u")" "$(systemctl --user show -p CPUUsageNSec --value "$u")"
    done ;;
  root)   # root ACTION ARG, password on stdin: governor MODE | slot-boot N | slot-delete N | gc
    a=${1:-}; u=${2:-x}
    case "$a" in governor|slot-boot|slot-delete|gc) ;; *) err "Not allowed." ;; esac
    IFS= read -r pw || err "No password."
    r=$(printf '%s\n%s %s\n' "$pw" "$a" "$u" | socat -t 60 - UNIX-CONNECT:/run/shilp-svc.sock 2>/dev/null) || r=""
    unset pw
    case "$r" in OK) ok ;; NO) echo WRONG; exit 0 ;; *) err "${r:-The helper did not answer.}" ;; esac ;;
  slots)
    P=/nix/var/nix/profiles/system
    cur=$(readlink -f /run/current-system 2>/dev/null || true); boot=$(readlink -f /run/booted-system 2>/dev/null || true)
    def=$(readlink -f "$P" 2>/dev/null || true)
    for l in "$P"-*-link; do
      [ -e "$l" ] || continue
      n=${l##*/system-}; n=${n%-link}; t=$(readlink -f "$l")
      when=$(date -d "@$(stat -L -c %Y "$l" 2>/dev/null || stat -c %Y "$l")" '+%Y-%m-%d %H:%M' 2>/dev/null || echo "?")
      label=${t#*-nixos-system-}; label=${label#*-}
      f=""; [ "$t" = "$cur" ] && f="${f}now,"; [ "$t" = "$boot" ] && f="${f}started,"; [ "$t" = "$def" ] && f="${f}next,"
      printf '%s\t%s\t%s\t%s\n' "$n" "$when" "$label" "${f%,}"
    done | sort -n
    printf 'free\t%s\n' "$(df -m --output=avail /nix/store 2>/dev/null | tail -n1 | tr -d ' ')" ;;
  loadouts)
    for b in "${LOADOUTS[@]}"; do IFS='|' read -r n l s _ <<< "$b"; printf '%s\t%s\tbuilt-in\t%s\n' "$n" "$l" "$s"; done
    for f in "$LOADOUT_DIR"/*.conf; do
      [ -e "$f" ] || continue; n=$(basename "$f" .conf)
      printf '%s\t%s\tyours\t%s\n' "$n" "$n" "saved $(date -r "$f" '+%d %b')"
    done ;;
  loadout)
    ensure; n=${1:-}; found=""
    for b in "${LOADOUTS[@]}"; do
      IFS='|' read -r bn _ _ kv <<< "$b"
      [ "$bn" = "$n" ] || continue; found=1
      for pair in $kv; do apply_pair "${pair%%=*}" "${pair#*=}"; done
    done
    if [ -z "$found" ]; then
      { valid_name "$n" && [ -f "$LOADOUT_DIR/$n.conf" ]; } || err "No such loadout."
      while IFS='=' read -r k v; do [ -n "$k" ] && apply_pair "$k" "$v"; done < <(grep -v '^#' "$LOADOUT_DIR/$n.conf")
    fi
    ok ;;
  loadout-save)
    ensure; n=${1:-}; valid_name "$n" || err "Use letters, digits, - or _ only."
    for b in "${LOADOUTS[@]}"; do [ "${b%%|*}" = "$n" ] && err "That name belongs to a built-in loadout."; done
    mkdir -p "$LOADOUT_DIR"
    { echo "# Loadout $n: look and alarm-sound settings, saved from the Control Panel"
      for k in $(look_keys); do [ "$k" = palette ] || echo "$k=$(look_pending_get "$k")"; done
      echo "palette=$(look_pending_get palette)"
      for k in sound sound_volume; do v=$(_conf_raw "$ALERTS" "$k"); [ -n "$v" ] && echo "alert.$k=$v"; done
    } > "$LOADOUT_DIR/$n.conf"
    logger -t zone "PANEL loadout $n saved"; ok ;;
  loadout-del)
    n=${1:-}; { valid_name "$n" && [ -f "$LOADOUT_DIR/$n.conf" ]; } || err "No such loadout of yours."
    rm -f -- "${LOADOUT_DIR:?}/${n:?}.conf"; ok ;;
  character)
    since=$(git -C "$HOME/shilp" log --reverse --format=%cs 2>/dev/null | head -n1 || true)
    [ -n "$since" ] || since=$(date -r "$HOME/shilp" +%F 2>/dev/null || date +%F)
    days=$(( ( $(date +%s) - $(date -d "$since" +%s) ) / 86400 + 1 ))
    printf 'name\t%s\nsince\t%s\ndays\t%s\n' "$(id -un)" "$since" "$days"
    for z in red offline yellow green; do printf 'apps_%s\t%s\n' "$z" "$(grep -lx "zone=$z" "$REAL_APPS"/*.conf 2>/dev/null | wc -l)"; done
    printf 'keys\t%s\n' "$(grep -cv '^#\|^ *$' "$REAL_KEYS" 2>/dev/null || echo 0)"
    printf 'slots\t%s\n' "$(find /nix/var/nix/profiles -maxdepth 1 -name 'system-*-link' 2>/dev/null | wc -l)"
    printf 'palette\t%s\n' "$(LOOK_FILE=$REAL_LOOK look_get palette)"
    printf 'quests_done\t%s\n' "$(quests_count "done")"
    printf 'quests_open\t%s\n' "$(quests_count open)" ;;
  stats)
    # app NAME ZONE SECONDS (last 7 days) | day DATE connections wrong_passwords apps_opened
    journalctl --since "7 days ago" -o short-unix --no-pager -q -t zone 2>/dev/null |
      awk -v now="$(date +%s)" '
        / START [A-Z]+ / { split($0, a, " START "); split(a[2], w, " "); k = w[2] "\t" w[1]; open[k] = $1; next }
        / END +[A-Z]+ / { split($0, a, " END "); sub(/^ +/, "", a[2]); split(a[2], w, " "); k = w[2] "\t" w[1]
          if (k in open) { sec[k] += $1 - open[k]; delete open[k] } }
        END { for (k in open) sec[k] += now - open[k]; for (k in sec) printf "app\t%s\t%d\n", k, sec[k] }' |
      sort -t "$(printf '\t')" -k4,4nr | head -n 12
    for i in 6 5 4 3 2 1 0; do
      dd=$(date -d "-$i day" +%F)
      rg=(--since "$dd 00:00:00" --until "$dd 23:59:59")
      c=$(journalctl "${rg[@]}" -q -k --grep 'shilp-net: ' --no-pager 2>/dev/null | wc -l)
      w=$(journalctl "${rg[@]}" -q --grep 'authentication failure|PASSWORD wrong' --no-pager 2>/dev/null | wc -l)
      o=$(journalctl "${rg[@]}" -q -t zone --grep '^START ' --no-pager 2>/dev/null | wc -l)
      printf 'day\t%s\t%s\t%s\t%s\n' "$dd" "$c" "$w" "$o"
    done ;;
  quests)
    [ -f "$QUESTS" ] || exit 0
    awk -F'|' '$1 == "Q" { q++; s = 0; print "Q\t" q - 1 "\t" $2 } $1 == "S" && q { print "S\t" q - 1 "\t" s++ "\t" $2 "\t" $3 }' "$QUESTS" ;;
  quest-add)   t=$(clean "${1:-}"); [ -n "$t" ] || err "Give it a name."; echo "Q|$t" >> "$QUESTS"; ok ;;
  quest-del)   quest_edit del "${1:-}" ;;
  quest-rename) quest_edit rename "${1:-}" "$(clean "${2:-}")" ;;
  step-add)    quest_edit step-add "${1:-}" "$(clean "${2:-}")" ;;
  step-toggle) quest_edit step-toggle "${1:-}" "${2:-}" ;;
  step-del)    quest_edit step-del "${1:-}" "${2:-}" ;;
  codex)
    cat "${SHILP_CODEX:-/etc/shilp/codex.txt}" 2>/dev/null || err "The codex is missing." ;;
  changes)
    ensure; changes ;;
  apply)
    ensure
    list=$(changes | paste -sd ',' -)
    [ -n "$list" ] || ok
    IFS= read -r pw || err "No password."
    r=$(printf '%s\n' "$pw" | socat -t 10 - UNIX-CONNECT:/run/shilp-auth.sock 2>/dev/null) || r=""
    unset pw
    if [ "$r" != OK ]; then logger -t zone "SETTINGS not applied: wrong password"; echo WRONG; exit 0; fi
    if ! diff -rq "$REAL_APPS" "$SHILP_APPS" >/dev/null 2>&1; then
      rm -f "$REAL_APPS"/*.conf; cp -a "$SHILP_APPS"/. "$REAL_APPS"/
    fi
    if ! cmp -s "$REAL_KEYS" "$KEYS_FILE"; then
      mkdir -p "$(dirname "$REAL_KEYS")"; cat "$KEYS_FILE" > "$REAL_KEYS"   # the watcher applies it
    fi
    if [ -s "$ALERTS" ] && ! cmp -s "$REAL_ALERTS" "$ALERTS"; then cat "$ALERTS" > "$REAL_ALERTS"; fi
    if ! cmp -s "$REAL_LOOK" "$LOOK_PEND"; then cat "$LOOK_PEND" > "$REAL_LOOK"; fi   # the watcher applies it
    logger -t zone "SETTINGS applied from the panel: $list"
    ok ;;
  discard)
    rm -rf "$SHILP_APPS" "$KEYS_FILE" "$ALERTS" "$LOOK_PEND"; ensure; ok ;;
  *)
    err "usage: shilp-panel-ctl COMMAND (see the top of this file)" ;;
esac
