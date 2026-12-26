# shilp-update: bring Shilp up to date from GitHub, without a new installer.
#   1. Your tweaks on the pendrive (app settings, keys, remembered workspaces, alerts, look) are saved.
#   2. It shows what changed on GitHub and asks before doing anything.
#   3. The new recipe comes from GitHub; your tweaks are laid back on top (yours win).
#   4. Shilp is rebuilt (only changed parts are downloaded). If that fails, nothing changes.
#   5. It asks whether to send your tweaks back up to GitHub.
# The old recipe is always kept as a git branch named before-update-<date>.
# First use asks once for a GitHub token (the repo is private).
{ pkgs, ... }:
let
  s = import ../settings.nix;

  update = pkgs.writeShellApplication {
    name = "shilp-update";
    runtimeInputs = with pkgs; [ git coreutils gawk networkmanager util-linux diffutils ];
    text = ''
      dir="$HOME/shilp"
      url="''${SHILP_REPO_URL:-https://github.com/${s.githubRepo}}"
      tokfile="$HOME/.config/shilp/github-token"
      tweaks=(apps keys.conf placements.conf alerts.conf look.conf display.conf quests.conf loadouts)

      ask() { local a; read -r -p "$1 [y/N] " a; [ "$a" = y ] || [ "$a" = Y ]; }
      say() { printf '\n  %s\n' "$*"; }

      if [ "''${1:-}" = --token ] || { [ ! -s "$tokfile" ] && [ -z "''${SHILP_NO_TOKEN:-}" ]; }; then
        say "Shilp needs a GitHub token once, because your repo is private."
        say "On github.com: Settings > Developer settings > Fine-grained tokens > Generate:"
        say "  repository access: only ${s.githubRepo};  permissions: Contents = Read and write."
        read -r -s -p "  Paste the token (nothing shows) and press Enter: " t; echo
        [ -n "$t" ] || { say "No token given. Nothing changed."; exit 1; }
        mkdir -p "$(dirname "$tokfile")"; umask 077; printf '%s' "$t" > "$tokfile"; chmod 600 "$tokfile"
        say "Token saved in ~/.config/shilp (only you can read it)."
        [ "''${1:-}" = --token ] && exit 0
      fi
      tok=$(cat "$tokfile" 2>/dev/null || true)
      auth="AUTHORIZATION: basic $(printf 'x-access-token:%s' "$tok" | base64 -w0)"
      G() { git -C "$dir" -c "http.https://github.com/.extraheader=$auth" "$@"; }

      if [ -z "''${SHILP_REPO_URL:-}" ] && [ "$(nmcli radio wifi 2>/dev/null)" != enabled ]; then
        say "Wi-Fi is off. Turn it on (Super+N), connect (Super+W), then run shilp-update again."; exit 1
      fi

      cd "$dir"
      git config user.name shilpkaar; git config user.email shilpkaar@shilp
      git add -A; git commit -qm "pendrive tweaks $(date '+%F %T')" >/dev/null 2>&1 || true
      git remote get-url origin >/dev/null 2>&1 || git remote add origin "$url"
      say "Checking GitHub..."
      if ! G fetch -q origin main; then
        say "Could not reach GitHub (check the internet, or run: shilp-update --token)."; exit 1
      fi

      code=(. ':!apps' ':!keys.conf' ':!placements.conf' ':!alerts.conf' ':!look.conf' ':!display.conf' ':!quests.conf' ':!loadouts')
      changed=1
      if git diff --quiet HEAD origin/main -- "''${code[@]}"; then
        changed=0
        say "Shilp itself is already up to date."
      else
        say "These parts changed on GitHub:"
        git diff --stat HEAD origin/main -- "''${code[@]}" | sed 's/^/    /'
        if ! ask "  Bring them in and rebuild Shilp?"; then say "Nothing changed."; exit 0; fi
      fi

      # Line the recipe up with GitHub, then lay your tweaks back on top (yours win).
      backup="before-update-$(date +%Y%m%d-%H%M%S)"
      git branch -f "$backup" HEAD
      keep=$(mktemp -d)
      # Keys GitHub had last time you updated: only keys newer than that are offered to you,
      # so a key you deleted on purpose doesn't come back.
      base=$(git merge-base HEAD origin/main 2>/dev/null || true)
      if [ -n "$base" ]; then git show "$base:keys.conf" > "$keep/keys.base" 2>/dev/null || true; fi
      touch "$keep/keys.base"
      for f in "''${tweaks[@]}"; do if [ -e "$f" ]; then cp -a "$f" "$keep/"; fi; done
      git reset -q --hard origin/main
      if [ -d "$keep/apps" ]; then mkdir -p apps; cp -a "$keep/apps/." apps/; fi
      if [ -e "$keep/placements.conf" ]; then cp -a "$keep/placements.conf" .; fi
      if [ -e "$keep/alerts.conf" ]; then cp -a "$keep/alerts.conf" .; fi
      if [ -e "$keep/look.conf" ]; then cp -a "$keep/look.conf" .; fi   # new look settings fall back to GitHub's
      for f in display.conf quests.conf; do if [ -e "$keep/$f" ]; then cp -a "$keep/$f" .; fi; done
      if [ -d "$keep/loadouts" ]; then mkdir -p loadouts; cp -a "$keep/loadouts/." loadouts/; fi
      # Keys: yours stay exactly; keys new on GitHub (on combos you don't use) are added.
      if [ -e "$keep/keys.conf" ]; then
        awk -F'|' 'function key(   k) { k = $1; gsub(/ /, "", k); return tolower(k) }
                   FILENAME == ARGV[1] { if ($0 !~ /^ *#/ && NF >= 3) old[key()] = 1; next }
                   FILENAME == ARGV[2] { if ($0 !~ /^ *#/ && NF >= 3) mine[key()] = 1; print; next }
                   $0 !~ /^ *#/ && NF >= 3 && !(key() in mine) && !(key() in old) { print }' \
          "$keep/keys.base" "$keep/keys.conf" keys.conf > "$keep/keys.merged"
        cp "$keep/keys.merged" keys.conf
      fi
      rm -rf "$keep"
      git add -A; git commit -qm "pendrive tweaks $(date '+%F %T')" >/dev/null 2>&1 || true

      rebuild() {
        if [ -n "''${SHILP_REBUILD:-}" ]; then bash -c "$SHILP_REBUILD"
        else sudo nixos-rebuild switch --flake "$dir#pendrive"; fi
      }
      if [ "$changed" = 1 ]; then
        say "Rebuilding Shilp (your password, then a while: only changed parts download)..."
        if ! rebuild; then
          git reset -q --hard "$backup"
          say "The rebuild failed, so nothing changed: Shilp and its recipe are as before."
          logger -t zone "UPDATE failed; nothing changed"; exit 1
        fi
        logger -t zone "UPDATE done (old recipe kept as $backup)"
        say "Updated. The old recipe is kept as branch $backup; older versions stay in the boot menu."
      fi

      if [ -n "$(git log --oneline origin/main..HEAD 2>/dev/null)" ] && ask "  Send your pendrive tweaks to GitHub too?"; then
        if G push -q origin HEAD:main; then
          say "Sent."; logger -t zone "UPDATE tweaks sent to GitHub"
        else
          say "GitHub has newer changes. Run shilp-update again, then send."
        fi
      fi
    '';
  };
in {
  environment.systemPackages = [ update ];
}
