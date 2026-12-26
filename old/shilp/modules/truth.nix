# The truth log: what the system did, in plain words, for the last 30 days.
#   shilp-truth          opens it in a window (Super+T)
#   shilp-truth --text   prints it
#   shilp-truth --text --day 2026-11-21   one day only (the Control Panel's TRUTH page)
# It shows: apps opened/closed and their zone and permissions, settings and key
# changes, locking and wrong passwords, USB, admin use, Wi-Fi on/off, every new
# internet connection, and files created/deleted/moved inside sandbox folders.
{ pkgs, ... }:
let
  s = import ../settings.nix;

  plain = pkgs.writeText "shilp-truth.awk" ''
    function rest(n,   i, r) { r = ""; for (i = n; i <= NF; i++) r = r (i > n ? " " : "") $i; return r }
    function field(k,   i) { for (i = 1; i <= NF; i++) if (index($i, k "=") == 1) return substr($i, length(k) + 2); return "?" }
    {
      t = substr($1, 1, 16); sub("T", " ", t)
      tag = $3; sub(/\[.*$/, "", tag); sub(/:$/, "", tag)
      msg = $0; sub(/^[^ ]+ [^ ]+ [^ ]+ /, "", msg)
      out = ""
      if (msg ~ /shilp-net: /) {
        out = "Internet connection out to " field("DST") " port " field("DPT") " (" field("PROTO") ")"
      } else if (msg ~ /authentication failure/) {
        out = (tag ~ /sudo/) ? "Wrong password for admin rights" : "Wrong password typed on the lock screen"
      } else if (tag == "zone") {
        split(msg, w, " ")
        if (w[1] == "START") {
          m = msg; sub(/^START /, "", m); n = split(m, p, " [|] ")
          split(p[1], za, " "); perms = p[2]; gsub(":", " ", perms); gsub(/ usb /, " USB ", perms)
          gsub(/ on/, " on,", perms); gsub(/ off/, " off,", perms); sub(/,$/, "", perms)
          lim = p[3]; gsub("<=", " up to ", lim)
          out = "Opened " za[2] " in " za[1] ": " perms ". Limits: " lim "."
        } else if (w[1] == "END") {
          m = msg; sub(/^END +/, "", m); split(m, za, " ")
          code = m; sub(/.*exit /, "", code); sub(/\)/, "", code)
          out = "Closed " za[2] " (" za[1] ")" (code == "0" ? "" : ", it ended with error " code)
        } else if (w[1] == "CLOSED")   { out = "You closed an app from the Control Panel: " w[4]
        } else if (w[1] == "SETTINGS") { m = msg; sub(/^SETTINGS /, "", m); out = "Settings: " m
        } else if (w[1] == "KEYS")     { m = msg; sub(/^KEYS /, "", m); out = "Keys: " m
        } else if (w[1] == "LOCK")     {
          if (msg ~ /unlocked/) out = "Unlocked (right password)"
          else if (msg ~ /not locked/) out = "Lid closed with Caps Lock ON: not locked"
          else if (msg ~ /locked \(login\)/) out = "Login screen shown"
          else if (msg ~ /locked \(lid\)/) out = "Lid closed: screen locked"
          else if (msg ~ /locked/) out = "Screen locked"
          else { m = msg; sub(/^LOCK /, "", m); out = m }
        } else if (w[1] == "PASSWORD") { out = "Wrong password typed in the Control Panel"
        } else if (w[1] == "FILE") {
          ev = w[2]; f = msg; sub(/^FILE [^ ]+ [^ ]+ /, "", f)
          what = (ev ~ /ISDIR/) ? "Folder" : "File"
          if (ev ~ /CREATE/) act = "created"; else if (ev ~ /DELETE/) act = "deleted"
          else if (ev ~ /MOVED_TO/) act = "moved in"; else if (ev ~ /MOVED_FROM/) act = "moved out"; else act = ev
          out = what " " act " in " w[3] " " f
        } else if (w[1] == "USB")  { m = msg; sub(/^USB /, "", m); out = "USB: " m
        } else if (w[1] == "WIFI") { out = "Wi-Fi turned " w[2]
        } else if (w[1] == "MODE") { out = "Switched to " (w[2] == "negative" ? "Negative" : "Shadow")
        } else if (w[1] == "ALERT") { m = msg; sub(/^ALERT /, "", m); out = "Red alert " m
        } else if (w[1] == "WINDOW") { m = msg; sub(/^WINDOW /, "", m); out = "Window: " m
        } else if (w[1] == "SERVICE") { m = msg; sub(/^SERVICE /, "", m); out = "Service " m
        } else if (w[1] == "PANEL") { m = msg; sub(/^PANEL /, "", m); out = "Control Panel: " m
        } else if (w[1] == "COMMAND") { m = msg; sub(/^COMMAND /, "", m); out = "Command " m
        } else out = msg
      } else if (tag == "sudo") {
        if (msg ~ /COMMAND=/) { m = msg; sub(/.*COMMAND=/, "", m); out = "Admin rights used for: " m } else next
      } else if (tag == "usbguard-daemon") { out = "USB guard: " msg
      } else out = tag ": " msg
      print t "  " out
    }
  '';

  truth = pkgs.writeShellApplication {
    name = "shilp-truth";
    runtimeInputs = with pkgs; [ systemd coreutils gawk less ];
    text = ''
      if [ "''${1:-}" != --text ]; then
        exec shilp-term -T "Truth log" -e sh -c 'shilp-truth --text | less +G'
      fi
      r=(--since "30 days ago")
      if [ "''${2:-}" = --day ]; then
        [[ "''${3:-}" =~ ^[0-9]{4}-[0-9]{2}-[0-9]{2}$ ]] || { echo "usage: shilp-truth --text --day YYYY-MM-DD" >&2; exit 2; }
        r=(--since "$3 00:00:00" --until "$3 23:59:59")
      fi
      {
        journalctl "''${r[@]}" -o short-iso --no-pager -q -t zone -t usbguard-daemon -t sudo
        journalctl "''${r[@]}" -o short-iso --no-pager -q -k --grep 'shilp-net: '
        journalctl "''${r[@]}" -o short-iso --no-pager -q --grep 'authentication failure'
      } 2>/dev/null | sort -s -k1,1 | awk -f ${plain}
      if [ "''${2:-}" != --day ]; then
        echo
        echo "  (newest at the bottom; kept for at least 30 days)"
      fi
    '';
  };
in {
  environment.systemPackages = [ truth ];

  # Keep at least 30 days of history (up to 500 MB).
  services.journald.extraConfig = ''
    SystemMaxUse=500M
    MaxRetentionSec=0
  '';

  # Log every new outgoing internet connection made by your apps.
  networking.nftables.enable = true;
  networking.nftables.tables.shilp-log = {
    family = "inet";
    content = ''
      chain out {
        type filter hook output priority 100; policy accept;
        ct state new meta skuid 1000 log prefix "shilp-net: " flags skuid
      }
    '';
  };

  # Log files created, deleted or moved inside the sandbox folders (~/.zones).
  systemd.user.services.shilp-watch = {
    description = "Shilp: note file changes inside sandbox folders";
    wantedBy = [ "default.target" ];
    path = with pkgs; [ inotify-tools util-linux coreutils ];
    script = ''
      mkdir -p "$HOME/.zones"
      inotifywait -m -r -q -e create,delete,moved_to,moved_from \
        --excludei '(cache|-journal$|-wal$|-shm$|\.tmp$|lock$)' \
        --format '%e|%w%f' "$HOME/.zones" |
      while IFS='|' read -r ev path; do
        rel=''${path#"$HOME"/.zones/}; z=''${rel%%/*}; rest=''${rel#*/}
        app=''${rest%%/*}; f=''${rest#*/}
        logger -t zone "FILE $ev ''${z^^} $app: $f"
      done
    '';
  };

  users.users.${s.user}.extraGroups = [ "systemd-journal" ];
}
