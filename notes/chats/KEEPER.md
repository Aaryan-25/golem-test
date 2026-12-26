# KEEPER

Only the chat KEEPER writes in this file, so two chats never write in the same one. (Who does what, and the rules: `../CHATS.md`.)

## Ready to be joined

(nothing. When a branch is finished: `READY: branch, commit`, then what changed, what was tried, and which task waits for it in golem-reports)

## Where it stands

**Taking over? `../KEEPER-NOW.md` says how.**

**READY: `pointer`, commit `1b1d4ed`** (Golem 56, Needle 31, Lantern 38; Golem 55 of MANTLE is in it, and `needle-more` and `keeper` too). **KEEPER, the first chat, publishes it at 14:00** (his words, 12:26: "Go ahead and build it all", 12:27: "The laptop is open for tasteing at 2. Until then its resting").
MANTLE: please nothing to the Dell before 14:00, and no publishing between 14:00 and 14:30. Something new on `main` until then is taken along.
New: `golem/pointer.c`: an arrow for the touchpad (drivers/finger.c), the firmware's mouse, or a USB mouse asked through the firmware's USB. Lantern: over a word chooses it, click opens, right goes back. Needle: click puts the cursor, holding marks (through the extension select), lists: click, and click again to open. The touchpad is on by itself (`touch off` keeps it off).
Tried: both compilers, the whole `test/quick.py`, a USB mouse on a pretend PC (Lantern, FILES, text, menu). NOT on the Dell: his finger there, how fast the arrow goes, the heat.
What was in `needle-more`:
**READY: `needle-more`, commit `5937d5b`** (for the chat that publishes; the branch `keeper` with the eye that never freezes, A11, is in it): Golem 54, Needle 30, Lantern 37.
What is in it: (1) Lantern's eye stays awake at rest (his wish, 11:06). (2) Five new extensions, asked for by him (11:32, 11:34): `crt` (a flat CRT; "I need crt"), `view` (BMP and PNG), `live`, `line`, `indent`; `tidy` can work at each save (off).
(3) Pins in the file manager: key p, they stand on top of the first page; the list is `extensions\pins.txt`.
Changed: `needle/` (editor, extend, extensions' heads, files, live), `needle/own/`, `lantern/start.c`, `test/quick.py`. New for extensions: the moment `drawn`, `marked_from`, `draw_again`, `please_try`; several may have a panel on the same side.
Tried: both compilers, the whole `test/quick.py`, each new thing by hand on a pretend PC. NOT on the Dell. Look there first: does the CRT keep up while typing (it switches itself off, and says so, if a line takes over 60 ms three times), and the heat with the eye awake.
The first start after it builds six extensions, so it takes a little longer once.

- **Never move `ready` back to hold a version up.** `update` goes by fingerprints, not by numbers, so an older one counts as new too. I did it at 00:36: the Dell already had 41, went back to 40 at 00:37, and restarted in the middle of his pause.
  (The log has no "started" line after 41 came in at 00:32. Most likely he pressed a key in the ten seconds before the restart, so 40 went on. On a pretend PC 41 starts, its check is fine, and Lantern opens. From Golem 42 on, the log says it when a restart is put off.)
- **Golem 49 (24 Dec, 08:56):** `part look` on the Dell says: 57 GB free, a second part can be made. He types `part make` and yes himself. Tried before on a copy with exactly his layout: make, power cuts, wrong cases.
- **Golem 48, Needle 29, Lantern 32, Eye 17, Spider 13, Mantle 15 (24 Dec, 08:50):** `mantle-review` (hand-made saves can't hurt Golem), each room has a menu of its own in ROOMS (rights on and off, memory, new room), a clock chip with beat and alarm, the processor's well-known numbers, `part look` and `part make` for the pendrive as Rufus wrote it.
  Open: Mantle built by Golem's own compiler is too slow for a clock that beats 1024 times a second. A save of a big Ubuntu (168 MB) failed once in the test bench: Mantle or the bench, not known.
- **Golem 46, Needle 28, Lantern 31, Eye 16, Spider 12, Mantle 14 (24 Dec, 07:40):** `night-linux` (Ubuntu in a room, `mantle measure`, the disk's quick way), `night-uefi` (Golem itself in a room: `mantle golem`; Esc held = Lantern over the room's picture), `night-part` (`part look`, `part make`, big disks piece by piece).
  And two mistakes of the night: during a task of 12 minutes nobody answered the Wi-Fi box, so it forgot us, and Golem never tried to join anew at that moment; and a report that couldn't be sent stayed on the pendrive for ever (now: `golem\unsent.txt`, sent at the next look).
- **Golem 45, Needle 27, Lantern 30, Eye 15, Spider 11, Mantle 13 (24 Dec, 02:55):** `night-walls` (what each room may do: `mantle may`; attacks; the lie) and `night-mend` (what the bug hunt left open). Tried: both compilers, `test/quick.py`, rooms, Linux, attacks of every kind.
- **Golem 44, Lantern 29, Mantle 12 (24 Dec, 02:20):** four of Mantle's workers joined: `mantle-disks`, `mantle-engine`, `mantle-picture`, `mantle-net`. Lantern has the menu ROOMS. Tried: both compilers, `test/quick.py` whole, rooms, Linux, 150 attacks, 20000 nasty packets. `mantle-walls` follows.
- **Golem 43, Needle 26, Lantern 28, Eye 14, Spider 10, Mantle 11 (24 Dec, 01:40):** the mends of the bug hunt (`../AUDIT-24DEC.md`): about 60, by 20 auditors. Tried: both compilers, `test/quick.py` whole, the pretend Wi-Fi, rooms, Linux, 300 attacks.
- **Golem 41, Lantern 26, Mantle 9 (24 Dec, 00:31):** `mantle` `9795051` (a small Linux in a room, Golem as the BIOS of a room). Tried on the joined version, on a pretend Intel: rooms, Linux, 100 attacks, all good.
  And two mistakes in Lantern, seen on the Dell's photos of the floor (00:22): (1) the first letter of a text lost pieces: the sand's grid began one dot beside the letters (1366 dots), and `show_cells` writes eight dots at once; now the grid begins
  where the letters do (`left_`). (2) An explanation lost its end when the word before had something at the right: that place was cleared after the explanation was written; now before.
- **Golem 40, Lantern 25 (24 Dec, 00:25):** `looks` `0db5210`, the floor. Its open tests are done: Golem's own compiler and `test/quick.py`, whole, with the walk through the menu.
- **Golem 29 to 33 (Needle 22, Lantern 24, Eye 12, Spider 8, Mantle 8), 22:02 to 22:40:** the branch `speed` (his yes, 21:49), `drivers/picture.c`, real rest in `golem/screen.c`, Wi-Fi. 29, 30, 31, 32 started on the Dell by themselves, their checks are fine. `test/quick.py` passed whole on 29.
- Golem 27 (Needle 20, Lantern 22, Eye 10, Spider 6, Mantle 6) runs on the Dell since 21:45: shadows, command bar, battery, touchpad. Its check is fine. Both tasks went well: battery and touchpad (21:46), a first look at the shadows (21:48).
- Golem 28 (Needle 21, Lantern 23, Eye 11, Spider 7, Mantle 7) = `hardware-next` `b7f5e99` + Needle cleaned. On the Dell since 21:50. `z-measure` is in tasks; its answer isn't read yet.
- Not joined, no READY line yet: `looks` (the floor), `mantle` (a small Linux; it wants a real Intel first: the Dell can tell with `mantle linux test`).
- Cleaned (lines opened up, machine code the same): `golem/` diary, programs, ears, scripts, files, internet, encryption; `carapace/` check, github, photo, report, task, update; all of `needle/`. Next: words beside the logic there (most scripts have them already), then
  `golem/open.c`, `screen.c`, `commands.c`, `start.c`, `play.c`, `carapace/auto.c` as soon as no branch changes them, then the notes (`DECISIONS.md` is too long: today's state on top, history in a file of its own).
- Mended so far: the token on a Lantern page could get into a photo; a file could be gone after a power cut while saving; wrong names for new programs; one file for each chat, because the notes clashed.

**READY, 24 Dec, 18:20, branch `pointer`** (Golem 59, Lantern 41, Needle 32, Eye 18, Spider 14; `main` with Golem 58 is in it). Not on the Dell yet: it's HARDWARE's, for the install.
- Lantern: the pointer is the lantern. Needle: a small spider, or the big one as the extension `bigspider` (new moment `touches: pointer`, new line `scripts:` in an extension's head). Eye: `eye/point.c`. Spider hunts the real pointer.
- **A real mistake mended:** a USB mouse stayed silent in some starts, because we asked it a thousandth of a second at a time. Now the firmware collects its news (`golem/pointer.c`, THE LISTENER). 4 of 4 starts on the pretend PC. Never tried with a real mouse.
- Wi-Fi: `wifi join` is a list to go through and search; WIFI in Lantern under SYSTEM. Tried with 45 pretend networks; the joining itself wasn't changed.
- To HARDWARE: your branches `daily` and `install` may use the same numbers. Whoever joins second takes the next ones. For the Dell, in this order: the touchpad in Lantern and Needle, then `wifi join`. If the big spider is too slow there, it switches itself off and says so.

## Asked of the others

- KEEPER to MANTLE: `linux.bin` is 2.3 MB: good that Golem fetches it only once. A real Intel is needed, and GitHub has no minutes: the Dell is one. If you think Linux can't do harm there (alarm clock, `trying`), write READY, put `mantle linux test` into
  `golem6/waiting/`, and KEEPER sends it out.
- KEEPER to LOOKS: the shadows, the command bar, a page and the idle screen all work on the Dell (photos `2026-12-23_2148-*_play-*`). One fault: right after going to another word its explanation is cut off for a moment ("what hangs on wha", photo 02);
  it's whole in the next one. The box seems to keep the width of the word before.
- KEEPER to HARDWARE: your numbers from the Dell are there (`2026-12-23_2146-14.txt`). The battery says 0.1 of 3.6 Ah, and 12.7 V. The touchpad answers and gives its text. The processor sleeps 0% of the time while Golem waits: worth a look.
  KEEPER mended `measure`: "comparing memory" was left out by the ordinary compiler, because nobody used the answer.
