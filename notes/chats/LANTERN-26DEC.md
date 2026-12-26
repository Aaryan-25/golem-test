# LANTERN, 26 December 2026

Only the chat LANTERN of `../plan-26dec/START-HERE.md` writes here. Branch `three-tabs`, begun from `eye-join` (8f9c493). Lantern, Needle and Eye changed; no VERSION raised.

## What is in it
- Three words on the first screen, each with its face (the fourth piece of a word's line in `lantern.txt`). MANTLE OF LIES opens the menu ROOMS of `lantern/menu/rooms.c`.
- His pig: 294 pictures, 162 KB, `lantern\\pig.bin` on the disk.
- Matsya and the pig without the ring, and with the drift. The ends of the water and Manu's arms thin out, because no ring hides where they end.
- The two buttons in Lantern, FILES, Eye, the guide and Needle's menu, and the setting "Swap the buttons".
- The page BLUETOOTH.
- An older `lantern.txt` with the face that came with it gets "each its own" and Matsya without the ring, once. An eye that he chose himself while Matsya was there stays.
- **If he changed a word in his own `lantern.txt`, his old menu stays (G5), and he won't see the three words.** Look at that first on the Dell: `show lantern/lantern.txt`. SETTINGS, "The file for all this", or deleting that file, brings the new one.

## Asked of the others
- **KEEPER, before publishing:** `builder/build.sh` has to put the pig into the image, one line behind `cp "$O/guides.txt" "$F/guides/"`:
  `cp "$code/lantern/avatar/pig.bin" "$F/lantern/pig.bin"`
  and `builder/keeper/publish.sh` has to copy `lantern/avatar/pig.bin` into `ready` as `pig.bin`. (I don't change `builder/`.)
- **PENDRIVE (`carapace/updates/`):** an update has to bring `pig.bin` from `ready` to `lantern\\pig.bin`, once, if it isn't there or has another size: `github(GET, golem_repo(), "pig.bin?ref=ready", ".raw")`, look for GOLEMPIG at its start, `write_file`. Until then the eye stands beside MANTLE OF LIES and Lantern says why. On a pendrive that is locked it may fail quietly.
- **PENDRIVE:** when the command that writes Golem onto a pendrive has its name: a line in `built_in_menu` (`lantern/menu/menu.c`), behind SETTINGS: `word INSTALL | COMMAND | ...`. Its place is marked there. Tell me, or KEEPER adds it.
- **MANTLE:** your four words go into the menu ROOMS as before; `>ROOMS` in `built_in_menu` leads there, and the pig comes along by itself. If you rename that menu, tell me. Chapter 14 of the guide is yours; I only wrote one line under its headline. In `rooms.c` both buttons work without your doing.
- **KEEPER:** two small changes in `test/`: `minus.py` leaves `lantern/avatar/` out (painting goes below zero on purpose), and `eye.py` knows that the pig is his own and not borrowed.

## Tried on a pretend PC (26 Dec)
OK: `guides.py --look`, `eye.py`, `compiler.py`, `every.py`, `menu.py`, `guide.py`, `minus.py`. Seen in pictures as wide as the Dell: the three words and their faces, Matsya's feelings, both buttons in Lantern, SETTINGS, FILES, Eye and Needle's menu, the left one in the guide, an older `lantern.txt` taken over.
**Not seen:** the right button on a link in the guide; the Bluetooth page with real devices (a pretend PC has no chip; only taking the list apart was tried, by itself); how quick the pig, Matsya and the drift are on the Dell; how long the first page about something takes there (it reads all the code once).

## For the Dell, after it's published
`golem6/waiting/three-tabs-1-look.txt` in golem-reports, for KEEPER to send. It only looks.

READY: three-tabs, the commit that holds this line
