# 4. From switching on to Lantern

1. The firmware starts `EFI\BOOT\BOOTX64.EFI`. That's the first Golem. No update ever changes it.
2. It writes the note `golem\trying`, sets the PC's alarm clock to a minute, and hands over to `golem\newest.efi`.
3. The newest one takes the note away as soon as its screen works and its scripts are whole. If the note is still there at the next start, that Golem never got so far: the note is renamed `failed`, and `before.efi` starts.
   Nothing is written meanwhile, and no cursor blinks (his words, 27 December 2026). But the first Golem is never changed by an update: a disk or a pendrive from before Golem 78 still shows its line for a second. On a pendrive, `install pendrive` once more makes it new.
4. `golem/start.c` then wakes everything in order: screen, files, ears, the faster mode, brightness, touchpad.
5. `golem/open/round.c` opens Lantern. From there on, `round_()` runs again and again: look what the open program wants, do it, open the next one.

A new Needle, Lantern, Eye, Spider or Mantle has the same net: `trying`, `failed`, `before.efi`, and `broken` if both fail.
A program that runs is watched by the alarm clock too: if nobody sets it again, the PC restarts.

**Between two starts:** `mend_scripts` (`golem/start.c`) puts files right whose saving was cut off by a power cut, also in subfolders with scripts. `finish_updates` puts the missing scripts of a cut-off update there. `old_away` (`carapace/updates/old.c`) runs once for each new Golem, and only if it's the newest: scripts that no program has any more go into `bin\old-scripts`; the ones he changed go into `mine`, and Lantern's first page says so.

## Script by script

How each one works, what it uses and who uses it, stands in the map: `../map/`.

| Script | What breaks if you change it | How to try it |
|---|---|---|
| `golem/start.c` | Everything: if this one stops, the laptop doesn't start. The net is `golem\trying` and the first Golem | An image on a pretend PC: start, restart, a key at the start (1, 2, 3). `test/carapace.py` has a Golem that freezes |
| `golem/open/round.c` | The big round. If `round_` doesn't know a wish, the program closes and nothing opens | Open each program, leave it with Esc, and run a task with `play` |
| `golem/tools.c` | Every program and every extension. Its functions are called everywhere | `test/compiler.py`, `test/every.py`. All six programs and all extensions must be built again |
| `golem/play.c` | Tasks that press keys, so every test on the Dell | `play` in a task on a pretend PC (`test/github.py`) |
| `golem/speed.c` | A wrong number for the processor stops the PC at once. That's why there's `golem\speed-trying` | Only on the Dell: `speed`, then `measure` |
| `golem/keeps/wishes.c` | A setting that Golem has to know but doesn't read | Change the row in SETTINGS, leave, come back, restart: is it still so, and does it do something? |
| `golem/screen.c` | Every letter on the screen in all programs and extensions, and the empty lines at the bottom (C7) | `test/screen.py`; `list mantle` five times, a long line |
| `golem/ears.c` | Eye, and Lantern's lights. It must never write down what is inside a file, or a token (G1) | `eye` after some commands; `eye\record.txt` |
| `golem/commands/run.c` | Every command, also those in tasks. `record` isn't 0 there: whatever could do harm must refuse | `test/every.py` |
| `golem/commands/help.c` | The list he reads. `guides.py --look` compares its commands with the user's guide | `help`, in Lantern's box and on the typing screen |
| `golem/commands/look.c` | `list`, `info`, `restart`, `off`. `stop` must save the diary and say goodbye to our drivers first | each once |
| `golem/keeps/beat.c` | Once a second: what is too old is wiped. It's a timer, so nothing in it may take long or touch a file | "Keep it for" 20 seconds, open `eye`, wait |
| `golem/keeps/diary.c` | Eye's memory of yesterday (`eye\record.txt`), and Lantern's web | `eye` after a restart: are the old lines there? |
