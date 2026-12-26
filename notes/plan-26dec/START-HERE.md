# Start here: three chats at the same time (26 December 2026)

What we want and why: `../PLAN-26DEC.md`. Read that first, then this, then `../MUST-STAY.md`, `../KEEPER-NOW.md` (the first two entries), `../TREE.md` and `../../guides/DEVELOPER.md`.
How he talks: plain, simple words, one thing at a time; he doesn't read code. Don't add things he didn't ask for.

| Chat | Branch | Its folders |
|---|---|---|
| **LANTERN** | `three-tabs` | `lantern/`, but not `lantern/menu/rooms.c` |
| **PENDRIVE** | `pendrive` | `carapace/`, `golem/` |
| **MANTLE** | `four-words` | `mantle/`, `lantern/menu/rooms.c` |
| **KEEPER** | `main` | joins, tests, publishes. Nobody else does |

## Rules
1. **Begin from the branch `eye-join`**, not from `main`: Eye is joined there and touches many of the same scripts. When Eye is in `main`, merge `main` into yours.
2. His starter message is the yes for the list below. Anything beyond it: list it first, and wait for his yes.
3. A line of MUST-STAY is only changed with his yes to that line. The starter message he sends says which ones.
4. Only change your own folders. Need something in another one? Write it into your own file, `../chats/NAME-26DEC.md`, under "Asked of the others".
5. Don't raise a VERSION, don't publish, and don't push to `main` (notes may). KEEPER gives the numbers. In `guides/map` never join by hand: `python3 builder/guides.py`.
6. Finished: merge the newest base, `python3 builder/guides.py --look` says OK, both guides are true, every new setting stands in SETTINGS. Then a line `READY: branch, commit` in your file.
7. Tests for the Dell go to golem-reports, `golem6/waiting/`. KEEPER sends them. Never one that deletes, installs, or changes his settings. Never F5 in WINXP from a task until KEEPER says so.
8. One test PC at a time, tests once at the end. A chat too long: say "I'm tired" and give the next starter message.

## LANTERN: what to build
- The first screen has three words: WHERE IS MY EYE, MANTLE OF LIES, SIMPLE TRICK. What goes in each: `../PLAN-26DEC.md`. Typing any command still works
- Each has its own face in the ring: the eye, the pig, Matsya. Going to another word changes the face. SETTINGS can still choose one face for all
- **Matsya swims free, without the circle** (his word, 26 Dec, 16:54: "Free"). The circle belongs to the eye: it shows who talks to whom. So `him-ring` is off as it comes; the setting stays. Look that his page still fits: nothing may be cut off where the ring was. **The pig dances free too, without the circle** (his word, 26 Dec, 16:59: "Remove the rings from the pig too")
- The pig: `pig.txt` beside this file. Small, pure white letters, no sound, in a file of its own on the disk and not inside lantern.efi. Whole it packs to about 200 KB, with every second picture to about 105 KB
- A long word like MANTLE OF LIES must fit beside the ring on the Dell (1360 by 630 dots, the lowest 4 lines empty)
- **The two buttons** (his words, 26 Dec, 17:03: "No, reverse"; and 25 Dec: "by left clicking it, right clicking doing the normal click"). The same in Lantern, FILES, Eye, the guide and Needle's menu:
  - **left click tells about it:** its page in the guide, and right under that everything it's connected to in the code (Eye's STRINGS knows it; the map in `guides/map` too)
  - **right click opens it,** as the left click does today. Going back is then Esc alone
  - Inside a text that he writes, both stay as they are (B9). Enter still opens, and every key works as before
  - A setting swaps the two (M1). For this one job LANTERN may also change `eye/` and `needle/`
- INSTALL under SIMPLE TRICK opens the command that PENDRIVE makes. Until it exists, the word isn't there
- MUST-STAY: A2, A3, A4, A11, B11

## PENDRIVE: what to build
**The most urgent one.** The danger program (`mantle/making/danger.c`, `danger_clean`) opens no room while a token or everyday Golem lies on any disk in the PC. Today both lie on the Dell's own disk.
- Golem writes itself onto a pendrive, from inside Golem: chosen by him, its name and size shown, erased only after he types a whole sentence. Never from a task
- Started from the pendrive, Golem finds its saves, rooms and his own files on the PC's disk. Nothing is written onto the pendrive, except by an update or when he changes Golem's own code. Everything else that Golem writes today (log, record, settings, reports) needs a place on the PC, or in memory if there is none
- A pendrive that is locked by its switch: Golem starts, works, and says plainly "locked" when it wants to write an update
- The token scrambled with a password of his (the pieces are in `golem/seal/`). Never asked for while a room is open or waits. **He was asked twice and hasn't answered: ask him first**
- The pendrive is pulled out: Golem notices, tells Mantle to save, and switches off. To find out first, on a pretend PC: does Golem still run then, and can it still write to the PC's disk?
- **Golem is NOT taken off the Dell's disk** by this chat. That comes after all of it works, and only on his own word
- MUST-STAY: G2, H1

## MANTLE: what to build
- MANTLE OF LIES has four words: GO ON, SAVES, SHARED ROOM, NEW ROOM. THROW AWAY, permissions and delete stand inside a save
- A new room is a save: its disk, its permissions and its last moment belong together. His WINXP must come through this whole: it's on `2:\mantle\disks\winxp.img`, with DISK STAYS on. Older saves of a disk that stays don't load today: this has to be solved here
- NEW ROOM: the system, then the permissions with memory and disk size, then it starts. Only offer systems that work: the browser, the small Linux, Golem, a CD or disk of his own
- One room waits at a time: starting another asks "save or throw away?"
- The picture over the whole screen (XP is 800 by 600 now)
- Saving by itself whenever Lantern comes over a room, and when PENDRIVE's signal comes. The old save only goes when the new one is whole. Say how long it takes on the Dell
- SHARED ROOM through Lantern: a file goes in as a CD that is changed while the room waits. What a room writes into its shared folder is carried out already (`shared_back`). Sharing is one permission, off at first
- No virus room beside the others. The lock on running real viruses stays until the tests are done and he says so
- MUST-STAY: J5, J7 (only the separate virus room goes; the tests before the first virus stay)

## Known today
- `mantle attack all` ran on the real Dell (26 Dec, 10:53, Golem 75, report `2026-12-26_1053-43`): no line says NO
- After a virus broke out it could still reach the PC's own BIOS. So the Dell's BIOS is updated first (by him)
- Later, not now: Golem in a window on another person's PC, the Asus, background tasks

## The messages he sends to begin
**LANTERN:** Work on golem6 (Aaryan-25/golem6), branch three-tabs, begun from eye-join. You are the chat LANTERN of notes/plan-26dec/START-HERE.md on main: read it first. You have my yes for what stands there under LANTERN, and for changing MUST-STAY A2, A3, A4, A11 and B11 for it.

**PENDRIVE:** Work on golem6 (Aaryan-25/golem6), branch pendrive, begun from eye-join. You are the chat PENDRIVE of notes/plan-26dec/START-HERE.md on main: read it first. You have my yes for what stands there under PENDRIVE, and for changing MUST-STAY G2 and H1 for it. Ask me about the token's password first.

**MANTLE:** Work on golem6 (Aaryan-25/golem6), branch four-words, begun from eye-join. You are the chat MANTLE of notes/plan-26dec/START-HERE.md on main: read it first. You have my yes for what stands there under MANTLE, and for changing MUST-STAY J5 and J7 for it.
