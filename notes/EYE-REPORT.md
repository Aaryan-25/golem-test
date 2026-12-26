# Eye: make it right, and keep it right

For the chat that works on Golem 6 (Stage 4, or whoever is KEEPER). From the golem-18 chat, 25 December 2026, evening.
Checked against **Golem 71, Eye 23** (`main` at `6350315`). You need nothing from the other chat to use this.

**His words:** "Not repair, but something that's permanent. How can it be done." Then he asked for this report, to give to you.
**His yes:** he hasn't said yes to building this yet. Tell him in short what you'll do, and go by what he has agreed with you.

## 1. In short

Eye was audited: does it do what it claims? Mostly yes. But it was wrong in some places **without saying so**. Four changes keep that from coming back:

| | Change | State |
|---|---|---|
| A | Lists that grow by themselves | open (the lists are bigger since Golem 70, but still have a fixed size) |
| B | Eye never stays silent when something is missing | open |
| C | No list of scripts written by hand | open |
| D | A guard at every build: if Eye tells something false, the build stops | open, **the most important one** |

Then there are nine smaller faults to mend once (chapter 4). The guard only keeps away what it checks, so each of them needs a line in it.

**Chapter 7 goes deeper:** six rules in the compiler, and in how scripts are used, that make whole kinds of mistakes impossible.

## 2. What you have mended already

In Golem 69 the list of strings was full: 28,490 strings for 24,000 places. About 950 names said "Nothing in the code uses this", and that was false. The delete warning was too low for 49 of 208 scripts.

Your step 1 (`f40b1de`) ended that. Counted again for Golem 71, with all 38 given extensions:

| | Used | Room |
|---|---|---|
| scripts | 289 | 800 |
| code | 3,045,179 | 5,000,000 |
| names | 7,896 | 16,000 |
| strings | 28,978 | 60,000 |

The delete warning now gives the same answers as with endless room. One note in `eye/room.c` says "about 230, 3 million, 5800 and 20000". The real numbers are the ones above. The difference is probably the extensions and their copies in `extensions/given`.

## 3. The four changes

### A. Lists that grow by themselves
**Why:** a bigger number only moves the day it happens again. Step 2 splits the scripts, so the lists will fill up faster.

**How, the simplest way I see:**
1. `SCRIPT_MOST`, `CODE_MOST`, `DEF_MOST`, `TIE_MOST`, `HASHES` become numbers kept at the start of the room, not `enum`s.
2. When a list is full while reading: remember which one, stop, make it twice as big, take a new room, and read again.
3. If the PC has no memory left, go on with what fits, and count what's missing (B).

**Look out for:**
- Needle uses the same room (`needle/hangs.c`), so both programs have to read the sizes from the room itself. `ROOM_MARK` has to change.
- `new_texts[800]` and `new_sizes[800]` in `eye/rename.c` have to come from `take()` too.
- `EXT_WORDS` in `eye/code.c` (384 extensions) is a limit of the same kind.

### B. Never silent
**Why:** `tie()` in `eye/code.c` still says `if (tie_count >= TIE_MOST) return;` and tells nobody. The same goes for file names when the list of names is full.

**How:**
1. Whatever is dropped raises `code_missing`.
2. If `code_missing` isn't 0, STRINGS shows one line: "I couldn't read everything".
3. Then "Nothing in the code uses this" is never shown, and the delete warning says that it may be too low.

Renaming already refuses when `code_missing` isn't 0. Keep that.

### C. No list written by hand
**Why:** four scripts are never read, or only half:

| Script | Why |
|---|---|
| `danger.c`, `mantle/danger.c`, `mantle/nodoor.c` | `danger.c` isn't one of the six programs, so its scripts aren't followed |
| `extensions/bigspider.c` | It names its scripts in a line `// scripts: ...`. `add_extension()` doesn't read that line, but has a fixed list |

So a rename misses them. Tried with Golem 71: `draw_start` got a new name, and bigspider kept the old one. The page still says that extensions were changed too.

**How:** read every `.c` file that's there (R1 in chapter 7), follow every main list, `danger.c` too, and read the `// scripts:` line of an extension. If a script is on the pendrive and nothing leads to it, show it as "belongs to nothing", so it's seen.

**This touches your step 2:** the same fixed list stands in `needle/extensions.c`. If both read it from one place, moving scripts can't break it.

### D. The guard
**Why:** A, B and C are right on the day they're built. Only a check at every build keeps them right.

**How:** one script, for example `test/eye.py`, that runs before every publish. If one line is false, it stops.

| Check | How |
|---|---|
| The map is true | Compile Eye's own scripts on Linux with a few small stand-ins for `ask`, `open` and `read_file`, let them read the whole tree, and compare the strings with clang's. In Golem 69 this gave 27,603 right and 12 missed, all of them bigspider's |
| Nothing is missing | `code_missing` is 0, and every `.c` file is in the map |
| Rename | Give `read_file` and `draw_start` other names in a copy. The old names must be gone everywhere, bigspider and danger too |
| Midnight | Something heard at 23:59, looked at 00:01: "last hour" still counts it |
| A full ring | 60 different names: nobody gets what another one did |
| A small screen | FILES at 640x480 opens and doesn't crash |
| The other faults of chapter 4 | One line for each, added when it's mended: 4 (Eye isn't counted when it comes back), 5 (100 and 900 bytes make 1,000), 6 (the folder's name can be read), 7 (no name shows a note that begins with another name), 8 (the bright row and the middle show the same name), 9 (his text is his) |
| The token | A false token is typed: it isn't in `eye\record.txt` |

Most of it runs on Linux and should be quick. The small screen, the token and faults 4, 6 and 8 need the pretend PC, so put those with the other tests there: he wants few tests, in groups, at the end.

## 4. Nine faults to mend once

These were found in Golem 69. **The code of all nine is the same in Golem 71.** "Seen" means it happened on the pretend PC; "read" means only read in the code.

| # | Fault | Where | A way to mend it | |
|---|---|---|---|---|
| 1 | FILES crashes the PC when the screen is 640 wide. The Dell has 1366, so it isn't hit | `files_draw()`, `eye/files.c`: `most - 56` goes below zero | A smallest width | seen |
| 2 | More than 44 names on LIVE: everybody new is counted as the last one. One that did 1 thing got 521 | `ring_find()`, `eye/heard.c` | A place called "others" | seen |
| 3 | LAST HOUR starts again at midnight: from 226 to 3 | `sums()`, `eye/heard.c` | Count over the day's edge | seen |
| 4 | "golem opened eye" goes up about every 30 seconds while nobody does anything | `golem/open.c`, where `ear_open` is called | Don't write it down when Eye only comes back from the look on GitHub | seen |
| 5 | NET IN and NET OUT count only GitHub, not the rooms. And if something is fetched twice, the last size counts for both | `ear()`, `golem/ears.c`; `sums()` | Add the sizes up. Write down the rooms' traffic, or say "GITHUB" | read |
| 6 | After a power cut in the middle of a rename, the picture of the eye covers part of the folder's name. And it's told only once | `rename_draw()`, `rename_cut()`, `eye/rename.c` | Narrower text. Keep the note until the names are whole again | seen |
| 7 | About 356 of 6,881 names seem to show the words of another piece. Example: `wish_empty` shows those of `lines_empty` | `comment_of()`, `eye/code.c`, and some notes | A note that begins with another name isn't shown as this one's | counted |
| 8 | After a script has changed, the bright row in STRINGS stays on the old name, while the middle shows another | `eye_recall()`, `eye/start.c` | Go to the first row | seen |
| 9 | His own texts belong to "save" or "copy", the command that wrote them | `whose()`, `eye/owners.c` | Call them his | seen |

## 5. What works, so leave it

Showing every place before a rename, nothing changing before y, undo, refusing names that are taken, keeping the old scripts, "who touched it last", F2 to the right line, and never writing down a token or what's in a file. All of it was tried.

## 6. The order

1. **C before step 2 (the tree) or together with it,** because step 2 moves the scripts that are named by hand.
2. **B and A.**
3. **The nine faults.**
4. **D.** Its first check, the map, is worth having before step 2: it shows at once if moving scripts broke something.

The names of files here are those of today. After step 2, look for the functions.

His must rules count here too: tidy the code, comment its logic, bring both guides up to date, and make a setting of what can be one.

Not checked: anything on the real Dell.

## 7. Rules built into Golem itself

He asked (25 Dec, 20:00): "Can something be built in the language itself, or way we use the files or scripts itself, that this can never go amiss", and whether being there alone can be enough for Eye to notice a script. Yes to both. These six rules go deeper than chapter 3: they make a whole kind of mistake impossible, where the guard only finds it. **None of it is built, and nothing here has been tried.** He said yes to writing them down, not yet to building them.

| | Rule | Replaces |
|---|---|---|
| R1 | Being there is enough to be noticed | the hand-written lists, for Eye (C) |
| R2 | Each script says at its top which scripts it uses | the fixed lists in `add_extension()` and `needle/extensions.c` (C) |
| R3 | The compiler makes the map | Eye's own reading of the code |
| R4 | One kind of list for all of Golem, that grows | fixed sizes (A), silence (B), the 44 names |
| R5 | A sum that goes below zero is caught | crashes like FILES on a small screen |
| R6 | A note must name its piece | part of the wrong explanations (fault 7) |

**R1. Being there is enough.** Eye does this for `extensions/` already. Do it for all folders: every `.c` file is read, whether a list names it or not. Being there tells Eye that a script exists, and what's in it. It doesn't tell which program it belongs to: `golem/tools.c` is in several. That comes from R2. A script nobody leads to is shown as "belongs to nothing", so it never disappears. Leave out folders with copies: `mine`, `versions`, `old`, the bin, and what a room or an update keeps. `extensions/given` stays marked as a copy, as now.

**R2. "I use these scripts."** One line at the top, as `bigspider` has with `// scripts: ...`. Eye, Needle and the compiler follow the same line. The order still counts: a script may use only what stands above it, so the order has to come out of these lines, or stay in the main lists. This fits with step 2, because every script is touched there anyway.

**R3. The compiler makes the map.** `needle/compiler.c` already looks up what each name stands for (its part 2, MEANING). Let it write down who used what while it builds. Then Eye and the compiler can't disagree. Look out for:
- After an update nothing was built on the laptop, so there's no map yet. Either the update brings it along, or Eye builds in memory once, as a rename does already. How long that takes on the Dell isn't known: measure it first.
- What isn't in any program isn't compiled. For those scripts Eye still needs its own reading (R1).
- Until then, Eye's own reading is good: against clang it missed only bigspider's strings.

**R4. One kind of list.** A few functions in `golem/tools.c`: make a list, add to it, and it takes more room by itself. No memory left: it says so and remembers it. Eye's room, the ring on LIVE and the lists for a rename can use it first.

**R5. Below zero.** Numbers here are never negative, so 40 - 56 becomes a huge number. A check after each minus could stop with the script and the line. Look out for:
- Some code goes round on purpose (encryption, random numbers, `0xffffffffffffffff`). It needs a way to say so.
- It costs speed. Switch it on for tests first, and leave drawing out if the Dell gets slower.

**R6. A note names its piece.** The note above `wish_empty` has to contain `wish_empty`. A note may name several pieces, as many do now. About 522 names have no note, and about 356 seem to have another piece's, so begin with a warning, mend those, and only then let it stop the build.

**For R5 and R6:** the Golem that's published is built by clang on GitHub, not by Golem's own compiler. So they have to be checked there too: R6 in `builder/tidy.py`, R5 with clang's own check for it (`-fsanitize=unsigned-integer-overflow`) in the tests.

**What no rule can catch:** code that does exactly what it says, when the idea is wrong. "Last hour" stopping at midnight was such a one. That's why the guard (D) stays, also with all six rules.

**Which first:** R1 and R2, with step 2. Then R4, which does A and B. R3, R5 and R6 can wait.
