# Shilp design: decisions and plan

The approved design. Every change to Shilp should follow it. Full UI answers are in the
"Shilp UI choices and plan" doc.

## Principles
- **Truthful:** the system does only what shilpkaar says, shows what it did (truth log), and does nothing in the background.
- **Default = deny:** apps get nothing unless their zone and settings allow it.
- **Keyboard first, no bars, no desktop popups** (the only exception: close confirmation, and the full-screen red alert).
- **Everything tweakable** from the Control Panel, which runs in the GREEN zone and asks for the password once when applying changes.
- **Light:** Celeron N3350, 4 GB RAM.
- **Never write code before the need is clear.** Ask first.

## Decisions
| Topic | Decision |
|---|---|
| Permissions | Each app's settings decide (allowed / never). No questions at launch. Apps with no settings ask their zone once. |
| Locked keys | None. `shilp-panel` in the terminal always opens the Control Panel. |
| Network | Wi-Fi off at startup until turned on. No time sync over the internet. |
| Boot | Silent and instant. Holding Shift shows the menu of older versions. |
| Login = lock screen | One idle screen: wallpaper, no username, no visible box; type the password. Wrong tries go to the truth log. |
| Lid | Closing sleeps. On wake: Caps Lock ON = no lock, OFF = lock. |
| Windows | Tiling (bspwm underneath, our own pieces on top). Gap 0, no titles, no borders except a 1 px line on the focused window. Focus by keys only; new windows don't take focus. Positions and workspaces remembered per app. Layout presets on keys. Second copies allowed (tiled). Close asks for confirmation in a popup. |
| Launcher | Bottom left. Typo-tolerant search, runs commands and calculations, finds files. |
| Window switcher | List of names, like switching characters in a game. |
| Notifications | None. Only a full-screen red alert, dismissed by pressing a key several times; triggers, press count and sound set later in the GUI. All go to the truth log. |
| Truth log | Plain words, kept 30 days: launches, permissions, USB, admin use, key changes, every network connection, file changes in sandboxes. |
| Sandbox folders | All inside one hidden `~/.zones` folder. Hidden files are always shown. |
| Clipboard | Isolation between zones solved later with the clipboard manager. |
| Terminal | A light terminal now; Cool Retro Term later. |
| Look, input, power | Basic defaults now; all editable later in the Control Panel. |

## Look
The goal: the most game-like system possible. Shilpkaar's own answers come first; for
anything he left open, the mood is a dark fantasy realm (from a novel he likes), and the
effects follow the particle style of gather.be-of-dao.com. Only the mood and the kind of
effect are borrowed: no names, text, symbols or images from either.

- **Colours:** a near-black void (#050506) with pale, cold light. Set in `settings.nix` (theme).
- **The veil:** motes of light drifting at different depths; they gather into a sigil
  (an outer ring, an eclipsed crescent, seven spokes), hold it while faint tracker lines
  join them, then melt back into mist. A thin scan line sometimes sweeps down. Shown on
  the login/lock screen; later also the living wallpaper. Light: plain Xlib, no GPU.
- **Voice:** short, quiet, uppercase labels (SHILP / CONTROL PANEL, OPEN, STATUS).

## Plan
1. **Phase A (v0.4, done):** permissions by settings, no locked keys, Wi-Fi off, no time sync, silent boot, login = lock screen, lid + Caps rule, truth log upgrade.
2. **Phase B (v0.5, done):** tiling windows, layout presets, launcher, window switcher, one Control Panel, red alert, close confirmation.
3. **v0.6 (done):** Shadow / Negative faces, living wallpaper that pauses when covered, lock screen falls back to a plain dark lock if the veil fails, Caps Lock read directly from X, OFFLINE zone always without internet.

4. **v0.7 (done):** `shilp-update` (bring changes from GitHub without a new installer, keep pendrive tweaks, send them back; asks first), power menu (Super+Escape), volume and brightness keys, red alert triggers in the Control Panel.
5. **v0.8 (in progress, branch `graphical-panel`):** the graphical Control Panel: a full-screen
   pause menu over the veil, keyboard only, with ZONES, RUNNING, KEYS (new keys are set by
   pressing them), ALERT (with the alarm sound), LOOK, STATUS (a game HUD), TRUTH (filters,
   search, days, live) and SERVICES (start/stop after your password, system ones hidden
   until asked; a tiny root helper does system ones) pages. Same rules and files as the text panels
   (`/etc/shilp/lib`). Game effects: pages dissolve into motes that gather into the next
   page, a sigil behind each page, zone icons, soft sounds (each can be turned off).
   **The look lives in `look.conf`** and is read while running by the veil, wallpaper, lock
   screen, menus, terminal, focus line and panel, so it changes without a rebuild; six realm
   palettes. The old text panels are removed; if the panel fails to open, a red alert says so.
   Then the game menu: five groups (SYSTEM, CONTROLS, LOOK, YOU, CODEX), F finds anything,
   QUICK, VOLUME, DISPLAY, PERFORMANCE, SAVE SLOTS, LOADOUTS, CHARACTER, STATS, QUESTS, CODEX.
   The panel's sandbox can't reach the system bus, so `shilp-outside` (a fixed list: Wi-Fi,
   power, the system's services) runs outside it through your own service manager.

## Planned (not built yet)
- **Idle scene:** leave the Control Panel untouched and the page fades while the sigil (and
  later the AI's shade and elements) takes over, like a game's title screen; maybe also on
  the lock screen. Waits until the AI exists.
- **Phase C:** the round menu that blooms from the bottom-left corner while Super is held; a theme GUI.
- **UI ideas** (the "system for a shadow god" doc): focus shown by light and shadow, windows that gather and melt, the Gate lock screen from shilpkaar's wallpaper, the mace, the shade (the AI's body), rituals, the Spell voice, the true side (Negative revealing everything), ancestors (older versions), fog of the unexplored, earned techniques.
- **Lock screen extras** from the UI answers: unlock by an invisible mechanism or the AI, live space footage, welcome message, transitions, boot animation.
- **Clipboard manager** with real separation between zones (needs nested displays).
- **Disk encryption** (one password at boot), **install to the SSD** and wipe Windows.
- **The BLUE zone** for shilpkaar's own offline AI.
- **Apps:** text editor, file manager, network privacy switch (VPN or Tor), connection watcher, browser with ad and popup blocking, Cool Retro Term.
- **The Fetcher** (`shilp-fetch <link>`): downloads inside YELLOW so the file never touches real folders, finds out what the file really is from its contents (not its name), and opens it with a matching app in a safe zone: documents and media in OFFLINE, anything unknown or runnable in RED. Asks before keeping the file elsewhere; every step goes to the truth log.
- **Red alert sound.**
