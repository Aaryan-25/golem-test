# Golem 6: where we are, and where we go

**Four chats work at the same time: who does what is in `CHATS.md`, and what each one is doing in `chats/`. Read those right after this file.**

**His must rule (24 Dec, 18:48): no update goes out without redoing the third stage (clean code, explained logic, true guides). See `guides/DEVELOPER.md`, chapter 1.**

**`MUST-STAY.md` is his list of what no chat may change without asking him (24 Dec, 10:14). Read it before you change anything, whoever you are.**

For whoever continues here (a new chat too): read this first, then `golem.c`, which lists all scripts in order. Keep this file up to date after
every decision. Newest state: **23 Dec 2026, 22:00: Golem 28, Needle 21, Lantern 23, Eye 11, Spider 7 and Mantle 7**.

**23 Dec, 18:12 to 18:22: went back to Golem 8's code (published as Golem 18, commit `fdf1e3b`), and at his word straight back to everything.** The Dell gets Golem 17
again. Left over on his pendrive: `needle/commands.c`, `editor.c` and `compiler.c` are Golem 18's, though the Needle that runs is 10. So Golem thinks he changed Needle:
the next new Needle waits until he types `update`, `yes`, and until then `build needle` would mix old and new.

## What Golem 6 is

- A small tree of raw scripts (since version 8; before, one file): our own kernel, no Linux, no NixOS. Like TempleOS: the raw code sits there, you change it from inside.
- `golem.c` names the scripts, in order (`#include`). For the compiler and inside golem.efi they're one text, "packed" (`golem/scripts.c`, `builder/pack.py`).
- **Two programs** (since Golem 9): Golem (`golem.c`) stays; **Needle** (`needle.c`) is opened by Golem and closes whenever Golem has to do
  something. They share a piece of memory, "the desk" (`golem/open.c`, `needle/commands.c`, `lantern/start.c`). Each has its own newest / before / fallback in
  its folder on the pendrive (`golem/programs.c`). Lantern is the third one, Eye the fourth (names in `program()`, `golem/programs.c`; opening them: `golem/open.c`).
  A shared script (`golem/tools.c`, `screen.c` ...) is in both: then both change, and GitHub gives both.
- **Mantle** (since Golem 22) is the sixth program: the command `mantle` opens it, it works, leaves its words on the desk, and closes. Golem shows them on the screen, on Lantern's page, or in a report. What it can do: `MANTLE.md`.
- Built from Mask's parts:
  - **Simple Trick** (makes the PC work; folders `golem/` and `carapace/`): small tools, screen and keys, pendrive, internet, encryption, diagnosis, Carapace, start-up and fallback.
  - **Where is my eye** (talk to Golem, see and change its code; folder `needle/`): the command screen, the editor, the compiler.
  - **Mantle of Lies** (rooms and saves, our own QEMU; folder `mantle/`): started 23 Dec, 18:54. Its plan, his words and the state of each step: **`notes/MANTLE.md`**.
- `old/` = every earlier Golem, Mask, Lantern, Needle, unchanged, to copy from.
- Clean from the start: small C (only `u64` and `u8`, no structs, no macros), every piece explained in plain words above it (what, why, how), each script only
  uses what's above it. If Golem's own compiler can't read it, it doesn't go in.

## Stage one: own compiler, internet, fallback

| | State |
|---|---|
| Starts on the real Dell, own TTY | done (23 Dec, 12:33) |
| Internet through the Samsung (USB tethering), encrypted | done on the Dell |
| Carapace: `task` fetched, run and reported to golem-reports | done on the Dell (12:54) |
| Fallback: a Golem that doesn't start is set aside, the one before comes back | done on pretend PCs |
| Own compiler (`build`): Golem built by Golem builds itself, the same to the last byte | done on pretend PCs; on the Dell from version 5 |

## Next, in this order (his words, 23 Dec)

1. **The first task**: built in version 6, tried on pretend PCs, now to prove on the Dell:
   - proven on the Dell 13:41: `auto` fetched a task by itself, ran `check`, sent the result and a photo,
   - proven on the Dell 14:00: updated itself from version 6 to 7, restarted, and sent a check, with nobody typing,
   - the fallback; and if a Golem freezes while starting, the PC's own alarm clock restarts it after a minute,
   - `check`: diagnosis of processor and heat, memory, pendrive, disks, chips, screen, USB, internet, GitHub. No battery: the
     firmware doesn't tell it, that needs a driver of our own,
   - `auto`: when the command screen was idle for 1 minute, and then every minute (his wish for now, 23 Dec), tasks run and updates come **without asking** (his
     choice, "B"). After an update it restarts and sends a check to golem-reports. `auto off` stops it. A line above the prompt says when it looked and what it found; `log` shows what tasks and updates did. If he changed `golem.c` or
     used `build`, updates wait until he types `update`.
2. **Photos** of the screen go with every report (built in version 6; never while the token is on the screen).
3. **Clean-up**, approved by him 23 Dec 14:29 ("Yes"), in two updates:
   - update 1 = version 8: `golem.c` split into scripts, every piece explained, the repo's folders tidied, `build` reads many scripts,
   - update 2 = Golem 9 and Needle 1: Needle is a program of its own (its previous copy is its fallback, and a small command line stays
     inside Golem), and `update` fetches only what changed: a new Needle needs no restart. Tried on pretend PCs; the Dell is next.
   - Done on the Dell: updates 9, 11, 12, 13 came by themselves. He used `build` at 14:30 ("built it"), so updates there wait until he types `update`, `yes`, `restart` once.
   - Needle 2 (he said "build all", 15:09): **file manager** (`files`), **menu** (Esc on the command screen), **info** pages (`info`), and
     **extensions** (`extensions`): scripts in `extensions\`, built on the laptop by Golem's compiler into programs of their own, so an update of
     Needle never touches them. One that freezes is switched off at the next start. Tried on a pretend PC (`test/quick.py`); the Dell is next.
   Then **Needle** grows further: his highly changeable, extendable editor, terminal, compiler and file manager, with its own info, menu and
   extension manager. Then **Lantern**. Both slowly, **one feature at a time**, he picks. (`map` and `eye`: proposed, not chosen.)
4. **Last step of all: Install** (his decision, 23 Dec 14:12): Golem writes the whole system onto a pendrive itself, and installs itself
   onto a disk and back. Only then the next flash. Until then Golem lives on the pendrive, never touches the laptop's disk, and
   everything goes through `update`.

## Decided

- Speed: before a version goes out, test only what changed (his wish, 23 Dec); the Dell does the rest. He said it again at 14:48: **no slow checks here, not on GitHub and not on pretend PCs in the workspace** (again at 15:50: "why not just use my pc": look once if it starts, publish, and let the Dell be the test). Build it, `python3 test/quick.py` (a minute), publish. If fetching changed: `FAST=1 python3 test/carapace.py /tmp/x` (a minute). The long ones (`carapace.py`, `boots.py`) are for the test chat.
- Testing: on the real laptop, through Carapace and `auto`: publish a version, or put a task in golem-reports, and read the answer there; the fallback catches what goes wrong. On GitHub only the quick checks.
  The long tests (many pretend PCs) go to a separate chat, which puts its results in the repo.
- Every new version comes with `update`. Nobody flashes again before "Install", the last step.
- The Dell's screen has a dent at the bottom left: the lowest 4 lines stay empty (`EMPTY_LINES` in `golem/screen.c`).
- Encryption came before the compiler, so that Carapace works online.
- NixOS is out. Needle and Lantern come back after the clean-up, one feature at a time.

## How he works

- Doesn't read code: explain in plain words, short. Asks to be asked before anything new is built: list it, wait for a yes.
- Speaks his messages: "column" = Golem, "carapace scavenger" = Carapace.
- Never ask for the GitHub token in a chat. It's in `token.txt` on the pendrive.
- If a chat gets too long: say "I'm tired" and give a starter message for the next one.

## How to work here

- **No chat publishes except KEEPER** (his words, 23 Dec, 20:06). Every other chat pushes only to its own branch, never code to `main`, and never runs the action "Build Golem 6". The next line is for KEEPER only.
- Change the scripts, raise `VERSION` in `golem.c` and/or `needle.c` (whichever changed), run `python3 test/quick.py`. Then push to `main` and run the
  action "Build Golem 6": it publishes a release, and the branch `ready`, which is what `update` fetches. Tick "long" for the long tests.
- `golem6/tasks` tasks run on his laptop without him saying yes. Only put there what he'd be fine with, and say in the chat what you put.
- A task for the laptop: a text file in golem-reports, `golem6/tasks/DATE_name.txt`, one Golem command on each line. The answer
  comes back as `golem6/DATE_TIME.txt`, with the screen as `DATE_TIME.png`.

## Lantern (23 Dec, 15:36: he wants to start on it now, and leave the editor; his idea: sand as pixels, lighter)

- Old Lantern to copy from: `old/golem5/mask/lantern` (newest; `src/draw/sand.c` = how the grains move, `configs/golem5.conf` = menu and settings).
- Its sand ran on the graphics chip (OpenGL). Ours: each grain a pixel, moved by the processor in whole numbers, into the firmware's picture memory.
- **Lantern 1** (his yes, 15:40): `lantern.c`, `lantern/`. A program of its own like Needle, opened by typing `lantern`. Pixel sand that falls, piles up
  and forms the words (24,000 grains, 2 by 2 pixels each, 30 pictures a second, rests after 20 seconds), the letters of Caladea as dots, and
  the menu: NEEDLE, FILES, SYSTEM, INFO, POWER. His wish: update, task, check, report, photo, log and internet belong in this menu (SYSTEM),
  not in Needle's. To add a word: a row in `lantern/menu.c`. The sand's memory is kept by Golem while Lantern is closed for a moment.
  It writes how fast it is to `lantern/speed.txt`, which goes to golem-reports after an update.
- **Lantern 2** ("complete lantern", 15:59): settings (LOOK, SYSTEM, ABOUT; the look is kept per screen size in `lantern/look-WxH.txt`), the menu as
  a text file (`lantern/lantern.txt`, with a built-in one in `lantern/menu.c`), own keys, the lamp and a ring of light, the paper face (key b),
  movement still / light / full / automatic, the picture at the right (moon, or `lantern/picture.bmp`), the idle screen.
- Played on the real Dell 16:19 (played by a task, with photos): opening, both menus, the settings, the moon, 30 pictures a second with 24,000
  grains. Not tried there yet: the idle screen, the paper face, his own menu file, his own picture, the file manager and extensions.
- Learned from the Dell: its firmware's timer rings only 18 times a second, so Lantern has its own stopwatch (rdtsc). And **he didn't see the
  sand** in Lantern 1 to 3, though photos that read the screen's memory showed it: what we wrote there stayed in the processor's cache. Since
  Lantern 4 the picture goes through the firmware (Blt), and photos ask the firmware too. His eyes decide, not the photo.
- **Lantern 5** (23 Dec, 16:46, his words: "remove this constant sand from the bottom ... remove the bottom bar itself completely", the text lines stay,
  and the sand must move as in Gather, he sent the page): no heap, nothing falls. `lantern/sand.c` is new: the stir, the drift past a wavering line, and
  the flight (hit, hang, drawn in), with Gather's own numbers, in whole numbers. Grains are one dot now (before 2 by 2) and pure white or not there;
  up to 60,000. The line goes through the picture, so the words stay readable. The lamp is dust. The moon stays: he said no to the longer list of
  16:35 (black sea and sun, own small letters), and asked to look at the earlier Lanterns first. Don't build those without asking again.
- **Lantern 6** (16:59: "Drift, black and white, and the lamp"): the firmware's text is made pure black or white too (`pure_text`), the paper is pure white, and
  the lamp lights the grains near it. And: "don't waste time on pretend pc, use the real one": compile it both ways, publish, and test with `play`.
- **Lantern 7** (17:07: "Don't stop for anything until lantern is complete", and 17:09: "use inspiration from that Gather page, it does look pretty, ours doesn't yet"):
  - even grains instead of random ones (`picture_dots`, `even`), smooth letters (`glyph`), and Gather's brackets, hairlines and ruler (`lantern/marks.c`)
  - the search bar, whose cursor becomes a needle with the thread through its eye (`lantern/search.c`): Space opens it; it finds words, settings, commands,
    info pages and texts, and runs any command
  - EYE, "where is my eye" (`lantern/eye.c`): reads all scripts, and shows as strings what uses what; Enter opens the script. This is the first half of goal 5
    (scripts and functions between scripts; not yet: names, renames, the record)
  - the spider alert, and the one leg for small things (`lantern/spider.c`); who brings what: `news()` in `lantern/start.c`
  - black and white change places for a moment when Golem gets online (`turn`); INFO pages in Lantern (`lantern/info.c`)
  - from his old config file: drift off/gentle/normal/strong, dust, flight speed, lamp soft/bright, ring, diamond
  - Golem 15: after about 5 minutes without a key in Needle, Lantern comes back (switch: SETTINGS, SYSTEM; the note is `golem\stay`)
- **Audit against his old config** (`old/golem5/mask/lantern/configs/golem5.conf` and the Dell's; asked 23 Dec 16:59), at Lantern 11:
  - the same or better: words and menus in a text file, own keys, SETTINGS, GUIDES (now INFO), POWER, face, movement, drift, dust, flight speed, lamp, ring, diamond, picture (moon, own, none),
    idle blow-away, waking (gather), `alert TEXT`, flip, ring, a notice, alert colour (only black and white)
  - other than before: CONTINUE and CLOSE (Golem has no windows: Esc goes to Needle), LOG OUT (no users), BACK words (Esc), text size and font (one), the back key (Esc and Backspace)
  - not there, needs drivers of our own: SLEEP, sound and its keys, brightness and its keys, Wi-Fi, Bluetooth, battery, power modes, menu sounds, the Windows key
  - not there, not made: ROOMS (Mantle of Lies), pictures made by a script (`picture run`), `watch` and `every` events, words in the corners, live rows made by a command, night light
  - Proven on the Dell: every page, the spider called by `alert`, white face, idle blow-away, 25 pictures a second. Not yet seen there: the spider coming by itself with an update,
    the black-and-white switch when getting online, and the return to Lantern after 5 minutes in Needle.
- **Lantern 17, Golem 23** (his yes 18:30, to a list of three, after a designer audit: "it fails to be a good game menu"):
  - **It's the first screen.** Golem starts in Lantern; the start-up text only comes, as a page, if something went wrong. Esc in the main menu stays. NEEDLE goes to Needle;
    there Esc goes back to Lantern and Ctrl+E opens Needle's menu (also the command `menu`).
  - **Pages** (`lantern/page.c`, `page_begin` in `golem/screen.c`, `lantern_round` in `golem/open.c`): what a command shows is collected and shown inside Lantern. Yes or no is
    asked there too (`page_yes`; y or n). Tasks and updates that come by themselves leave Lantern's picture and write one line at the bottom. If a command needs you at the keys
    (`key()`, for example the token), the page goes and it's the plain screen as before (`page_drop`). A Lantern older than 17 gets everything on the plain screen (DESK_KNOWS).
  - **Any letter begins the search.** `key` lines in lantern.txt do nothing any more. For `play`: letters on the menu go into the search bar, so `<enter>` is needed.
  - "a new Needle opened" is now reported when he goes to Needle, not right after the update, because the screen stays in Lantern.
- **Lantern 19** (his yes 19:47): the rest of the audit. The word you're on is big, the others half as big (`word_small`, `words_move`), its explanation stands under it, and at the right
  is a look at it (`lantern/peek.c`: log, health, files, other menus, settings, info) or the moon. SETTINGS, INFO and command pages have the same layout. Texts in the middle of the sand have a
  place of their own (`keep_set` in `lantern/words.c`): always go through it, or the sand wipes them out. SYSTEM left SETTINGS. A page forms in half a second, the words blow away after a
  minute, SHUT DOWN and RESTART ask (in `play`: `<enter>y`). EYE still looks like another program: not touched.
- **The letter spider brings the alerts** (on the branch `looks`, not published; 20:05: "I want the spider I just showed u. Leave out the eye"): the alert is the letter spider of the program Spider, the same scripts (`spider/maths, marks, body,
  shape, picture`; what they need from Lantern is in `lantern/ground.c`). It writes the words while it walks along, sits under them, and takes them away on its way back. The one leg for small
  things is made of letters too. Texts step aside meanwhile; an alert waits while he reads a page or types. The sand one is kept in `old/lantern-sand-spider`. Typing spider opens the program
  first; it follows Lantern's black or white. EYE was offered the same layout as Lantern: he said leave it out.
- **Play safely**: he may be on any page. Begin a play with `<back><back><back>`: that is the main menu from everywhere and changes nothing. (Lantern 5's first test pressed
  Enter on his settings page and switched his lamp off.) And a task runs BEFORE an update: wait until `info pc` says the new version.
- Not there, because it needs drivers of our own: sound, Wi-Fi, brightness, battery, touchpad. Not there because there's nothing to show
  yet: rooms, windows of other programs. Guides are Needle's info pages.

## Eye (23 Dec, 17:08: "U have my yes, dont stop"): Where is my eye, first part

- The fourth program: `eye.c`, `eye/`, opened by typing `eye` (or Needle's menu). It only looks, it changes nothing. Made in a chat of its own, next to the one for Lantern and Needle.
- **The ears** (`golem/ears.c`, in every program and extension): one piece of memory, found through the firmware's list, where files.c, internet.c, github.c, open.c and
  commands.c write who did what with what, how many bytes, when. Repeats are counted, not written twice. Never what is inside a file, never the token.
  `golem/diary.c` keeps it in `eye/record.txt` (about every ten minutes, and before a restart), 1 MB at most with `record-before.txt`.
- **LIVE:** the ring in the look of pretty-events (his wish), pure black and white, own small letters (Spleen 8x16, BSD). It first plays what happened last. While Eye is open no
  other program runs, so it is live only in this way: Eye closes when Golem looks on GitHub, and what happened then flies when it opens again.
- **STRINGS:** all scripts are read (also extensions): who uses a name, what it uses, what breaks without it, the words written about it. F2 opens it in Needle.
- **FILES:** whose each file is (by folder, by the code, by who wrote it, or NOBODY), who touched it last, which code names it.
- Not heard: something that asks the firmware directly instead of using Golem's scripts (that needs rooms: he said "after a while"), and only looking if a file is there.
- **Proven on the real Dell 17:36** (task d-eye1, with photos): updated itself, all three pages.
- **One eye** (23 Dec, 17:46: "Have best features, with best prettyness"): Lantern's sand eye was prettier, this one did more. Eye 2 is both: `eye/gaze.c` puts the living eye on
  every page (it looks at who talks, or at your row; blinks; flies from page to page; sleeps after 25 seconds without a key). All strings go through its pupil. EYE in Lantern's
  menu (and key e) now runs the command `eye`. `lantern/eye.c` is still there, reached only with `@eye` in a menu file of his own; ask him before it goes.
- **Eye 2 proven on the real Dell 17:56** (task g-eye2), opened from Lantern's menu and back; "With" (17:53) is his yes to the living eye. Small thing left: on STRINGS golem.c says "it uses 0", it should show the scripts it lists.
- **Eye 3, Golem 19, Needle 11, Lantern 13** (his yes 17:58, "Publish it" 18:24, after the other chat had put everything back at 18:23):
  - **Another name** (`eye/rename.c`): Ctrl+R on STRINGS. Shows every place, and after y changes all of them, in all programs and extensions. It first builds every program in memory
    with the new name; the old scripts go to a folder in `mine`; u undoes it. Not for scripts and files (that's the file manager), nor for names the PC, update or Needle look for.
  - **What hangs on it** (`needle/hangs.c`): before a delete, move or rename the file manager lists it. It uses Eye's map (`eye/room.c`, `eye/code.c`), so those are in Needle too.
  - After a rename the scripts are his own work: updates wait until he types update, and an update brings the old name back.
- **HEALTH** (his yes 23 Dec, 18:37; Golem 20, Needle 12, Lantern 14, Eye 4): the command `health` (`carapace/health.c`) tests processor, memory, pendrive, the disk's own record (SMART, only
  read), internet and Golem itself, writes `eye/health.txt`, sends it to golem-reports, and opens Eye's pages THIS PC and DRIVERS (`eye/health.c`). DRIVERS says who runs each part: Golem,
  the firmware, or nobody yet, with what a driver needs and how hard it is. It adds no drivers. In Lantern: HEALTH, key h. In a task, `health` puts everything into the report.
  **Proven on the real Dell 19:27** (task h-health): all six parts fine; 3584 MB of memory tested in 13 seconds; the disk (SanDisk X400) told its record. Found: the processor works at only
  1094 MHz, though Intel says the N3350 can go up to 2.4 GHz: the firmware leaves that off. Not changed, ask him first.
- **The branch `speed` is published since Golem 29** (his words, 23 Dec, 21:49: "U have my yes to everuthing except final install"; on the Dell: 2288 MHz). Before that it was: waiting on the branch `speed`, not published (his words, 23 Dec, 19:47: push it, don't publish it, to look at later): the processor's faster mode (`golem/speed.c`; the Dell works at 1094 MHz,
  Intel says up to 2.4 GHz), with a watch on its heat and the commands `speed`, `speed off`, `speed on`. The safety net was tried on a pretend PC, the faster mode itself never on a real one.
  Don't merge that branch into `main` before he says so: what is on `main` goes out with the next publish.
- **Next here, ask first:** which driver comes first (he picks from the DRIVERS page); a small live line in Lantern.

## Spider (23 Dec, 18:36: "I need this exact ... our language, without graphics, exact")

- The fifth program: `spider.c`, `spider/`, opened by typing `spider`. A copy of github.com/Deathmetal-1/crimson-ascii-spider (MIT; its licence is in `spider.c` and must stay) in
  our small C, in whole numbers. "Our language" = Golem's C, not Jijha. "Without graphics" = no graphics chip and no library. 18:38: "black and white only", so no colour themes.
- Compared with the original, the same pointer for 10 seconds: the body is never more than 0.03 dots off, and 95.5% of all letters are the same.
- Other than the original: the pointer goes with W A S D (no mouse yet), no sound (no driver yet), a black screen of its own, messages at the top (the dent), fading = losing dots.
- Its state waits on the desk (`DESK_SPIDER`, 6000) while Golem looks on GitHub. Lantern's sand spider was another one, until then.
- Learned: a number in an `enum` may not be bigger than 31 bits. GitHub's compiler cuts it off, Golem's own doesn't.
- Tried on a pretend PC (62 pictures a second), built there by Golem's own compiler too. Not yet seen on the Dell: `spider/speed.txt` comes with the report.

- **A bare notepad**: `needle/editor.c` types, deletes and moves. Saving, undo, find and line numbers are extensions, in `needle/own/`. They travel behind
  Needle (the compiler stops before them: `own_mark`), are copied to `extensions\`, built on the laptop, and switched on. A newer one replaces his only if he left it as it came
  (`extensions\given\` remembers that). He changes the copy, never `needle/own/`.
- **Extensions that stay** (`needle/live.c`): loaded while a text is open, called with a note at the moments they name (`needle/extend.c`: open key line bar save
  leave change; before, after, instead). A script's first lines are its "head" (`needle/heads.c`): touches, needs, key, setting, info. Menu, settings, info and clash rules
  are all made from them.
- **One place** (`needle/place.c`): Menu, Extensions, Settings, Info; Esc on the command screen, Ctrl+E or F4 in a text. Settings: `extensions\settings.txt`; what failed: `failed.txt`.
- **No clashes**: a key belongs to one; only one does a thing "instead"; needs are switched on along with it; the order can be changed; text changed without saying so is put back.
- **Needle 10** (his "Do so", 17:47): redo, replace, select (mark, copy, cut, paste), autosave (10 seconds without a key), versions (folder `versions\`, Ctrl+O). New for all extensions:
  the moment `tick`, `mark` (letters turned round), `peek` (show another text while asking). 17:54: "Make the other extentions as well": all of the list below.
- **One that hangs**: a timer notices it after about 10 seconds, keeps the text in `mine\`, restarts, and it's off (`live_watch`).
- A touch may never wait for a key itself: it asks (`ask_words`, `ask_key`), and the answer comes with WHEN_ANSWER.
- **On the real Dell** (17:41, played by a task, with photos): undo, save, find, the four tabs, check all (4 on, 0 clashes). Not tried there: a key clash, one that hangs, F keys. In a task,
  Ctrl with a letter is written as its own sign (Ctrl+Z is byte 26).
- **Several chats at once:** fetch `main` right before publishing, merge, and look whether an action is running. Version numbers: take the next free one.
- **Needle 13** (17:54 "Make the other extentions as well", 18:25 "If everything is well publish it"): 23 more, 32 in all: words, lines, goto, wrap, count, reopen, pairs, brackets,
  colours, tidy, builder, functions, fold, beside, tree, texts, start, writing, search, compare, again, todo, sums. Each says in its first lines what it does. New for all extensions:
  the moments close, look, left and right; `ask_list`, `please_go` (another text), `please_build`, `press`, and how the text is shown (`wrap`, `hide`, `narrow`, `only_text`).
  "Run any command by name" is the Menu itself: type to search. Starters: a new extension can begin as a copy of any other.
- Every Ctrl letter and most F keys are taken now. Without a key at first (Menu, or Settings): tidy, compare, again, todo, sums (F1 has it), wrap, delete a line.
- On the real Dell (19:28, a task): all 32 built, 32 work, 0 clashes; tree, fold, search in all files, writing mode, start page, sums. Found there: an extra ) (a bracket's
  highlight counted as marked text), and highlights that stayed behind. Both put right in the version after it. F keys: only he can try them.
- Still inside Needle: the command line, files, build. Not possible yet: CRT glass, media, browser, live preview. Ctrl or Shift with arrows: only with another way of asking the firmware for keys.

## Testing on the real Dell: `play` (his wish, 16:05: "give yourself the ability")

A line in a task: `play lantern<enter><wait 3><photo><down><enter><wait 2><photo>`. Golem presses the keys itself, in Needle and Lantern
too, and sends the photos as `golem6/DATE_play-01.png`. All keys: top of `golem/play.c`. Any key he presses stops it; the token file can't be
opened meanwhile; at most 12 photos for each line, and a task line is at most 255 letters. Everything played really happens on his laptop:
never delete, move or change his things with it, and say in the chat what was played. Needs Golem 12: look at the version in his newest
report first, because an older Golem would mark such a task as done without doing it.

## Next: `PLAN.md`

His goals of 23 Dec, 16:20. The direction is decided (16:33); list what will be built and wait for his yes before each goal. Installing stays the last step.

## Lantern: the realm of shadows, and a command bar (his words, 23 Dec)

- The concept of Lantern's look is **shadows**, not space: "Rn it looks more like a space, them the realm of shadows". He said yes to seven points: the lantern (the diamond) is the only light; every word throws a
  shadow, and the shadows swing; words you aren't on are dark shapes with a lit edge; dust only shows in the light; brackets and ruler off; no moon; the spider's shadow comes before the spider. Built: `lantern/shadow.c`.
  Moon and brackets can still be switched on in SETTINGS.
- The floor of sand: approved ("Yes", 21:28).
- **Where the moon was: Eye's round LIVE circle** (ring, ticks, names, web, lights), his words 00:05; an eye without the ring was "ugly". `lantern/gaze.c`.
- **Everything of Lantern goes through `lantern.txt`**, also what you set in SETTINGS (00:08: "Make sure it does"). His file is never written over: if it can't be used, it's put aside as `lantern-old.txt`.
- **A normal text box, no pen or needle** (00:08). Letters typed on any page open it.
- Time, battery and internet are missing from the menu ON PURPOSE (23:56): don't add them, don't call it a fault.
- He loves minimalism and efficiency (00:00). But Eye's numbers and key hints stay: "I didnt mind the number and hints" (00:28).
- The search bar is a command bar, "like how the command line works in minevraft": Tab fills in, up and down bring older lines, short answers stand above it and fade. `lantern.txt` has a line `bar needle` (or `golem`, `search`).
- The sand goes on while Golem works: Lantern stays open and calls Golem, and the firmware's timer lets Lantern draw in between (`golem/open.c`, `lantern_asks`; `lantern/start.c`, "WHILE GOLEM WORKS").
- The spider is wilder, after crimson-ascii-spider (its licence stays in `spider.c`).

## Lantern shows no time, battery or internet (his words, 23 Dec, 23:56)

- On purpose: "This was purposeful: You can't see the time, the battery or the internet anywhere in the menu." Don't add them to the menu, and don't name it as a fault again. "The laptop is yours."
- The eye from "where is my eye" stands where the moon was (`lantern/gaze.c`), his wish of 23:49.

## Asked, not decided

- Graphics and power (asked 14:58). Told him: draw into the firmware's picture memory, no driver for the graphics chip; power from easy to
  hard: processor rest and speed, brightness, battery level (ACPI), sleep. One at a time, he chooses when.

## Known

- On GitHub's computers about 1 in 40 starts of a pretend PC stumbles, mostly before Golem even begins ("failed to load ... Not
  Found" from the pretend firmware). Nearly always the same pendrive starts the next time, and its file system was whole every time. Not
  seen on the Dell. For the test chat to look into.
- The pendrive flashed on 23 Dec doesn't show up in Windows (it's marked as a start-up part). `builder/build.sh` is fixed; it helps from the next flash.
- Phones that tether in another way than RNDIS aren't understood yet (`net` shows which way it is).
- The certificates GitHub uses today end at four trusted names (`golem/encryption.c`). If GitHub ever changes that, a new Golem has to come by pendrive.
- `auto` can't help a new Golem that starts fine but can't get online any more: then he has to choose the one before (any key at the start).

## 24 Dec, 09:48 and 09:52, his words
- "The eye replaced the moon, that is gone. I wamt the eye not the moon": the eye in its circle stands beside Lantern's menu. The moon only comes if he picks it himself in SETTINGS.
- NEEDLE in Lantern is the screen where you type (he calls it the terminal), and not his last text. Esc there brings Lantern.
- **Lantern 34** (10:18: "I would also prefer some decluttering of lantern, and better organising of it", his "Ok" at 10:19 to a list): six words on the first screen, six under SYSTEM, one page of settings, one of info. The menu from before is in `old/lantern-nine-words`. No command went.

## 26 Dec, 12:54: Matsya, the face of his AI

- His words: "He can stay in place of the eye, changeable to it. He is gonna be the face of my AI, to let it give a form and be alive, and have some identity. Make it visually appealing."
- Matsya is Vishnu's first avatar, the fish. Three forms (half man, giant fish, little fish), thirteen feelings, a page in SETTINGS, the word `feel`. `lantern/avatar/`; how it's made: `guides/developer/14-lantern-eye.md`.
- 13:29: the giant should take the whole place, like a character in a game menu, and be scarier. Dance dragons and theyyam were only examples of the feeling: he stays a fish. 13:30: the little fish cuter. Both done (`giant.c`, `fish.c`; the older fish: `old/lantern-side-fish/`).
- 13:35: "thats not how character avatars should look ... how they play them in games, like pubg or cod": a whole body that stands on the floor in the room, big, lit, with weight, not a flat picture in a ring. What he has now is still the flat picture.
- 13:46: "Cant u make it 3d, but in 2d." Done for the half man: he stands in the room, solid, and turns after the pointer (`solid.c`, `body.c`). No ring any more, unless SETTINGS says so.  (Taken back at 13:58, see below.)
- 13:58, after seeing the standing one: "Previous one was nicer. The humanoid one." So the half man is the drawn one again (`man.c`), in the ring. The standing one lies in `old/matsya-standing/`. Don't bring it back unless he asks.
- 15:26, settled: "We need the old horned fish, amd new the cuter little fish, and the humanoid avatar we just settled on." So: `horned.c`, `fish.c`, `man.c`. The frightening giant lies in `old/matsya-giant/`.
- Branch `matsya`, Lantern 62. Tried on a pretend PC only, never on the Dell: how quick he is there has to be measured first (`lantern/speed.txt`).
- Next: the AI in golem-18 calls `matsya_feel`. Nothing there does it yet.

## 26 Dec, afternoon: three words, three faces, two buttons, Bluetooth (branch `three-tabs`)

- His plan (`PLAN-26DEC.md`): the first screen has WHERE IS MY EYE, MANTLE OF LIES and SIMPLE TRICK, each with its own face. Built: `lantern/menu/face.c`, `lantern/avatar/pig.c`.
- 16:54 and 16:59: Matsya and the pig without the circle.
- 17:03, "No, reverse": the left button tells about a thing (its piece of the guide, and what it's connected to in the code), the right one opens it. Built for Lantern, FILES, Eye, the guide and Needle's menu: `needle/guide/buttons.c`, `about.c`. So the right button is not "back" any more: that is Esc alone.
- 17:05, "Put the drift on matya or pig also, if its no too much trouble": both (`lantern/look/blow.c`).
- 17:12, "do bluetooth the same way it is for wifi. Dedicated proper space": the word BLUETOOTH and its page (`lantern/pages/blue.c`).
