# MANTLE, 26 December 2026 (branch `four-words`, begun from `eye-join`)

His yes: 26 Dec, 16:54, for what stands under MANTLE in `plan-26dec/START-HERE.md`, and for J5 and J7.

## What was built
- **Four words** (the menu is still called ROOMS): GO ON, SAVES, SHARED ROOM, NEW ROOM. GO ON and SAVES are only there if there's something behind them (the rule before stays: a word that can do nothing isn't there). THROW AWAY, PERMISSIONS and DELETE stand inside a room. The permissions are on two pages (PERMISSIONS, MORE), or the words would run into each other. Eight rooms at most (before: six).
- **A room is a save.** Its last moment is written each time Lantern comes over it: `NAME.last`, `NAME.pages1/2`. Only pages that are others than the last time are written. The old one only goes when the new one is whole. A key stops it; the next time it goes on from there. GO ON finds it after the PC was off.
- **WINXP comes through whole:** nothing is moved or changed. Its text, `2:\mantle\disks\winxp.img` and DISK STAYS are used as they are. If its CD `xp.iso` is deleted one day, its last moment still loads: the drive is empty then.
- **Older saves of a disk that stays load again:** what stood on the disk before is kept for them (`mantle/drives/was.c`), as long as a save needs it. Saves from before this version have nothing kept for the changes made until now: they still don't load if the disk has changed since.
- **Another room waits:** Lantern asks, SAVE IT or THROW IT AWAY.
- **NEW ROOM:** BROWSER, LINUX, GOLEM, his disks and CDs; then the permissions with START on top. A room from a CD gets an empty disk of its own (size: DISK), made at its first start.
- **SHARED ROOM:** a file from `mantle\shared`, or `mantle room give FILE`, on a pretend CD that is put in while the room waits. SHARING is one yes or no, off at first. It also gives the room the one shared folder (`shared.img`, 16 MB, made by itself).
- **The picture over the whole screen,** down to the empty lines. TRUE SHAPE in a room's settings keeps the shape.
- **The pendrive is pulled out:** see "Asked of the others".
- No virus room beside the others. Older texts with `virus room yes` stay locked. The lock stays.
- Mended on the way: a Golem in a room only had the scripts lying right in the program folders, none of the subfolders (since the tree of 25 Dec). F9 went back to the newest save of ANY room; now only of this one.

## Seen, all on the building computer
- `test/disks/desk.sh`: DESK 1. The power cut at every write of a last moment, and while the disk is written; older saves after five changes; 400 lists written by hand.
- `ATTACK=1 WHAT=11 test/rooms/run.sh`: rooms by their names, all lines ok. `WHAT=2`, `3`, `5`, `ATTACK=5`, HOLD, NET=3, DISKS=stays, the small Linux: OK. `WHAT=9` (attack all): one NO, "the usual questions", the same as on `eye-join` before this work.
- Ubuntu's Linux in a room of 256 MB: the first moment wrote 113 MB, the next one 1 MB. After "the PC was off" its memory was the same to the last byte. It read a file from its CD with the right fingerprint, saw the CD change, and saw the empty drive.
- `test/rooms/danger.sh`: OK: danger; after `off`, 0 marks left in free memory. The test's pretend person waits longer now: a key typed while the last moment is written stops it and is swallowed.
- The menus on a pretend PC, as pictures. Golem's own compiler builds mantle, lantern and danger.

## Not seen
- **The Dell: nothing of it.** Above all: how long saving takes there. A guess only: its disk wrote 23 MB a second in the last health test, so the first moment of a big room (170 to 250 MB) about ten seconds, later ones one or two.
- Windows XP with any of this: whether it notices the changed CD by itself, and how its picture looks stretched (800 by 600 becomes 1366 by about 690: wider than it should be).
- GOLEM in a room started by its new way (`mantle golem go`), with its own firmware. Its disk was checked: 401 files, all the same.
- A real pendrive pulled out.

## Asked of the others
- **LANTERN:** the word MANTLE OF LIES leads to `>ROOMS`. The question before `@drop` says "Delete what this room may do?"; now it's "Delete this room, and its last moment? Its disk stays." (`lantern/start/words.c`). SETTINGS, tab ROOMS: `room_of` (`sets/change.c`) reads one digit only; with two, `sets/more.c` could also show 10 (sharing), 11 (true shape) and 12 (a new disk's size), `right_word` has their names. In `box/how.c` and `box/pool.c`: `mantle room go`, `keep`, `throw NAME`, `give FILE`.
- **PENDRIVE:** when the pendrive is gone, write a 1 to the desk at 5568 (`DESK_HURRY`), from the timer: Golem itself doesn't run while a room does. Mantle comes back within a thirtieth of a second plus the saving, with 2 = saved or 3 = it couldn't be, and then you switch off. If a room only waits, its moment is mostly there already; `mantle room keep` makes sure. Please add 5568 to the list at the top of `golem/open/program.c`. Saves and disks lie where `2:` leads; if that becomes the PC's own disk, `two_find` (`golem/files.c`) is all that has to know it. `golem/commands/help.c`: a line for `mantle room go`.
- **KEEPER:** new numbers for Lantern, Mantle and danger mode (left as they are). `<hold>` in a task now saves the room, and the first time that takes a while in a big one: wait longer behind it. Two tasks lie in golem-reports, `golem6/waiting/`.


READY: four-words, 2a2a6de
