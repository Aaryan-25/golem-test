# 3. Where everything is

**In the repo:** the lists (`golem.c`, `needle.c`, `lantern.c`, `eye.c`, `spider.c`, `mantle.c`, `danger.c`), one folder for each program, and three that belong to all.

| Folder | What | Its subfolders |
|---|---|---|
| `golem/` | makes the PC work | `code` scripts and programs, `keeps` settings and diary, `online` internet, `seal` the sealed connection, `filing` commands for files, `commands`, `open` opening the other programs |
| `carapace/` | goes out, looks after itself | `github`, `updates`, `health`, `disk` |
| `drivers/` | our own drivers | `board`, `tongue`, `power`, `screen`, `touch`, `pointer`, `keys`, `sound`, `blue`, `usb`, `wifi` |
| `needle/` | typing, writing, building | `editor`, `files`, `guide` the guide on the screen, `menu`, `compiler`, `extensions`, `own` (the ones that come along) |
| `lantern/` | the menu of sand | `start`, `menu`, `box`, `sets`, `pages`, `look`, `eye`, `avatar` (Matsya) |
| `eye/` | who talks to whom | `code`, `known`, `pages`, `look`, `rename` |
| `spider/` | the spider | none |
| `mantle/` | rooms | `walls`, `chips`, `drives`, `view`, `web`, `bios`, `making`, `keeping`, `trials` |
| `builder/` | makes the programs and the image; tidies; makes the map | `keeper` publishing |
| `test/` | tries everything on a pretend PC | `rooms`, `drivers`, `disks`, `part` |
| `guides/` | the user's guide, this one, and the map | `user`, `developer`, `map` |
| `notes/` | decisions, rules, what each chat is doing | `chats` |
| `old/` | every earlier Golem, for copying from | |

`notes/TREE.md` says where each script went on 25 December 2026, when they were sorted.

**One job for each script,** mostly 100 to 250 lines. When one grows beyond that, cut it: code only moves, in its own order, and the new `#include` line stands right behind the old one. Then all programs stay the same to the last byte (`builder/keeper/same.sh FOLDER`, before and after).

**A list is a program.** `golem.c` names its scripts with `#include`, in order. A script only uses what is above it. Where it can't, a line says "further down", and names the script.
`builder/pack.py` (and `golem/code/scripts.c` on the laptop) puts all scripts of a list into one text, with a line `//#script NAME` before each. That text is compiled, and it also travels inside the program. So each program carries its own source.

**What stays where it is.** Extensions are built with scripts of ours, by name: `golem/tools.c`, `play.c`, `screen.c`, `ears.c`, `files.c`, `needle/extend.c`; and `bigspider` with `eye/letters.c`, `eye/draw.c` and all of `spider/`. His own extensions on the laptop do the same. Move or cut one of these, and they can't be built any more. So they lie directly in the program's folder.

**Whose is a script?** The first folder says it (`not_its_own`, `golem/code/programs.c`). Needle has some of Golem's scripts, but an update of Needle doesn't write them: Golem's update does. So a script in `golem/` that isn't in `golem.c` never reaches the laptop. What several programs need, and Golem doesn't, belongs in `drivers/` or `carapace/`, which every program brings along. `guides.py --look` refuses such a gap.

**Folders with his things.** On the laptop `mantle\disks`, `saves`, `rooms`, `net`, `shared` and `reports` hold what he made. Never give a folder for scripts one of these names.

**Scripts that several programs have:** the map says it for each one, in the line "In:". Change one, and every program that has it needs a new version number.

**One program** is `[what the PC runs][the scripts][32 bytes]`. The 32 bytes are the mark GOLEMEND, both sizes, and a fingerprint of everything before. `whole()` in `golem/code/programs.c` checks them.
