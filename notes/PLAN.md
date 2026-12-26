# The plan: goals from 23 Dec 2026, 16:20

His words, put in order. **Decided 23 Dec, 16:33 ("I'll go with your suggestions"):**

- the order of the goals below, 1 to 8
- the scene in Lantern: a still black sea under a black sun, in place of the moon and the heap (he was offered three and named none, so
  this one was picked for him: say so, and show him an early picture)
- every dot pure black or pure white
- the alert: a spider made of sand that climbs out of the dent, walks, and becomes the words; for small notifications only one leg reaches out
- the spider comes for updates and real problems; tasks get the small notification
- a bare Needle has no command line: commands are typed in Lantern's search bar
- the file manager after Where is my eye

The direction is decided, the building is not: for each goal, first list exactly what will be built, and wait for his yes.
**Still open:** did he see the sand with his own eyes since Lantern 4? Ask first; if not, that is the first thing to fix.
`DECISIONS.md` says how he works and what is there already. "Old:" = where to copy ideas from.

## 1. Lantern looks like the shadow realm (first: he finds today's look ugly)

**Goals 1, 2 and 3 are done in Lantern 7**, and the first half of goal 5 (see `DECISIONS.md`). Before that: **done in Lantern 5** (his yes 23 Dec, 16:46): the heap is gone, and the sand moves as in Gather. **Not done, ask first:** the scene (he answered "No bro, just look at the
previous lanterns" to the black sea), our own small letters, light, streaks (Gather has them off at first).

He wants: the shadow realm from the novel Shadow Slave. Asked: "Why is there loads of sand under the menu, and where is the drift?"
- **The heap goes.** It's there because free grains fall and pile up. In Gather nothing falls: a grain is at home, or leaving, or coming back.
- **The drift,** the way Gather does it (his file: gather.be-of-dao.com; its ideas in our own code, not its code):
  - a line crosses the picture. On one side grains barely stir. Past it they blow away; the further past it, the more often and the further
  - each grain lives a short life of 3.5 to 9 seconds: forms at home, waits, lets go, thins out on the wind, forms at home again, at its own time
  - the line isn't straight: it wavers slowly, and each grain feels it a bit early or late, so the picture comes apart without a seam
  - leaving grains pull a short streak behind them; the air they're in swirls; the whole picture breathes, slow and shallow
  - from one picture to the next: a hit throws the sand outward, it hangs, then each grain is drawn in to its new place
  - light: grains near a lamp are brighter, a light behind shines through; a plane of light sometimes passes through the depth
- **Only black and only white,** nothing grey: brightness is how close together the grains are. Text too. (Paper is grey today because the
  firmware only has grey: we need our own small letters, drawn as pixels.)
- **The scene** in place of the moon and the heap: a still black sea under a black sun.
- Old: `old/golem5/mask/lantern/src/draw/sand.c` (drift, dust, erase, ring), `old/golem/realm/`.

## 2. Alerts, notifications, the yin-yang switch, coming back to Lantern

- **Alert:** comes out of the dent at the bottom left, in our own way, like the reel he sent (instagram.com/reel/Dg_HNPwt7fX: can't be opened from
  here; ask him what it shows, or for a recording). Automatic updates announce themselves with it too.
  He then sent github.com/Deathmetal-1/crimson-ascii-spider (MIT, Python, for Windows): a spider made of letters that walks over the screen.
  Decided: our own spider, made of sand, only black and white. It
  climbs out of the dent, walks to its place, and its grains become the words of the alert; then it goes back into the dent. Take from it how
  the legs work: eight legs, four stand while four step, each foot stays where it is until its turn, and the knees follow. In our own C, in
  whole numbers. Not taken: anything that grabs the mouse.
- **Notification:** the small one, that doesn't get in the way.
- **Yin-yang switch** (black and white change places) when Golem connects to the net or "any other higher body". The whole screen, only black or white.
- **Idle:** after a while, wherever he is, the screen goes back to Lantern's idle screen. Then normal updates may come less often.
  (Now: 10 seconds after the last key, then every 20; after about 10 minutes every 2 minutes; in Lantern every 30 seconds. `carapace/auto.c`)

## 3. Lantern: a search bar, and an info tab

- Search: also the place to type any command (see goal 4). Finds words of the menu, files, commands, extensions, settings, pages of info; Enter does it.
- **Needle is the blinking cursor in the search bar** (his idea, 16:34). The cursor looks like a needle, and what blinks there is Needle itself.
  One way to read it, to check with him: type and it searches or runs a command; open a file, or keep writing, and the bar grows into
  Needle's page around the same cursor. So Needle has no screen of its own to go to: it's always there, waiting in Lantern.
- Info: about Golem itself inside Lantern, not in Needle.

## 4. Needle: an ordinary notepad, and everything else an extension

**Done in Needle 8 to 13** (see `DECISIONS.md`): the new kind of extension, the manager, and 32 extensions. Left: the command line, files and build out of Needle; Needle as the cursor in Lantern.

- "One where you can't even save something without an extension." Bare: type, move, delete. Nothing else.
- So these become extensions, on or off one by one: save, open, find, undo, line numbers, the command line, files, build, info, menu.
- **That needs a new kind of extension,** one that is there all the time and can step in: before / after / instead of (a key, a drawn line, a save).
  Today's only run when called. Old: `old/golem5/mask/needle/lua/touch.lua` and `docs/EXTENSIONS.md`.
- More extensions to plan, from the old ones: editor-basics, word-editing, command-palette, keys, colours, position, panels, live, dashboard, map, eye.
- A better menu: every extension, what it needs, what failed and why, what it touches, how to make one (Old: `extensions/menu`, `extensions/manager`).
- With no extensions on, he types commands in Lantern's search bar. Golem's own small command line stays the last way out.

## 5. Where is my eye

**First part done** (Eye 1, 23 Dec): the strings, the record and whose files, see "Eye" in `DECISIONS.md`. Eye 3 and Needle 11 add another name everywhere at once, and what hangs on a file before it goes.

- **All strings attached:** for every file, script, function and name: what uses it, what it uses. So before a delete, move or rename he sees what hangs
  on it, and a rename changes it everywhere. (The compiler reads all code already, so the map of the code comes from there.)
- **The record:** what asks what from whom, all the time, with a limit that throws old things away; never the token.
  Look: like github.com/MoulikRT/pretty-events (MIT; "turns any event stream into something nice to look at": arcs, orbits, chains), redrawn in sand.
- Old: `old/golem5/mask/where-is-my-eye/`.

## 6. The file manager, upgraded (after 5, because it asks the map)

Folder tree beside the page, whole folders, choosing several, a bin instead of deleting for good, search, sort, a look at a file without opening it, and
the strings from goal 5 at every delete, move and rename. Old: `old/golem5/mask/needle/extensions/files`, `media`.

## 7. Diagnostics (first part done: HEALTH, see `DECISIONS.md`; the drivers themselves come one at a time)

**Who does what, and the rules, are in `CHATS.md`.** The order of the drivers is in `HARDWARE-CHATS.md`.

Two halves, as he said on 22 Dec: how healthy each part is, and which driver each part has or needs. With Lantern as its face.

## 8. The big clean-up (last, "really properly")

All code sorted by **Mask's three functions**, the logic written beside it:
- Simple Trick (makes the PC work): golem, carapace, later drivers and diagnostics
- Where is my eye (see and change everything): the map, the record, Needle, the compiler
- Mantle of Lies (rooms): started 23 Dec, 18:54, its plan is `MANTLE.md`
- To settle: where Lantern belongs, since it's the face of all three.

Then, as decided before: install as the very last step.

## Before install

His words, 23 Dec, 23:54: finish the open hardware first. The list with boxes to tick: `HARDWARE-NOW.md`, "TO BE COMPLETED BEFORE INSTALL".
