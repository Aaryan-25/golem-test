# 18. Eye

`eye/code/` reads all scripts, twice (`names.c`, then `strings.c`), and makes a table of every name and who uses it. The page STRINGS shows the note above a piece as its explanation, so every note you write can be read on the laptop. Every list in `code/room.c` grows by itself (`list_fit` in `golem/tools.c`), so there's no size to raise any more. Divide the room in another way, and `ROOM_MARK` needs a new number. After `grow` a list may lie somewhere else: never keep a pointer into it.
**Being there is enough:** `code/scripts.c` reads every `.c` file on the pendrive, except in folders where nothing living lies (`not_here`). Which program it belongs to comes from the lists (`golem.c` ..., and `danger.c`) and from the line `// scripts:` at the top of a script. One that nothing leads to "belongs to nothing".
**Never silent:** whatever can't be read or doesn't fit raises `code_missing`. Then STRINGS and the file manager say that something may be missing, and no name can be changed.
`known/heard.c` reads what the ears wrote down. `known/owners.c` decides whose a file is. `eye/rename/` gives a name another one everywhere: it first builds every program with the new name, keeps the old scripts, and only then writes. If two programs each have a piece of that name, and one script uses both, both change (`rename_group`). The guides change along, `guides\from` remembers which ones they were made from, and a report tells GitHub (`rename/guides.c`). **For KEEPER:** a report that ends in `_name.txt` says "old:" and "new:". Take the new name over into the repo, or the next update brings the old one back.
**The guard:** `python3 test/eye.py` runs Eye's own code on Linux, and compares its strings with those of clang and of Golem's own compiler (`test/eye/ours.py`): all three must see the same. `publish.sh` refuses without its OK. A mended fault gets a line in it.

**Why Eye reads the code itself,** and doesn't let the compiler make the map: reading everything takes the Dell about a second, building everything takes longer, and after an update nothing was built there at all. The comparison above gives the same safety for nothing.
**Eye stays open.** After some time without a key, `golem_look` (`eye/start.c`) calls Golem at its beginning (`eye_asks`, `golem/open/others.c`), as Lantern does. The firmware's timer interrupts Golem, and `busy_draw` draws one picture. While that runs, `page_silent` is 1: Golem may not write on the screen, and may not ask anything, because nobody would see it. Only tasks whose every command is in the row of `task_calm` run then (`carapace/updates/auto.c`): put a command into it only if it never needs a key or the screen.
**News while it's open:** `live_news` (`eye/pages/live.c`) sees that the ears have more than before, reads them, and finds the flying lights again by their words, because the numbers of the entries change.
**The time limit:** Golem's timer (`golem/keeps/beat.c`) calls `ears_tidy` every second. A wiped entry keeps its number and says only whether a file or a script was changed, because `ears_changed` needs that. `heard_forget` does the same in Eye's list, `diary_forget` in the files.
**Timers:** they interrupt anybody at any moment. Whoever changes the ears calls `ears_hold` first and `ears_free` afterwards; whoever reads an entry takes a copy with `ear_take`. A timer may never read or write a file.
**Borrowed code:** a new outside file gets a row in `eye/known/borrowed.c`. The guard refuses to publish without it.
**The ears** (`golem/ears.c`) are one piece of memory that all programs find. Each writes down when, who, what and with whom. Never what is inside a file, never a token. Drivers speak with `ear_part`, rooms with `heard_room`, `heard_place` and `heard_question` (`mantle/keeping/heard.c`; its first lines say what stands against a room that wants to hide). `NET=7 LONG=400 bash test/rooms/run.sh 520 mantle/linux/linux.bin` tries exactly that.
## Script by script

How each one works, what it uses and who uses it, stands in the map: `../map/`.

| Script | What breaks if you change it | How to try it |
|---|---|---|
| `eye/code/room.c` | The big room that stays while Eye is closed. Another order without a new `ROOM_MARK`, and it reads nonsense. `ears_forget` (`golem/ears.c`) gives its lists back, so they have to stay at `ROOM_FIRST` | Eye, close it, a new Eye over it |
| `eye/code/words.c, scripts.c, names.c, strings.c, ask.c` | Needle has them too: "what hangs on this file" | STRINGS: a function you know. `code_missing` must be 0 |
| `eye/known/heard.c` | LIVE and the last hour | `eye` after some commands |
| `eye/known/owners.c` | Whose a file is. A file of nobody's stands in a list of its own | FILES |
| `eye/known/borrowed.c` | The list of outside pieces. A row with a column too few, and the page shows the wrong things | `test/eye.py` |
| `eye/pages/borrowed.c` | Its page | Tab to BORROWED, down through all |
| `eye/pages/top.c, ring.c, live.c` | The page LIVE (F1) | Tab through all pages, r plays it again |
| `eye/pages/strings.c, files.c, health.c` | Those pages | up, down, Enter, both buttons (left: `spot_tell`; Esc in the guide has to bring back the same page) |
| `eye/look/heads.c, gaze.c, point.c` | The big words, the eye, the pointer. Spider doesn't have them | Each page, and Eye left alone: it falls asleep |
| `eye/draw.c, letters.c` | Spider, and the extension `bigspider` too. Don't move or cut them | `eye`, `spider`, `bigspider` in a text |
| `eye/rename/find.c, guides.c, do.c, page.c` | It writes into all scripts (F2). It must try first, and keep the old ones | `test/eye.py`; Ctrl+R on a small function; then `build` all six |
| `eye/start.c` | Keys, and closing for Golem's look | Leave it open for a minute |
