# Mantle of Lies in four chats

**Replaced on 23 Dec, 20:00: he wants four chats in all, see `CHATS.md`. One chat does all the jobs below, in order, on one branch, and only KEEPER joins and publishes. The technical notes still count.**

His decision, 23 Dec 2026, 19:50: the goal is too big for one chat, so four work at the same time. The goal and the steps are in `MANTLE.md`, how he works is in `DECISIONS.md`: read both first.

| Chat | Branch | Its job, in this order | Its own scripts |
|---|---|---|---|
| **1 ENGINE** | `mantle-engine` | 1. finish and test what waits on `mantle-later`. 2. step 3: interrupts, timers, the processor's own numbers, a BIOS inside the room, until a small Linux starts from memory. 3. later Windows (step 11) | `mantle/room.c notebook.c memory.c orders.c look.c parts.c start.c`, new `chips.c`, `mantle.c`, `golem/open.c` |
| **2 SAVES** | `mantle-saves` | 1. a pretend disk that is a file (step 4). 2. saves of big rooms: list, name, load, copy, throw away. 3. a second part on the pendrive for them: **ask him before anything touches the pendrive's list of parts**. 4. shared folders (step 6) | `mantle/keep.c`, new `disk.c`, `shared.c` |
| **3 FACE** | `mantle-face` | 1. Lantern's page ROOMS (step 5): start, save, load, what a room may do. 2. a picture screen for the room, mouse, sound (step 7) | `mantle/screen.c typing.c`, new `picture.c`, `mouse.c`, `sound.c`, `lantern/rooms.c` |
| **4 WALLS** | `mantle-walls` | 1. what each room may do, in a settings file, and that it's obeyed. 2. harmless test programs that attack every wall. 3. internet for rooms that may, through one door that writes everything down (step 8). 4. the lie made better (step 9). 5. the virus room (step 10) | `mantle/first.c`, new `may.c`, `attack.c`, `net.c`, `lie.c` |

## Rules for all four

- **First list exactly what you'll build, in plain words, and wait for his yes.** Then go on without stopping.
- **Only change your own scripts.** Do you need something in another chat's script? Write it below under "Asked of each other", and go on with something else.
- **Work on your own branch, never on `main`.** Fetch `main` often. **Only KEEPER joins the branches into `main`**, one at a time, and tests again after each.
- **Only KEEPER publishes, and only after his yes.** A published version goes to his Dell by itself. Tasks for the Dell only in your slot (`CHATS.md`).
- **Test here first** with `test/rooms/run.sh` (a pretend PC that has Intel's room maker). A mistake in this code can stop the whole laptop.
- **A new pretend part** is a script of its own with two functions, `NAME_in(port, bytes)` and `NAME_out(port, value, bytes)`. ENGINE puts one line for it into `parts.c`. Until then, try it on your own branch.
- **What a part must remember** lies in the room's note, or it's lost in a save. The places (bytes from its start): 64 to 263 the parts there are now, 512 to 935 the notebook, 2048 to 3583 the
  boxes. New: **ENGINE 1024 to 1535, SAVES 1536 to 1791, FACE 1792 to 1919, WALLS 1920 to 2047.** Anything bigger gets pages of its own: ask SAVES to put them into the save.
- Golem's small C only (`golem.c` says which), and it must build with Golem's own compiler too. Every piece explained in plain words.
- **No real virus** until everything under "Before the first virus" in `MANTLE.md` is true.
- When you stop, write two lines below: what's done, what's next.

## Where each chat stands

- ENGINE: not started
- SAVES: not started
- FACE: not started
- WALLS: not started

## Asked of each other

(nothing yet)
