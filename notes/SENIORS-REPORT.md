# Mantle beside its senior QEMU: the night of 27 Dec 2026

His order, 01:23: copy Golem 6 and QEMU into golem-test, learn why QEMU is secure, look at Mantle the same way, mend, report. At 01:34 and 01:37: don't use Claude's tokens any more, use GitHub's. So **the study of QEMU was cut short**: six workers had read for about six minutes, and wrote no list of lessons. What stands here is only what was proved.

## Mended (on this branch, not on main, not published)

**1. A ROOM COULD GET OUT, through the newer network card.** The worst kind of fault. Proved with a test that did it.
- When: the room has `internet yes` and `newer network card yes`, and its memory didn't fit in one piece (a room bigger than 64 MB, on a PC whose firmware has no big free piece).
- What: the card counted on from the start of the first piece. Between the pieces lies Golem's own memory. So a program in the room could read it (and send it out), and write over it.
- Mended: `mantle/web/e1000.c`, `mantle/web/e1000in.c`: the card asks the same tools as all the others (`ram`, `ram_in`, `ram_fits`). `card_at` is gone. An honest packet that lies across two pieces arrives whole now; before, it was broken.
- Test: `test/rooms/pieces.sh`, attack 1. Before: "LEAK", "OVERWRITTEN". After: "nothing", "untouched".
- The idea from the senior: in QEMU a pretend part never works out a place in memory by itself. All of them go through one door (`system/physmem.c`), and that one door knows the pieces. **Rule for Mantle: outside `memory.c`, `room_at +` only for places below 1 MB.**

**2. A room could fill the pendrive with lists.** Only refused things (which cost nothing) were written down without end: 64 lists, 61 MB in four pretend hours. Mended in `mantle/web/log.c`: after five lists of a million letters nothing more is written. Test: attack 2.

**3. The dice bench was broken, and nobody noticed.** `test/rooms/native.sh` didn't build any more since the scripts were tidied. It builds again. New: `TIGHT=1` gives every room its memory in pieces, so fault 1 can't come back unseen.

## Known and open (his choice)

- **Names at home.** A room with internet asks for a name: if it's a thing in your home network the answer is "nothing" (code 0), if it doesn't exist, "no such name" (code 3). So a room can find out which things are in your home. It can't reach them. Test: attack 3.
- `mantle attack tries` on the pretend PC says NO at the clock's beat, the alarm, the new year and the unknown numbers. It said the same before these changes. Whether it's Mantle or the slow pretend PC isn't known; look at it on the Dell.

## Not studied

QEMU's disks, picture cards, timers, saves, and how it tests itself, compared with Mantle's. The six orders for that are ready to use again: `notes/SENIORS-BRIEF.md`.

## Tests

RESULTS

## For the chat that adopts this

`git diff main...mantle-seniors`. Programs that change: Mantle, and danger mode (both have the network scripts in them, danger mode without a door). Raise their numbers, then the usual road through KEEPER, only on his yes.
