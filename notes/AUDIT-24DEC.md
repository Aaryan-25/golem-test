# The big bug hunt (24 Dec, 00:36 to 00:50)

20 auditors read all six programs. **Mended (branch `audit`, Golem 42, Needle 25, Lantern 27, Eye 13, Spider 9, Mantle 10):** see `git diff main audit`.
Tried on it: both compilers, the pretend Wi-Fi, a start on a pretend PC, the rooms, 300 attacks. **Not yet: `test/quick.py`, Linux in a room, the Dell.** So not published.

New files that `update` can't bring: the first Golem (BOOTX64.EFI) never changes, so the mends in `golem/start.c` work only in newer Golems.

## Still open, the most important first

1. Mantle, `notebook.c:78`, `room.c:51`: an endless #AC or #DB in a room may hang the whole PC (needs both to leave the room, and be put back in). **Before the first virus.** Also MONITOR/MWAIT, the debug registers between two rooms, a machine check.
(Mantle, points 1 and 2: mended on the branch `night-walls`, 24 Dec, 02:30, and tried on a pretend PC with `mantle attack tries`. Only the machine check couldn't be tried.)
2. Mantle, `bios.c:359`: INT 15h/86h may wait for ever. `disk.c:35`: saves of the disk "linux" don't load after a restart (the clock's speed is in the fingerprint). `chips.c:169`: writing the TSC stops the clock. `room.c:33`: INS/OUTS across a page's edge. `parts.c`: port 60 must give the same byte again. `keep.c:79`: a leak.
3. Needle, `place.c` ~140 and ~145: the same file open twice, the old one wins; a command's change isn't marked as unsaved. `live.c:44`: says "kept" when it wasn't. `editor.c:73`: panels wider than the screen hang it. `files.c`: long paths over 300 letters. `live.c:36`: a slow save counts as frozen.
4. Saving in your own folders isn't safe against a power cut (`mend_files` doesn't look there).
5. Eye: only 58 program bits for 96 extensions, so a rename misses some, and says that all is fine. `code_missing` isn't looked at. No note of a rename that a power cut stopped.
6. Extensions: tree doesn't get its keys (pairs and select take them first), undo and redo never give 160 KB back, search opens the wrong file for "notes 2.txt", sums with big numbers.
7. Update: a power cut between the program and its scripts; `publish.sh` may put an older build over a newer one.
8. Photos: own notes on the screen, `blue list`, `wifi start`; a page with the token under a new one (`open.c:117`).
9. Lantern: long explanations are cut after two lines (`start.c:39`), LOG may lose its newest lines.
10. Compiler: `(u64 *)4096 + 1 + 1`, constant pointers minus each other, an array plus a constant above 2 MB, numbers that begin with 0. 1500 random programs: no other difference from gcc.
11. `wf_safe` (`wifi.c:321`) turns off the alarm of the auto look.

## Mended in the second round (branch `night-mend`, 24 Dec, 01:35 to 02:30)

Numbers as above. **Tried:** both compilers (all six programs and all 32 extensions), `test/compiler.py`, 750 random programs against gcc, `test/mend.py` (new, about four minutes: a pretend PC with the power cuts, the text open twice, the folder list's keys, narrow screens).
**Not tried:** the Dell; a photo that really goes to GitHub; Wi-Fi and Bluetooth with the new `token_shown`; `settings.txt` that can't be read; a pendrive so slow that a save takes over ten seconds.

- **3 Needle.** A text that is open can't be opened a second time (`open_already`). What a command changes under Extensions, r, counts as not saved. When an extension freezes, it says what is true about your text: kept, saved before, or not kept.
  A save that is still writing isn't frozen: each written piece counts up in the ears (`EAR_WROTE`), five minutes at most. Panels never take the last 12 letters of a row. Names over 280 letters are refused, with a word about it. `settings.txt` that is there but can't be read isn't written over.
  Found on the way: "check all" with a text open took that text's name away, so it couldn't be saved any more.
- **4 Saving.** If NAME is gone, and NAME.was and NAME.new are both there, the file comes back: when it's read, or its folder is looked at (`mend_one`, `mend_own` in `golem/files.c`). Only a file with such a name of its own is never touched.
- **5 Eye.** 384 bits for extensions (there are 96 now, 58 fitted). Scripts that couldn't be read stop a rename. While the scripts are written there's a note, `eye\renaming.txt`; after a power cut Eye tells it once. Extensions still aren't built before a rename; the page says so.
  How full it is: 225 of 320 scripts, 5695 of 8000 names, **19891 of 24000 strings**.
- **6 Extensions.** `hold_keys(1)`: the folder list gets the keys first. `touches: end`: an extension hears that it goes, and gives its memory back (undo, redo, select, search, compare, tree and five more). Search knows how long the file's name is. Sums: exact up to a hundred million million, above that "too big".
  Compare with `ahead` 1000 finds its way over 900 new lines in a hundredth of a second (on the building computer).
- **7 Update.** A note `halfway` in a program's folder until its last script is there; after a power cut the start does the rest. (Only from this Golem on: the update that brings it in is still done by the old one.) `publish.sh` writes into `ready` which commit it was made from, and refuses if that one isn't in this main.
- **8 Photos.** No photo while your own text (`show FILE`), a network's name, or a whole address is on the screen, nor while a command runs over a page that had the token. The report says that there's no photo, and why.
  **Still open:** what an extension shows on Needle's command screen (`search WORDS`, `todo`): Needle can't tell Golem yet.
- **9 Lantern.** Explanations take the lines there are, down to the next word; if that isn't enough, the whole of it stands at the bottom. LOG drops its oldest lines, not its newest. Settings: the values begin right behind the names on a narrow screen, and a value that is cut stands below too.
- **10 Compiler.** All four. A number that begins with 0 is refused with a word about it. Two places minus each other can be below 0, as in ordinary C.
- **11 The alarm.** `alarm_under` in `golem/tools.c`: while auto looks or puts something in, "off" means back to auto's own alarm. So it holds for Wi-Fi, Bluetooth, the keyboard, and what comes later.
- **Tests:** `test/drivers/touch.py` and `blue_mock.py` fit today's scripts again (cleaned lines and `token_shown` had stopped them). In `test/quick.py` the words for ROOMS are out of date here ("in a room of its own"); the branch `night-mantle` has mended that line.
- **Opened up, the program the same to the last byte (`same.sh`):** all of `eye/`, `carapace/auto.c`, `golem/start.c`, `golem/screen.c`; words beside the logic in `eye/code.c`. Not yet: `golem/open.c`, `commands.c`, `play.c` (other branches change them now), `lantern/`, and some of `drivers/`.
- Seen, not touched: at 1280 dots the list beside FILES covers half of Lantern's eye.
