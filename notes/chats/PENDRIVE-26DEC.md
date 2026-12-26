# PENDRIVE, 26 December 2026

Branch `pendrive`, begun from `eye-join` (8f9c493). What it's for: `../plan-26dec/START-HERE.md`.

## His answers (26 Dec, on cards in the chat)
1. The token's password: **only when he asks for something** (update, task, report, auto on). So on the pendrive nothing comes from GitHub by itself.
2. After a room was open: **offline to GitHub until a restart**, no new question.
3. The Wi-Fi password: **not locked**, only the token is.

## Built
- `install pendrive` (`carapace/disk/stick.c`): name, size and first files of each pendrive are shown; he chooses; a whole sentence; never from a task. Onto it goes only what Golem is made of.
- Two places, one tree (`route` in `golem/files.c`, `golem/keeps/home.c`): Golem on the pendrive, everything of his on the PC's disk; no place there: in memory.
- Scripts, programs and extensions only ever come from the pendrive, and a task only runs if it was just fetched. So what a virus leaves on the PC's disk never runs inside Golem.
- Locked: starts, works, says LOCKED for an update.
- The token locked with a password (`golem/seal/password.c`, `carapace/github/key.c`), command `token`.
- Pulled out: the PC switches off (`golem/keeps/pulled.c`).

## Found out on the pretend PC
Golem lives on when the pendrive is pulled out, keeps its keys and screen, and can still write to the PC's disk: a text typed at that moment was saved there.

## Tried here (26 Dec)
`test/stick.py` all seven steps, `test/stick_parts.py`, `STICK=1 test/carapace.py`, `test/compiler.py`, `test/eye.py`, `test/every.py`, `test/carapace.py`. Not one byte of the pendrive changes while Golem runs from it.
`test/mend.py` stops at "Enter: on/off" in Needle's menu, and does the same with `eye-join` before these changes.

## Not tried, only the Dell can show it
F12 and starting from it, how long it takes, a real lock switch, whether the Dell's firmware notices the pull as quickly, Wi-Fi from it. A room with it (no pretend PC here can run rooms).

## Asked of the others
**MANTLE**
1. When the pendrive is pulled out, a 1 stands on the desk at 5568 (`DESK_PULLED`). While a room is open: write a 2 there within 5 seconds, save the room, close. Then there are 10 minutes for it.
2. While a room waits, Golem opens Mantle with the words `pulled`: save the waiting room without showing it, and close. Until both exist, **a room is lost when the pendrive is pulled out**; the user's guide says so (chapter 17): change it there.
3. `danger_name` in `mantle/making/danger.c` refuses every disk with `golem\wifi-last.txt`. That file lies on the PC now, and has no name and no password in it: take it off the list, or danger mode never opens a room.
4. A new word behind `mantle` that surely starts no room: into `room_opens` (`golem/open/mantle.c`), or it closes GitHub until the restart.

**LANTERN**
1. INSTALL: the command is `install pendrive`. It needs the whole screen: into `needs_all` (`lantern/start/act.c`).
2. `token` (alone, `password`, `new`, `close`) and `install pendrive` into `pool_commands` (`lantern/box/pool.c`) and `lantern/box/how.c`.
3. When `EAR_PULLED` (`golem/ears.c`) is 1: close at once (`WANTS_AGAIN`). Today Lantern closes at its next look, after half a minute or more, and only then a room that waits can be saved.

**KEEPER**
1. `golem/files.c` and `golem/ears.c` are in all six programs: all six need new numbers, and go out together.
2. Before he makes the pendrive, the Dell must run these versions. Programs from before know nothing of two places.
3. From the pendrive no task and no update comes by itself any more. The Dell started from its disk works as before.

READY: pendrive, 9cbd9aa
