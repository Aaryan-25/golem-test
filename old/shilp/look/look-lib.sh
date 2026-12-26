# Shared rules for ~/shilp/look.conf and ~/shilp/alerts.conf: what each setting may be,
# and how a value is read (yours if it is valid, else the starting value).
# Used by shilp-look (everything that draws) and by the Control Panel.

LOOK_FILE=${LOOK_FILE:-$HOME/shilp/look.conf}
LOOK_DEFAULT=${LOOK_DEFAULT:-/etc/shilp/look.default.conf}

_num_in() { [[ "$1" =~ ^[0-9]+$ ]] && [ "$1" -ge "$2" ] && [ "$1" -le "$3" ]; }
_onoff() { [ "$1" = on ] || [ "$1" = off ]; }
_hex() { [[ "$1" =~ ^#[0-9a-fA-F]{6}$ ]]; }

# look_valid KEY VALUE: 0 if VALUE is allowed for KEY
look_valid() {
  local k=$1 v=$2
  case "$k" in
    face) [ "$v" = shadow ] || [ "$v" = negative ] ;;
    palette) [[ "$v" =~ ^[a-z0-9-]{1,30}$ ]] ;;
    shadow_void|shadow_shade|shadow_mist|shadow_text|shadow_pale) _hex "$v" ;;
    negative_void|negative_shade|negative_mist|negative_text|negative_pale) _hex "$v" ;;
    veil_motes|wall_motes) _num_in "$v" 300 6000 ;;
    veil_speed) _num_in "$v" 20 300 ;;
    veil_bright) _num_in "$v" 30 200 ;;
    veil_sigil_every) _num_in "$v" 15 120 ;;
    veil_sigil|veil_scan|wall|wall_pause_covered) _onoff "$v" ;;
    fx_transitions|fx_sigil|fx_icons|fx_sound) _onoff "$v" ;;
    wall_fps) _num_in "$v" 5 30 ;;
    wall_pause_battery|fx_volume) _num_in "$v" 0 100 ;;
    lock) [ "$v" = veil ] || [ "$v" = plain ] ;;
    font|term_font) [[ "$v" =~ ^[A-Za-z0-9\ ]{1,40}$ ]] ;;
    font_size|term_size) _num_in "$v" 8 24 ;;
    focus_width) _num_in "$v" 0 4 ;;
    focus_color) case "$v" in pale|text|mist|shade) return 0 ;; esac; _hex "$v" ;;
    *) return 1 ;;
  esac
}

# alerts_valid KEY VALUE: the same rules as the text panel's Red alert section
alerts_valid() {
  local k=$1 v=$2
  case "$k" in
    key) [[ "$v" =~ ^[A-Za-z0-9_]{1,20}$ ]] ;;
    presses) _num_in "$v" 1 20 ;;
    battery|disk|sound) _onoff "$v" ;;
    battery_at|disk_at) _num_in "$v" 1 99 ;;
    sound_volume) _num_in "$v" 0 100 ;;
    *) return 1 ;;
  esac
}

# _conf_raw FILE KEY: the last value set for KEY in FILE (empty if none)
_conf_raw() { [ -f "$1" ] && awk -F= -v k="$2" '$1 == k { sub(/^[^=]*=/, ""); v = $0 } END { print v }' "$1"; }

# look_get KEY: your value if valid, else the starting value
look_get() {
  local v
  v=$(_conf_raw "$LOOK_FILE" "$1")
  if [ -n "$v" ] && look_valid "$1" "$v"; then printf '%s\n' "$v"; return 0; fi
  _conf_raw "$LOOK_DEFAULT" "$1"
}

# look_colors FACE: "void shade mist text pale" for that face
look_colors() {
  local f=$1 c out=""
  for c in void shade mist text pale; do out="$out $(look_get "${f}_$c")"; done
  printf '%s\n' "${out# }"
}
