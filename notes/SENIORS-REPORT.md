# Mantle beside its senior QEMU: the night of 27 Dec 2026

His order, 01:23: copy Golem 6 and QEMU into golem-test, learn why QEMU is secure, look at Mantle the same way, mend, report, stop at 5:15. All six stages were gone through, one worker at a time. The notes of each: `seniors/1-saves.md` to `6-tests.md` (lessons, faults, which files were read).

**Not on main, not published. The Mantle on the Dell still has all of these faults** until this branch, `mantle-seniors`, is adopted.

## Honest first
- Mantle's own scripts for these parts were read nearly line by line. **QEMU wasn't read completely**: two million lines. Only the places that answer Mantle's questions; most of its files were only searched. Each note says which.
- Nothing here was seen on the real Dell.
- "Proved" means: a test did it before the mend, and can't do it after.

## Mended: 15 faults

| | What a room (or a damaged save) could do | How bad | Commit |
|---|---|---|---|
| 1 | **Get out**, through the newer network card: read Golem's memory and write over it. Needs internet and the newer card switched on, and a room whose memory lies in pieces (over 64 MB) | the worst | bc23b90 |
| 2 | A damaged save: read behind Mantle's memory through the newer card's packet; the PC hangs or crashes | bad | 9f250ae |
| 3 | A damaged save: only LOOKING at the list of saves wrote up to 59 bytes behind a box | bad | 91594ff |
| 4 | A damaged save: a room with "disk read only" wrote on its copy of the disk, and into the shared folder | bad | bd04eda |
| 5 | The disk chip took 4 bytes from behind a piece of the room's memory, and the room could work out part of them | bad | a96b7f7 |
| 6 | An old system got the shared folder back after somebody else had changed it: one write wiped its table of files | bad, files lost | 78ea2eb |
| 7 | On newer processors: one room read what the room before left in a box (PKRU). Probably not on the Dell | middle | 4b0583a |
| 8 | Fill the pendrive with lists, without end | middle | bc23b90 |
| 9 | Find out which things are in the home network, by their names | middle | 42b2463 |
| 10 | Keep Esc and F12 waiting for seconds | middle | 8e1c074 |
| 11 | A program in a room reached its own system's memory through INS and OUTS | inside the room only | 3b1fd7b |
| 12 | The same with a row over the edge of a page (movs) | inside the room only | ab064d4 |
| 13 | A part of the PC breaks while a room rests: nobody was told | small | 1c027db |
| 14 | A room of 2 GB: the mark for "nowhere" was a real place in it | small | 72f53d1, b26c1f8 |
| 15 | The last line of a table in the room's last page counted as missing | small | 5791e43 |

**Two test benches tested nothing any more, and nobody had noticed:** `native.sh` didn't build, `decode.sh` understood no order. Both work again (now 376404 orders like the real processor, 0 wrong).

## What the senior does, in five lines
1. **One door to the room's memory.** No pretend part works out a place by itself. Faults 1 and 5 were exactly this.
2. **A save is a stranger.** After loading, every number is looked at before anybody uses it. Faults 2, 3 and 4.
3. **Ask for what's allowed, not for what's forbidden.** "Is it reading or writing?", not "is it at least 2?". Fault 4.
4. **Nothing the room orders may take for ever.** A limit for each go. Faults 8 and 10.
5. **Every fault becomes a test that stays, and a test must be able to fail.** The two dead benches.

## Open, his choice or another night
- S5, S6: a save's name or text can fake a line in a list.  - D4: one order to a big CD on a slow pendrive may block the keys for seconds.  - W3: a rare trick (TF with mov ss and int1) could perhaps end its own room; try it on the Dell.  - W6: before Mantle runs on the Asus: the measures against L1TF.  - I5: the time an answer takes still tells a little about names at home.  - I6: in a college or firm network with public addresses, a room can reach other PCs there; only the nearest 256 are refused.  - I7: a stranger who guesses numbers can cut a connection.  - C2: a resting room can cost battery.
- `mantle attack tries` says NO at five lines on GitHub's pretend PC (clock's beat, alarm, new year, numbers). It did before these changes too. Not known whether Mantle or the slow pretend PC is to blame: look on the Dell.
- Golem's start prompt didn't come up in `real.py` on GitHub's newest system image (it does on ubuntu-24.04). Not looked into.

## Tests
- New: `test/rooms/pieces.sh`, `saves-seniors.sh`, `disks-seniors.sh`, `walls-seniors.sh`, `net-seniors.sh`, `chips-seniors.sh`, and `guided.sh`, a bench whose dice learn. `TIGHT=1` before `native.sh`: every room's memory in pieces.
RESULTS

## For the chat that adopts this
1. `git merge mantle-seniors` (main may have moved). 2. Raise the numbers of Mantle and danger mode. 3. `sh builder/build.sh`, `test/compiler.py`, the tests above. 4. On the Dell: `mantle room test`, `mantle linux test`, `mantle net test`, `mantle shared test`, `mantle attack all`, a big picture in a DOS room and Esc while it writes. 5. KEEPER publishes, on his yes.
**Until then: no room with internet AND the newer network card for anything he doesn't trust, and no save from somebody else.**
