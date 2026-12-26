# Shilp

Shilp is your PC, written down as a recipe. The files in this repo describe the whole
system; the same recipe always gives the same PC. You are **shilpkaar**, its maker.

## How GitHub helps
- **Every change is checked.** Each commit is built in full on GitHub's computers
  (Actions tab, "Check Shilp builds"). A green tick means it works; a red cross means
  something is broken, and nothing broken ever needs to reach your laptop.
- **Installer made for you.** "Make installer" (Actions tab, "Run workflow") builds a
  pendrive image with the finished Shilp already inside and publishes it under **Releases**.
  Installing needs **no internet**.

## Install onto a pendrive
One pendrive is enough (32 GB or more; USB 3 is faster). It will be erased. Windows and the
laptop's SSD are never touched.

1. On Windows, open this repo's **Releases** and download `shilp-installer.iso`.
2. Flash it onto the pendrive with **Rufus** (choose "DD image" mode if asked).
3. BIOS (F2 at the Dell logo): boot mode **UEFI**, **Secure Boot OFF**. Save.
4. Press **F12** at the Dell logo and start from the pendrive. The installer copies itself
   into memory first (about 2 minutes), so the pendrive is free afterwards.
5. At the text screen type `sudo shilp-install`. Pick the pendrive by its number (it is the
   same one), type `ERASE`, wait 10 to 20 minutes, then choose your password.
6. Type `sudo poweroff`. Start again with **F12** and choose the pendrive: that's Shilp.

With two pendrives it works the same way; just pick the other one in step 5.

## Using Shilp
- **Power on:** no menu, no text. The login screen is the **veil**: drifting motes of light
  in a dark void that now and then gather into a sigil. There is no box and no username:
  just type your password and press Enter. Wrong tries go to the truth log.
- **Lock:** Super+L. **Lid:** closing it sleeps; on waking it is locked, unless Caps Lock was ON.
- **Offline by default:** Wi-Fi is off at every start. Super+N turns it on or off,
  Super+W chooses a network. Nothing syncs time or anything else over the internet by itself.
- **Older versions:** hold Shift (or press Esc) while the laptop starts to get the menu.

## Keys
Super = the Windows key. Press **Super+H** for the list at any time.

| Key | Does |
|---|---|
| Super+Z | Control Panel |
| Super+K | Keys panel |
| Super+H | key list |
| Alt+Space | open an app (an app opened for the first time asks for its zone once) |
| Alt+Enter | terminal |
| Alt+Tab / Alt+F / Alt+Q | next window / fullscreen / close |
| Super+L | lock |
| Super+N / Super+W | Wi-Fi on-off / choose a network |
| Super+T | truth log |
| Super+U | USB devices waiting for your permission |
| Super+S | time, battery, network, RAM |
| Super+R | reload keys and desktop |

No key is locked: change any of them in the Keys panel. If you ever lose the Control
Panel key, type `shilp-panel` in a terminal.

## Control Panel (Super+Z)
A full-screen pause menu over the veil, keyboard only, in five groups like a game's menu:
**SYSTEM** (status, performance, running, services, save slots), **CONTROLS** (quick, zones,
keys, volume, display, alert), **LOOK** (look, loadouts), **YOU** (character, stats, quests,
truth) and **CODEX** (the built-in manual). Q / E switch groups, Tab or a number switches pages,
F finds anything. It runs in the **GREEN zone**, so it shows up in Running apps and the truth
log like any app.
- **STATUS:** the time, battery, memory, pendrive, CPU, heat, brightness and volume as game
  meters, plus Wi-Fi, network, uptime and apps in zones.
- **ZONES:** each app's zone, RAM and CPU limits, internet, camera, sound + microphone,
  USB drives, and the folder it may see. Each is **allowed** or **never**; nothing is asked
  when an app opens. RED always forces everything off.
- **RUNNING:** every app with its zone, what it may do, and RAM used. Enter closes it.
- **KEYS:** press the new keys to change one; it refuses a key that is already used.
- **ALERT:** the red alert's dismiss key and presses, battery and pendrive-full triggers, its
  sound (on/off, volume, hear it), a test.
- **LOOK** (`~/shilp/look.conf`, applies at once, no rebuild): six realm palettes, every colour
  of both faces, the starting face, the veil, the living wallpaper, the lock screen, panel
  effects and sounds, fonts, the focus line, reset. The panel previews it as you change it.
- **TRUTH:** the truth log by kind (apps, internet, files, lock, settings, USB, Wi-Fi,
  services), with search (/), any of the last 30 days (D), and live updates for today.
- **SERVICES:** what runs in the background, yours first (H shows the system's). Start, stop
  or restart any of them after your password; ones Shilp needs are marked. All logged.
- **PERFORMANCE:** CPU mode (password), speed, swap, and every zone app's CPU and memory.
- **SAVE SLOTS:** older versions of Shilp: choose which starts next time, delete old ones
  (never the newest three or one in use), free space. Each asks your password.
- **QUICK:** Wi-Fi, lock, sleep, Shadow/Negative, volume, brightness, restart, shut down, log out.
- **VOLUME:** every output, microphone and app with its volume, mute and the default.
- **DISPLAY:** screen size (asks to keep it, else goes back by itself), a second screen,
  brightness, night light. Kept for next login (`~/shilp/display.conf`).
- **LOADOUTS:** sets of look and sound settings (Full show, Battery saver, Quiet, Focus, yours).
- **CHARACTER, STATS, QUESTS:** you, your week from the truth log, your own quests in steps.
- **CODEX:** how Shilp works, in plain words.
- Changes are made on a copy. **A** asks your password once and makes them real.
- If the panel ever fails to open, a red alert says so and the truth log has the reason.
- Sandbox folders live in `~/.zones` (hidden, but Shilp shows hidden files).

## Truth log (Super+T)
Plain words, kept for at least 30 days: apps opened and closed (with zone and permissions),
every new internet connection, files created, deleted or moved inside sandboxes, settings
and key changes, locking and wrong passwords, USB, admin use, Wi-Fi on and off.

## What has been proven, and what your first boot proves
Tested for real before release: the lock screen (veil, nothing shown while typing, wrong
password refused, right one opens), every zone inside the real sandbox (what each can see,
reach and touch), the password check behind Apply, tiling and focus rules, remembered
workspaces, the launcher, switcher, close question and red alert, Shadow/Negative, the
wallpaper pausing, the Caps Lock reader, the sandbox file watcher and the truth log wording.
GitHub builds the whole system on every change.

Only your laptop can prove: Wi-Fi and its on/off key, sound, sleep on lid close, USB
blocking, the internet-connection log, the silent boot and battery readings. If any of
them misbehaves, tell me what you saw (a phone photo of the screen is perfect).

## Updating Shilp (no new installer needed)
Turn Wi-Fi on, open a terminal (Alt+Enter) and type `shilp-update`. It shows what changed
on GitHub and asks before doing anything. Your app settings, keys, remembered workspaces and
red alert settings are kept. Only changed parts are downloaded; if the rebuild fails, nothing
changes. At the end it offers to send your pendrive tweaks back up to GitHub.
The first time, it asks for a GitHub token (your repo is private); it explains how to make one.

## Changing Shilp
Your recipe is also on the new system, in `~/shilp`. Change it (or change this repo),
then run `shilp-rebuild`. Older versions stay in the boot menu if anything breaks.

## Commands
- `zone [red|offline|yellow|green] <app>`: run an app in a zone
- `shilp-panel`: the Control Panel
- `shilp-rebuild`: apply changes made to `~/shilp`
- `shilp-clean`: delete old system versions to free space
