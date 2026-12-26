# Stage 4: nicely usable, a deeper file tree, and guides that are really granular

Written 25 Dec 2026, 12:45. He put it in the plan: "another will take it up". He said yes to it being planned. Before building, tell him in short what you'll do, and wait for his yes. Publishing is a yes of its own.

His words: "I did want granular level guides." "Our file tree needs to be more segregated. Thin pieces of code, folders and subfolders." "The developer guides should also link themselves to the code, the same being with the user guides linking themselves to a function, and one loading onto a menu that shows the sections in the guides, by left clicking it, right clicking doing the normal click."

Read first: `KEEPER-NOW.md`, `MUST-STAY.md`, `STAGE-3.md`, `guides/DEVELOPER.md`. Work on a branch of its own.

The order matters: first what he sees and uses (step 0), then the tree, then the guides, because they describe both.

## Step 0. Nicely usable: this comes first

Put in here on 25 Dec, 13:15, his words: "Put this in the plan. In that stages plan, another chat we do all." So one chat does all of stage 4, this step too. **Nothing of it is begun.** It comes before the tree, because the guides describe the result, and because every script moves afterwards. (The order is the audit chat's proposal; he hasn't said otherwise.)

Read: `AUDIT-25DEC.md` (every fault with its number, its script, and how it was seen), `SETTINGS.md` (all settings, and where each stands), the drawings in `audit-25dec/`. He looked at the drawings at 13:09 ("Looks good"); after that the light, the settings and the CRT were redrawn, and he sent all of it here.

**Done so far (25 Dec, 14:30):** 1 (with B8 and U10), 2, 3, T3 for `wifi`, `backup` and looking at `install`, and of 5 the two urgent ones (N1, B3). Published and seen on the Dell: 1 to 3. **4, the settings: done** (Golem 66, Lantern 50; MUST-STAY A10 is changed). **The order from here, his words of 25 Dec, 14:59: 7 (the CRT) comes next, before 5 and 6. As strong as drawing 5. Measure its speed on the Dell first, and send him a photo of it.** Then the rest of 5 (its look), 6, 8.
**7, the CRT: done** (Golem 67 and 68, `drivers/glass.c`; the old extension with its four looks: `old/needle-crt`). **Next: the rest of 5 (the look of the files, drawing 4), then 6 (Needle's menu, drawing 3), then 8.** With 6 the tab NEEDLE in SETTINGS gets a page for each group of extensions (`sets_needle`, `lantern/sets.c`).
**Seen on the Dell with Golem 68** (report `2026-12-25_1606-24`): check fine, `mantle room test` without a NO, `crt try` 17 ms, the typing screen as strong as drawing 5 (`2026-12-25_1603-14_crt.png`).
**5, the look of the files: done** (25 Dec, 18:15; Golem 69, Needle 39): `needle/pins.c`, `files.c`, `shelf.c`, `paint.c`, `panes.c`, `orders.c`. N4 is done there: letters are orders, / searches; left and right only move (N3). `needle/paint.c` and `lantern/letters.c` are in Needle now, so point 6 can draw its big words with them. 
**6, Needle's menu: done** (25 Dec; Lantern 54, Needle 40): `needle/groups.c`, `place.c`, `board.c`, `lamp.c`, with Lantern's own light. X5, T1, and X4 as far as it goes: SETTINGS, tab NEEDLE, has a page for each group and leads there. The word `settings` on the typing screen opens the page NEEDLE of this menu (N2 is still open for it). `test/quick.py` still looks for the old menu from its line "the four tabs" on: it needs new words there. **Next: 8.**
**Not seen on the Dell yet: everything since Golem 68** (it hasn't been heard since 25 Dec, 16:06). When a report says Golem 70, Lantern 55 and Needle 41, move `golem6/later/2026-12-25_l-files-menu.txt` in golem-reports into `golem6/tasks/`. It's silent, changes nothing, and answers the open points about the black screen and the long wait too.
**He asked how a second chat could take a part** (25 Dec, 17:40). The answer he got: point 8 without N2, N5 and X3, then step 1, then the user guide, on a branch `stage-4-b` that never publishes, with a READY line in `notes/chats/STAGE-4-B.md`. **It did so, and its first part is joined** (18:45, `b2e1a13`; Golem 70, Lantern 55, Eye 22): S2, U8, U9, T3, N3 and **step 1** are done. **Its second part is joined too** (19:05, `7ec14e1`): **the user guide of step 4 is done**, 19 chapters in `guides/user/`. Whoever adds a setting, an extension or a key writes it into its chapter in the same update, or `guides.py --look` refuses. **Everything that was asked of the second chat is done, and nothing of it is open: step 2 may begin** when the rest of step 0 is done (look once more whether `stage-4-b` has something newer than `7ec14e1`).
**N2, N5, and what the second chat asked for: done** (25 Dec, 19:15; Golem 71, Lantern 56, Needle 42, Eye 23): `info` and `settings` lead to the same page wherever they're typed (`settings` goes through `open_settings` and `DESK_PLACE`, `golem/open.c`); the three old lines above `help` are gone; EYE and HEALTH have Lantern's letters on top (`eye/heads.c`); a whole line that was copied is pasted as a line of its own, also the last one (`select`); `test/screen.py` works again with it. **X3 (one guide instead of four pages) is done with step 5:** the guide on the Dell takes the place of `needle/info.c`.
**What was left of step 0, as it stood before:** N2, N5, X3; the open points from 4 and 7; and what the second chat asks for:
- `needle_help` (`needle/commands.c`): its three old lines in two columns go; everything in them stands in Golem's `help`, except `info` and `settings`, which have to come in there. Do it together with N2.
- `test/quick.py` (the menu lines) and `test/screen.py` (it stops at `info`, which opens Needle's menu now).
- `select`: copying the last line without a mark, and pasting, puts both into one line, because that line has no end.
- Only to know: no F key and no Ctrl letter is free in Needle. A new Lantern on an older Golem would run a waiting `task` with Lantern open.
- For the Dell, by his hands: Delete on the page WI-FI (then n, so nothing is forgotten), and GO ON, SAVE, THROW AWAY with a room that waits.
**Mended, to be seen on the Dell:** the black screen while a task works (`screen_back`, `golem/open.c`). `keys-ours` beside `keys-trying`: the note stayed because an update restarted the PC before anybody pressed a key; `keys_well` (`drivers/keys.c`) takes it away when the PC is stopped properly. On the Dell the old note still lies there: only he should type `keys again`, because if our driver is dead there, only the power button helps.
**Still open from points 4 and 7, all small** (the first and the fourth are the two above)**:**
- While a task works after pressing keys, the screen is black, with Lantern's white edges and one white line (`2026-12-25_1606-02_crt.png`). `edges_clear` in `lantern_says` only makes them black when Needle comes next; `clear()` in `play_task` (`golem/open.c`) doesn't reach the edges.
- A long wait with the CRT on (100 seconds) isn't proven: he pressed a key in between. Try again.
- A room that draws, with the CRT on (`crt-where all-but-rooms` and `everywhere`), wasn't seen. On the pretend PC here rooms can't start.
- On the Dell lie `golem\keys-ours` AND `golem\keys-trying`: our keyboard driver was kept, and then no key came through it, or the PC was switched off before one did. So it isn't used at the next start. Find out which, before point 8.
- The new settings that change Golem (low battery, sleep after, looking for updates) were only tried on a pretend PC.
Worth knowing: letters on the Dell are thinner than on the pretend PC, so things glow less there. Photos in reports show the clean picture; one with the CRT comes from `crt try` in a task.
Measured on the Dell (15:01, report `2026-12-25_1501-49`): one whole picture 2.65 ms through the firmware (69 before the quick way), 1.25 ms straight into its memory; copying 2595 MB a second; the firmware's clock 18 ticks a second.
Found on the way: after the file manager's menu opened Eye, Esc leads to the typing screen and not back to Lantern. `light 60` still needs the plain screen, on purpose: if the screen goes too dark, ten seconds bring it back.

**For point 4, what was found while reading (25 Dec, 14:40; nothing of it is built):**
- Today: `lantern/settings.c`. A setting of the look is spread over `opt_name`, `opt_words`, `opt_made`, `opt_get`, `opt_put`, `set_row` and `set_change`. The new list has to replace all of these. The page's keys are in `efi_main` (`lantern/start.c`, "---- the settings"), its lines in `panel_draw`, the search takes them in `pool_make` (`lantern/search.c`).
- The PC's settings are not Lantern's: they're small files in `golem\\` that Golem reads (`touch-off`, `speed-off`, `clock-fine`, `picture-off`, `loud`, `light`, `auto-off`, `stay`). So a row needs its kind: a look (lantern.txt), a file that is there or not, a number in a file, a command to run, or another page (Wi-Fi, a room).
- The numbers marked (new) are `enum`s today: `BATTERY_LOW`, `IDLE_FIRST`, `IDLE_AGAIN`, `IDLE_LONG`, `AUTO_AT_START` (Golem); `ANSWER_LONG`, `ANSWER_LINES`, `TIP_ROWS`, `KEYS_KNOWN`, `LEG_LONG`, `P_GOES`, `AIR_NEW`, and the 7500 in `lantern/spider.c` (Lantern). Golem's need a file of their own that Golem reads at the start, for example `golem\\settings.txt`. Highest and lowest values belong in the list.
- Needle's extensions say their settings themselves (`needle/heads.c`: `field`, `set_read`, `set_now`; `needle/place.c`: `set_rows`, `set_do`). Lantern can't read them today. Smallest way: the tab NEEDLE opens Needle's own page until point 6 gives it Lantern's look.
- The light beside the chosen page is what the menu has already: `menu_dots`, `words_move`, `wall_draw`. The tabs on top are new.
- To look at pages with real keys: `test/look.py`, and `test/sheet.py`.

Build in this order, a commit for each:

1. **B8 first:** Lantern came back broken on the Dell, see the audit list. Then the **spider** (B1, B2, U2, U3, U10). Both false alarms were caught on a pretend PC on 25 Dec, 13:36; `audit-25dec/spider-twice.py` does it again, so run it after the mending. `auto_now` in `carapace/auto.c` takes any line that was kept quiet for trouble, also "wifi: joined ...": only real trouble counts. `news` in `lantern/start.c` remembers the news with its time in it: leave out the time. The spider names what failed. Low battery gets the whole spider, small things get words beside the leg.
2. **Eye** (L1, X2, B7). The up to four lines from Eye's page LIVE (`live_step` in `eye/live.c`: who did what, to what, how big, when) under the eye, inside the ring. The long list goes (`live_draw`, `live_low` in `lantern/gaze.c`), into `old/`. Nothing in the lowest 4 lines any more.
3. **Command box** (U1, B4, B5, B6, U5, U6, T2, S1). Drawing 1. The list stays ABOVE the box (his words: "the list was good at top"), but scrolls and shows everything. At the left what the chosen command does, at the right its answer, to scroll. Lantern stays open: his words, "it can just show whats terminal gonna say without closing the lantern". An explanation of its own for each choice. `clock` in the list. `start` gets an empty screen.
4. **Settings** (L3, U4, U7, X4, and the must rule M1). Drawings 2 and 2b, and `SETTINGS.md`. One list in the code, with name, values, how it came, page and words; SETTINGS, the search and `lantern.txt` are made from it. The light is Lantern's own (`lantern/shadow.c`): the diamond beside the chosen page, all other words dark shapes with a lit edge. When it's built, change A10 in `MUST-STAY.md`.
5. **Files** (N1, B3, L4, N4). Drawing 4. First of all: d puts it into the bin, as `delete` does, and Ctrl+E opens the menu there too.
6. **Needle's menu** (X5, T1). Drawing 3: extensions in groups, beside each one its settings, its key, what it needs. Lantern's look, so it's no black screen any more.
7. **CRT** (L2, X1). Drawing 5. ONE look, the old "shadow", flat, nothing bent; the other three go to `old/`. Everywhere, not only on an open text. First measure on the Dell how many pictures a second fading, static and flicker leave: there's no driver for the graphics chip. What's too slow is off when it comes.
8. **The rest of the list:** S2, U8, U9, T3, N2, N3, N5, X3. L5 only if he asks for it.

Still open, ask him or look on the Dell: T4 (`wifi` led him to the terminal; not found on the pretend PC), S3 (is the hanging without internet gone?). The Dell's photos came at 13:38 and are worked into the audit list.

To look at pages on a pretend PC with real keys: QEMU with `-device VGA,xres=1360,yres=768`, and `sendkey` and `screendump` on its monitor. `play` alone isn't enough: it puts the key straight into Golem.

## Step 1. Raise Eye's limits
- `eye/room.c`: SCRIPT_MOST 320, DEF_MOST 8000 (names), TIE_MOST 24000 (strings), ROOM_SIZE 8000000. Raise all together, and give ROOM_MARK a new number.
- `eye/rename.c`, line 20: `new_texts[320]` and `new_sizes[320]` must grow with it.
- On 24 Dec: 225 scripts, 5695 names, 19891 strings in use (his extensions counted too).
- After step 0, this is the only step that changes a program. Everything in step 2 must leave the machine code as it is.

## Step 2. Sort into subfolders, split what's long
How it is now: 199 scripts, nearly all flat (mantle 47, needle 12 + 38 in `own/`, drivers 25, lantern 21, golem 17, eye 14, carapace 11, spider 7). 55 have more than 300 lines, 21 more than 500; the longest: `lantern/start.c` 1117, `mantle/bios.c` 1089, `mantle/door.c` 1088, `golem/encryption.c` 980, `drivers/tongue.c` 939, `needle/compiler.c` 861.

Aim: one job for each script, mostly 100 to 200 lines, not much thinner. A first idea, to be made final with the code in hand:

    lantern/   menu/  look/  eye/  pages/
    drivers/   wifi/  bluetooth/  sound/  usb/  keys/
    mantle/    walls/  chips/  disks/  network/  saves/
    needle/    editor/  compiler/  extensions/
    golem, carapace, eye, spider in the same way

- Code only moves. None is thrown away. Cut a script in its own order, and keep the order of the `#include` lines, so the program stays the same.
- Proof: `builder/keeper/same.sh FOLDER` before and after. All programs the same to the last byte of machine code. One folder at a time, a commit for each.
- Each new script begins with what it's for, as now.

Names of scripts stand in more places than the `#include` lines:
- `needle/extensions.c` 52 to 55 and `eye/code.c` 137 to 139: every extension is built with `golem/tools.c`, `play.c`, `screen.c`, `ears.c`, `files.c` and `needle/extend.c`, by name. If one of them moves or is split, change both. Those are changes to the program: do them apart from the moving.
- `builder/build.sh`, `pack.py`, `pieces.sh`, `tidy.py` (FOLDERS), `guides.py`; many scripts in `test/`; notes in the code that say "see eye/live.c"; `MUST-STAY.md`, both guides.
- `golem/programs.c`, `not_its_own`: a script belongs to the program whose name its path begins with. So the first folder must stay the program's name.

**Trap: old scripts stay on the Dell.** `put_code` (`golem/programs.c`) writes new scripts and makes the folders, at any depth, but never deletes one that is no longer in the list. After the move the old ones would lie beside the new ones. So:
- the ones that are exactly as they came: into the bin; the ones HE changed: kept in `mine\`, and he's told. Never simply deleted.
- the update that brings this is still put in by the OLD Golem, so the new one has to tidy up at its first start, when all scripts are in (the note `halfway` is gone).
- going back to the Golem before must still work. Try it.

## Step 3. Correct the map (`guides/map/`, made by `builder/guides.py`)
Some lines tell about the function beside it. The reason: a note is given to the next function, also when it was written about another one, or is only a headline ("---- Who talks to whom") or a note on numbers. Seen in `gaze.c`: `dial_name`, `dial_hear`, `dial_cut` (has the note of `dial_record`); also `edge_clear`, `text_over`, `lamp_start`.
- Mend the notes in the code, so each function has its own right above it. Let `guides.py --look` refuse a headline, or a note that begins with the name of another function.
- Then read all of the map once against the code. A program can't judge if a line is true.

## Step 4. Both guides, granular
Now `USER.md` (303 lines) names everything, but mostly with one line each. `DEVELOPER.md` (254 lines) is an overview; Lantern has about ten lines.
- **User:** every command, every page, every extension, every key and setting: what it does, how to use it step by step, an example, what can go wrong and what to do then. Try each example on a pretend PC.
- **Developer:** every script: its job, how it works, what calls it and what it calls, what it keeps in memory and on the disk, what breaks if it's changed, how to try it. For Lantern also: how `lantern.txt` is read, and how the eye is made.
- Plain, short words, as he reads them. In parts, one file for each chapter, so the menu of sections (step 5) is easy.

## Step 5. The guides on the Dell, linked
- `update` brings the folder `guides/` too (it doesn't now).
- A guide opens on a menu of its sections. Left click on a section or a link follows it: from the developer guide to the script and the place in it, from the user guide to the function itself (`health` opens HEALTH). Right click does what a normal click does now: it puts the cursor there. (My reading of his words. He was told, and hasn't said it's wrong; ask once more before building.)
- Proposed to him, not answered: a link holds the NAME of a function, not a line number, because lines move; and a key (Enter) follows links too, since all of Golem works without a mouse (MUST-STAY B8).
- `guides.py --look` should refuse a link that leads nowhere.

## Where the steps stand (25 Dec, 21:00)

- **Step 0: done.** **Step 1: done.**
- **Step 2, the tree: done** (Golem 72). Where each script went: `TREE.md`. The longest has about 350 lines, most 100 to 250. Old scripts on the Dell go into `bin\\old-scripts` at the first start, changed ones into `mine` (`carapace/updates/old.c`). Tried on a pretend PC: update from 71 and from the Dell's 68 to 72, a changed script, a script of his own, the Golem before on the new tree, and `build` of all six. Found on the way: `golem/pointer.c` never reached the Dell, so `build needle` couldn't work there. It lies in `drivers/pointer/` now, and `guides.py --look` refuses such a gap.
- **Step 3, the map: done.** One page for each subfolder. For each script: how it works, which programs have it, what it uses, who uses it, which files, what it keeps. A note counts for a piece only if it's really about it; about 340 were missing or stood at the wrong one, and were written. Those that begin with the piece's own name were not read again one by one.
- **Step 4: done.** User guide 19 chapters, developer guide 25 (`guides/developer/`). Every script has its line "what breaks, how to try it", and `--look` refuses without it. Chapter 2 is the language; each point was asked of the compiler (`test/lang.py`).
- **Step 5, the guides on the Dell: done** (25 Dec, 23:00; Golem 73, Needle 44): `needle/guide/`, `golem/code/guides.c`, `carapace/updates/guides.c`, `builder/guidepack.py`, `test/guide.py`. X3 too: Needle's short pages and Lantern's page INFO are in `old/info-pages/`. Of "nothing without the guides" all four gaps are closed: each script named, chapter 26 "every file", Golem refuses an update that isn't in its guides, `build` and switching on refuse a script without a first line. **Seen on the Dell, 26 Dec, 09:48** (`2026-12-26_0948-*`). Left for step 6: a name changed by Eye has to change in `guides\guides.txt` too. What it was planned like: Ideas from this chat: put all guides into one packed file on the branch `ready`, with a 7th line in `fingerprint.txt` (older Golems only read six, so it does no harm). `builder/build.sh` puts the folder into the image too. The guide takes the place of `needle/menu/info.c` and of Lantern's page INFO (X3: one guide), and gets a word of its own, `guide`. A link holds the NAME of a function, and Enter follows it too.
- **Step 6, Eye (his words, 25 Dec, 19:57 to 20:16: "add this to your plan", "Read it again, chapter 7 is new", "U have all my yes"):** `EYE-REPORT.md`, with `EYE-AUDIT.md`. In this order: the guard (`test/eye.py`) with R1 (being there is enough) and R2 (a script says at its top which others it uses; Eye, Needle and the compiler read the same line); then R4 (one kind of list that grows, does A and B); then the nine faults, each with its line in the guard; then R6 inside Eye. R3 and R5 wait; R5 is measured on the Dell first. File names in the report are those from before the tree: `TREE.md`.

  **Done, 26 Dec, 00:05 (Eye 26, Golem 74):**
  - The guard `test/eye.py`, in `publish.sh`: 12 points. Eye's own code runs on Linux and says exactly the same strings as clang (71,280 in the six programs, danger mode and 38 extensions).
  - R1: every `.c` file that's there is read; one that nothing leads to "belongs to nothing". R2: one line `// scripts:` for Eye, Needle and the compiler (`uses_line`, `golem/code/scripts.c`); `needle/extend.c` has one now. The programs keep their lists (`golem.c`), because the order counts.
  - R4: `list_fit` in `golem/tools.c`. Eye's room, the lists of its pages and of a rename grow. The ring on LIVE keeps 44 places on purpose, with "others" for each kind.
  - The nine faults: all mended, each with a line in the guard or tried on a pretend PC (1 on 640x480; 4 old against new, 90 seconds; the token isn't in the record).
  - R6 inside Eye: `guides.py --look` refuses a function in `eye/` whose note doesn't name it.
  - Names: scripts too (Ctrl+R on a script), danger mode and bigspider, the guides with their links and fingerprint (`eye/rename/guides.c`, `guides\\from`), a report for KEEPER. **Left out on purpose, he was told (25 Dec, 23:35):** files in which Golem keeps something (`golem\\settings.txt`): after an update they'd seem to be gone.
  **Done, 26 Dec, morning (Golem 75):**
  - **R6 everywhere:** 188 functions outside of Eye had a note that didn't name them; all do now, and `guides.py --look` refuses one that doesn't.
  - **R5, as a test only:** `test/minus.py` builds the six programs with clang's check after every minus, types every command, walks through the pages, runs rooms, and tells each place that goes below zero where nobody meant it. Nothing of it is in what the Dell gets, so there was nothing to measure there. One real fault was found: `part_place` (`carapace/disk/parts.c`) took every block for a good place when Golem doesn't run from a pendrive. Only looking used it then; writing has a check of its own (`carapace/disk/sectors.c`).
  - **R3, as a check instead of a map:** Golem's own compiler writes down what it looks up while it builds (`test/eye/ours.py`, only here), and `test/eye.py` compares: Eye, clang and our compiler see the same 71,731 strings. So the compiler doesn't have to make the map on the Dell: Eye reads all the code there in about a second (seen in its record: 09:38:24 opened, 09:38:25 read), and building all six would take longer each time.
  - **Eye 26 seen on the Dell** (`2026-12-26_0949-*`): LIVE, STRINGS, FILES are right. Mended in 27: white Lantern left a white frame around Eye's empty lowest lines.
  - Before: R3, R5 and R6 were left. A script that got another name, `build`, and a restart: tried on a pretend PC. Not tried: an update over such a name.

**His words, 25 Dec, 21:10,** both go into steps 5 and 6: "the code name feature, that lets you change the name of a code somewhere, and it gets changed everywhere" and "make sure that its impossible for code or file gets on the system without being on the guides".

- **Names (step 6).** Eye has it: STRINGS, Ctrl+R (`eye/rename/`). It changes functions, shared variables and enum names in all scripts and their notes, and tries the build first. Missing: (1) names of scripts and other files: today it refuses and sends you to the file manager, which only shows what hangs on the file. It has to change the `#include` lines, notes, `// scripts:` lines and texts in the code; (2) `bigspider` and danger mode (R2); (3) the guides: their chapters and links have to change along, once they lie on the Dell (step 5). A name changed on the Dell is his own change: a later update would bring the old name back. So it needs a way into the repo (a report with old and new name, that KEEPER takes over). An open question of building, not of his yes.
- **Nothing without the guides (step 5 and 6).** What `guides.py --look` refuses already: a script in no list, a piece without a note, a script without its line in the developer's guide, a command, setting, extension or key that isn't in the user's guide. Gaps: (1) `drivers/keys/*.c` in a chapter counts for scripts that come later too: name each one; (2) files that aren't code: what lies in the repo beside scripts (makers' files, assembler), and every file that Golem writes on the pendrive (`golem\\tidied`): a chapter "every file", checked against the names in the code; (3) somebody pushes to `ready` without `publish.sh`: Golem itself has to look at an update before it puts it in, the guides come along in the same package, and what isn't in them is refused; (4) what he makes on the laptop: `build` and switching on an extension refuse a script without a first line that says what it's for, and the guide's menu shows it by itself, under "yours", out of these lines. His own texts are not meant.

## At the end
The must rule as always: `guides.py --look` OK, go through `MUST-STAY.md`, tests once at the end, his yes, `publish.sh`. Then take the points out of `REMAINING.md`.
