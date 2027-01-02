# Golem 6

His own system, as a small tree of raw scripts, with nothing underneath but the PC's firmware. **Start reading at `golem.c`** (the system)
and `needle.c` (the program where you type): they say which scripts there are, and in which order.

| Folder | What | Part of Mask |
|---|---|---|
| `golem/` | makes the PC work: screen, keys, files, internet, the sealed connection, start-up and fallback, opening Needle | Simple Trick |
| `carapace/` | goes out to GitHub: `task`, `report`, `update`, `auto`, `check`, photos of the screen | Simple Trick |
| `needle/` | a program of its own: where you type, a bare notepad, the compiler (`build`), the file manager, and one place for menu, extensions, settings and info. `needle/own/`: the extensions that come along (save, undo, find, numbers) | Where is my eye |
| `eye/` | a program of its own: what is attached to what in the code, who talks to whom, whose file is it, and the health of the PC | Where is my eye |
| `drivers/` | our own drivers, for parts the firmware does nothing with | Simple Trick |
| `lantern/` | a program of its own: the menu made of sand (`lantern.c` lists its scripts) | |
| `spider/` | a program of its own: a spider made of letters, that hunts the pointer (`spider.c` lists its scripts, and says whose spider it was) | |
| `mantle/` | a program of its own: rooms, which are whole pretend PCs, and later saves: our own QEMU (`mantle.c` lists its scripts, `notes/MANTLE.md` is the plan) | Mantle of Lies |
| `builder/` | makes the update file and the pendrive image on GitHub's computers | |
| `test/` | tries Golem on a pretend PC | |
| `guides/` | **`USER.md` and its chapters in `user/`: how to use it. `DEVELOPER.md`: how it's made, and how to change it. `map/`: every script and every piece** | |
| `notes/` | **`DECISIONS.md`: where we are and what comes next** | |
| `old/` | every earlier Golem, Mask, Lantern and Needle, unchanged, for copying from | |

Runs on the real Dell since 23 Dec 2026. New versions arrive by themselves.
