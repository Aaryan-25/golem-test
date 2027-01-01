# 20. Mantle: rooms

The plan and the state of each step stand in `notes/MANTLE.md`. In short:

- `chips/orders.c`, `keeping/notebook.c`: the processor's orders for rooms (Intel VT-x), and its notebook about the room.
- `walls/memory.c`: the wall (EPT). The room sees only pages that are its own.
- `making/room.c` and `run.c`: let it run, see why it stopped, answer, go on.
- The pretend parts hang in `chips/plugs.c`: `drives/ide.c` disk and CD, `view/card.c` graphics, `web/net.c` and `e1000.c` network, `chips/apic.c` and `chips.c` interrupts and clocks, `mouse.c`, `clock.c`, `speaker.c`. Each has: has it this door, read, write, and a beat.
- `bios/` makes Golem the room's BIOS, `making/uefi.c` gives it a UEFI instead.
- `web/log.c`, `outer.c`, `lines.c`, `names.c`, `loose.c` and `door.c` together are the door, which is the only way to the internet. It's a whole end of its own on both sides, writes everything down, and refuses addresses at home.
- `walls/may.c`, `rights.c`: what a room may do. A line that isn't understood means no.
- `chips/power.c` also writes the tables (ACPI) that tell a system what's in this PC. `tables_quiet` takes out what a room's settings hide: the newer interrupt chip, and the processor with its power saving. The parts stay there, only nobody speaks of them. Windows XP needs both (`notes/XP.md`); Linux and Windows 10 want to read them.
- **After every change in `mantle/`:** `test/rooms/run.sh`, and `mantle attack` on the Dell. Not one line may say NO.

**A room is a save** (26 December 2026). Its text in `mantle\rooms`, its disk and its last moment belong together. The last moment is written each time Lantern comes over the room:
- `keeping/last.c` keeps a fingerprint of each page that is on the disk, and writes only the pages that are others now. A page never goes over its old place, so the old moment stays whole until the new list has its name (`swap.c`).
- `keeping/source.c` makes both kinds of saves look the same for `load.c`.
- `making/go.c` goes into a room by its name: on where it was, or from its disk.
- What Lantern reads of it: `lantern/menu/rooms.c` has the same numbers for the room's note (40, 944), for its settings (460000 hex) and for the first page of the list (64: the date).

**A disk that stays, and older saves.** A save has only what was different from its disk. So before the disk changes, `drives/was.c` keeps what stood there, if a save needs it. Loading puts those pieces back for the room, newest first, and then the save's own.

**A file for a room** goes in on a pretend CD (`drives/given.c`), because every system knows that a CD can be changed at any moment. A room with sharing has a CD drive from its start on, even an empty one (`I_THERE`).

**The pendrive is pulled out:** Golem writes a 1 to the desk at 5568. The room stands still at once, and Mantle answers with a 2 before it begins to save (`hurry_heard`): without an answer Golem switches off after 5 seconds, with it after 10 minutes. If a room only waits, Golem opens Mantle with the word `pulled`. `<hold>` in a task now saves too, and in a big room that takes a while the first time.

**The picture** is stretched over the whole screen (`view/stretch.c`), down to the empty lines.
**Letters** too: `view/page.c` paints them, dot by dot, with the firmware's own shapes, which it reads back from the screen once (`page_learn`). `whole_draw` decides which of the two it is. Only without a screen for pictures does the firmware write them, in a box of 80 by 25 in the middle (`screen_draw`).

**The rule for every number that comes from a room, from a save or from a disk file: it's a lie until it's checked.** Read it once into a variable, check that, and use the variable. Never read it a second time: the room could have changed it meanwhile.

## Script by script

How each one works, what it uses and who uses it, stands in the map: `../map/`.

| Script | What breaks if you change it | How to try it |
|---|---|---|
| `mantle/walls/memory.c` | THE wall. One wrong line, and a room sees Golem | `mantle attack`, `mantle attack all`; `test/rooms/run.sh` with ATTACK |
| `mantle/walls/may.c, rights.c` | What a room may do. Lantern reads the same file. Unknown words mean no | `mantle attack all`, part settings |
| `mantle/walls/tricks.c, wishes.c, attack.c, broken.c, proof.c` | These ARE the tests. If they get kinder, nobody notices | Break a wall on purpose, and look whether they say NO |
| `mantle/making/room.c, run.c` | Why a room stopped, and what it gets | `mantle room test` |
| `mantle/making/linux.c, uefi.c, golem.c, first.c, lie.c` | Starting these systems | `mantle linux test`, `mantle golem test 60` |
| `mantle/making/go.c` | Which room GO ON means, and what happens with the one that waits. A mistake here throws a room away | `ATTACK=1 WHAT=11 test/rooms/run.sh 300` |
| `mantle/making/danger.c` | Danger mode (J7): only from its own pendrive | `test/danger.py` |
| `mantle/chips/orders.c` | The bytes in it are the processor's orders. They come from `test/rooms/go.asm` | Put them together again with nasm, and compare |
| `mantle/chips/look.c` | Whether this PC can make rooms at all | `mantle check` |
| `mantle/chips/decode.c, steps.c` | It does orders in the room's place. One wrong flag, and a system goes mad much later | `test/rooms/decode.sh` compares with the real processor |
| `mantle/chips/chips.c, numbers.c, apic.c, power.c, clock.c, calendar.c, mouse.c, speaker.c, pci.c, parts.c, plugs.c, extra.c` | One part of the pretend PC. A new part needs its line in every function of `plugs.c` | `mantle linux test`; `test/rooms/run.sh` with a real disk |
| `mantle/drives/disk.c, big.c, sweep.c, back.c` | His systems and what they saved | `test/disks/desk.sh`: 20 GB disks, and the power cut at every step |
| `mantle/drives/was.c` | Older saves of a disk that stays. Wrong pieces, and the system in it breaks its files | `test/disks/desk.sh` |
| `mantle/drives/given.c` | A CD with one file. Systems differ in what they read of it: the long names, or only the short ones | `ISOFS=1 test/rooms/debian.sh`, then HEAVY with `give` |
| `mantle/drives/ide.c, carry.c, orders.c, cd.c, shared.c` | The room's drives | `test/rooms/run.sh` with DISKS=ata, cd, shared |
| `mantle/keeping/last.c, swap.c, source.c` | The last moment. If a slot is used again too early, the old moment is broken before the new one is whole, and nobody sees it until the power goes | `test/disks/desk.sh`: the power cut at every write, and lists written by hand; HEAVY with `keepback` |
| `mantle/keeping/heard.c` | What Eye hears of rooms. Names come from the room, so they are cleaned: without that, a room could write false lines into the record | `mantle linux`, then `eye` |
| `mantle/keeping/fresh.c, load.c, note.c, notebook.c, pipe.c, saves.c` | Saves. An old save must still load, or be refused in words | Save, throw away, load; ATTACK with WHAT=2 |
| `mantle/view/card.c, letters.c, modes.c, page.c, paint.c, screen.c, show.c, stretch.c, typing.c` | Letters, pictures, and Esc | PIC= in `run.sh`; `test/rooms/esc.sh` |
| `mantle/web/door.c, e1000.c, e1000in.c, lines.c, log.c, loose.c, names.c, net.c, nodoor.c, outer.c` | The only way out. Addresses at home stay shut (`door_refuses`) | `mantle net test`; NET=2 throws nasty packets |
| `mantle/bios/bios.c, disks.c, keys.c, pc.c, screen.c, tools.c` | Old systems and every start from a disk | `test/rooms/run.sh` with any small disk |
| `mantle/trials/link.c, measure.c, nasty.c, net.c, parts.c, seek.c, tries.c` | The tests that run on the Dell | `mantle attack tries`, `mantle measure` |
| `mantle/start.c` | The commands | `mantle` alone |
