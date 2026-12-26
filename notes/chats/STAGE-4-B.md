# STAGE-4-B

Only the second chat of stage 4 writes in this file. It works on the branch `stage-4-b`, made from `stage-4` (commit `b07e660`). It never publishes, and sends no task to the Dell: the first chat does that.

READY: stage-4-b, 594b052

**The code of it is joined and out already (Golem 70, Lantern 55, Needle 41, Eye 22). New since then: only the user guide and `builder/guides.py`. No program changes, so no version number either.**

## What is in it (points 8 and 1 of STAGE-4.md)

- **S2** (`carapace/health.c`): HEALTH shows all nine parts from the beginning: waiting, testing, then what was found. Memory and the whole disk count along. In a task it writes as before.
- **U8** (`lantern/rooms.c`, `desk.c`, `start.c`): GO ON, SAVE and THROW AWAY only while a room waits, SAVES and LAST SAVE only if there is a save. When Lantern comes back it finds the word he was on by what it does (`word_again`), because the menu can be longer or shorter then.
- **U9** (`help` in `golem/commands.c`): one command on each line, in groups, short enough for the place beside the text box. On the typing screen it stops at each screen.
- **T3**: `photo`, `task`, `clear`, `health history`, `sleep look`, `sleep again`, `keys` and `keys again` leave Lantern open. `task` first only looks. If one waits, Golem says "task: one waits", Lantern closes, and the same command asks and runs it. `sleep` itself, and `keys on, off, try, keep`, still close Lantern, on purpose. `clear` is new in the box: a report without a photo tells him to type it.
- **N3**, only the page WI-FI (`lantern/air.c`): left goes back, as in the menu. Delete forgets a network, after a y.
- **Step 1** (`eye/room.c`, `rename.c`): 800 scripts, 16000 names, 60000 strings, 5 MB of code. The room is 10.5 MB now (8 before), with a new mark. Needle has these scripts too.


- **Step 4, the user guide** (`guides/user/`, 19 chapters, one file each; `guides/USER.md` leads to them): every command, setting, extension, key and page, with steps, examples, and what to do when it goes wrong. `builder/guides.py --look` now also refuses if a row of SETTINGS, or a key or setting of an extension, isn't in it. So whoever adds one writes it into its chapter in the same update.

`stage-4` up to `df475be` (the files, Needle's menu, build golem) is merged in, and the chapters describe that.

## Tried on a pretend PC (as wide as the Dell)

HEALTH from Lantern and from the typing screen; ROOMS with and without a save; `help` beside the box and on the typing screen; `task` with one that waits and with none; `photo`, `clear`, `health history`, `sleep look`; Eye's STRINGS and FILES with the new limits. `guides.py --look` says OK.
**Not tried:** GO ON, SAVE and THROW AWAY with a room that waits (rooms can't start here); Delete on the page WI-FI (no Wi-Fi chip here); how long HEALTH's parts take on the Dell.

## Asked of the first chat

1. (`drivers/glass.c` is mended in `stage-4` already. All six programs build with Golem's own compiler on this branch too.)
2. `needle_help` (`needle/commands.c`) still puts its three old lines in two columns above the new help. Everything in them stands in Golem's help now, except `info` and `settings`: they can go.
3. `test/quick.py`: not run again after the merge. `test/screen.py` stops at `info`, which opens Needle's page.
4. A new Lantern on an older Golem (only if he puts the restart off with a key) would run a waiting `task` with Lantern open. Nothing new asks for that; it's only good to know.

5. **No key is free in Needle.** The extensions use every F key and every Ctrl letter that works, so the 13 or so things without a key can't get one unless he takes one away first. Chapter 7 says how. Nothing was changed.
6. `select`: copying the last line of a text without a mark, and pasting, puts both into one line, because that line has no end. Chapter 8 says: press Enter first.

## Where it stands

Everything that was asked of this chat is done. Still his to see on the Dell: all of it.
