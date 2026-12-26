# Audit of Eye ("Where is my eye")

25 December 2026. Looked at: **Golem 69, Eye 21**. Nothing in the code was changed, and nothing was sent to the Dell.

**Later the same day:** Golem 70 and newer have bigger lists, so faults 1 and 2 are gone there. golem-18 still has them. What stays open for Golem 6, and how to make it permanent: `EYE-REPORT.md`.

The question: **does Eye do what it says it does?**

## 1. The answer

Mostly yes, but not everywhere, and in one place it is wrong without telling you.

- **Renaming is good.** It finds the places, changes them, and undo works. It misses three scripts.
- **STRINGS can't be trusted at the moment.** Its list is full. 4,490 of 28,490 strings are missing, and it doesn't say so. For about 950 names it says "Nothing in the code uses this", and that's false.
- **The warning before you delete a script** uses the same list, so it says too little for 49 of 208 scripts.
- **LIVE** shows real events, but some of its numbers are wrong.
- **FILES** is right, but crashes the PC on a very small screen (640 wide). The Dell's screen is 1366 wide, so it isn't hit.

**Until the list is made bigger: if STRINGS says nobody uses something, don't delete it because of that.**

## 2. How it was checked

| Word in the tables | What it means |
|---|---|
| **seen** | Done on a pretend PC with the real Golem 69, and looked at on its screen or its pendrive |
| **counted** | Eye's own scripts ran on this computer over all the code, and the result was counted. The strings were also compared with clang, a well-known compiler |
| **read** | Only read in the code. Likely, but not seen happening |

Not checked: anything on the real Dell, so also not how fast Eye is there.

## 3. Every claim

### STRINGS

| Eye says | True? | What happens | How |
|---|---|---|---|
| It reads all the code | **Nearly** | 284 scripts are read. `mantle/danger.c` and `mantle/nodoor.c` never are | counted |
| Who uses it, and what it uses | **No, 16% is missing** | The list holds 24,000 strings; there are 28,490. The rest is dropped silently | counted, seen |
| "Nothing in the code uses this" | **Mostly false** | Shown for 1,026 names. Really true for 73 | counted, seen |
| "Without it N things break" | **Often too low** | Same missing strings | counted |
| How it finds strings (with a list that's big enough) | **Yes** | 27,603 right, 12 missed, all of them in `bigspider`. 55 more than clang has; the ones I looked at are mostly real uses | counted |
| What it does, in plain words | **Mostly** | About 5,900 of 6,800 pieces show their own words. About 510 have none. About 360 seem to show words that belong to another piece | counted |
| F2 opens it in Needle | **Yes** | `box_empty` opened `eye/draw.c` on line 134, the right one | seen |
| The map is fresh after you change a script | **Yes, with a flaw** | It's read again. But the bright row stays on the old name while the middle shows another one | seen |

### Another name (Ctrl+R)

| Eye says | True? | What happens | How |
|---|---|---|---|
| First you see every place | **Yes** | `box_empty`: 8 places in 5 scripts. `read_file`: 160 places in 87 scripts | seen |
| Nothing changes before your y | **Yes** | | seen |
| It gives the new name everywhere | **Not quite** | Not in `mantle/danger.c`, `mantle/nodoor.c` and `extensions/bigspider.c` | counted, seen for `danger.c` |
| "Extensions were changed too where the name stands in them" | **Not bigspider** | `draw_start` got a new name, bigspider kept the old one. It then shouldn't build any more | counted |
| All programs are built once before anything is written | **Yes** | | read; the rename was seen |
| u takes it back | **Yes** | Everything had its old name again, and the note was gone | seen |
| It refuses names that are taken or not allowed | **Yes** | A taken name, a clash with a variable inside a function, a digit in front | counted |
| If the copies can't be made, nothing is changed | **Yes** | | counted |
| After a power cut it tells you what may be half done | **Yes, with two flaws** | I pulled the plug with 1 script changed and 86 not. Eye told it. But the picture of the eye covers part of the folder's name, and it's told only once | seen |

### LIVE

| Eye says | True? | What happens | How |
|---|---|---|---|
| Who talks to whom | **Yes, up to 44 names** | After that, everybody new is counted as the last one. In a test, `prog43` did 1 thing and got 521, among them Needle's work | seen |
| Only what really happened | **Nearly** | "golem opened eye" goes up by itself about every 30 seconds while you do nothing. Eye closes for a moment so Golem can look on GitHub, and that is counted | seen |
| LAST HOUR | **Not after midnight** | It fell from 226 to 3, a minute after midnight | seen |
| NET IN, NET OUT | **Only GitHub, and not exact** | What rooms send and get isn't in it. And if the same thing is fetched again, the last size counts for all times: 100 bytes and then 900 becomes 1,800 | read |
| Everything stays in the record | **Not the last minutes** | It's written about every ten minutes. After a power cut the last ones are gone | seen |
| It never writes down a token | **Yes** | I typed a false token. The record only says "you asked for token" | seen |
| It never writes down what's in a file | **Yes** | Only the name and the size | read, seen in the record |
| It rests when nothing happens | **Yes** | The eye closes | seen |

### FILES

| Eye says | True? | What happens | How |
|---|---|---|---|
| Whose file is it | **Mostly** | Your own texts belong to "save" or "copy", the command, and not to you. `danger.c` belongs to NOBODY | seen |
| Who touched it last, and when | **Yes** | `letter.txt`: save wrote it, copy read it, with the right times and size | seen |
| Which code names this file | **Partly** | Same full list as STRINGS | counted |
| It works on every screen | **No** | At 640x480 the PC crashes and starts again. Good at 1024x768 and 1360x768 | seen |

### The warning before delete, move or rename (file manager)

| It says | True? | What happens | How |
|---|---|---|---|
| "N things hang on it" | **Too low for 49 of 208 scripts** | The warning does come (`needle/shelf.c`: 4 things) | seen, counted |
| It never says "nothing" by mistake | **Not checked in full** | 13 mantle scripts show no users at all, though they have some. The line "mantle can't be built without it" should still come | counted, read |

The command `delete` is safer: it refused `mantle/memory.c` with "that one belongs to Golem".

### HEALTH and DRIVERS

Both pages open and are drawn well (seen). Whether each word on them is true can only be checked on the real Dell, so it isn't in this audit.

## 4. What to repair, worst first

| # | What | Where | How |
|---|---|---|---|
| 1 | The list of strings is full, silently | `tie()` in `eye/code.c`; `TIE_MOST`, `ROOM_SIZE` in `eye/room.c` | Room for 48,000 strings. And count what didn't fit, and **say it on the page** |
| 2 | The list of names is nearly full: 7,794 of 8,000 | `DEF_MOST` in `eye/room.c` | 16,000, together with 1. When it is full, renaming stops working |
| 3 | Rename misses three scripts | `add_extension()` and the list of programs in `eye/code.c` | Read bigspider's own line `// scripts:`. Read `danger.c` and `nodoor.c` too |
| 4 | FILES crashes on a small screen | `files_draw()` in `eye/files.c`: `most - 56` goes below zero | A smallest width |
| 5 | 44 names on the ring | `ring_find()` in `eye/heard.c` | A place called "others" instead of the last name |
| 6 | The last hour stops at midnight | `sums()` in `eye/heard.c` | Count over the day's edge |
| 7 | Eye counts itself being opened | `golem/open.c`, line 94 | Don't write it down when Eye only comes back from the look on GitHub |
| 8 | The internet numbers | `ear()` in `golem/ears.c`, `sums()` | Add the sizes up. Write down the rooms' traffic too, or call it "GITHUB, IN" |
| 9 | The power-cut message is half covered, and told once | `rename_draw()`, `rename_cut()` in `eye/rename.c` | Text narrower than the eye. Keep the note until the names are whole again |
| 10 | Words of another piece are shown | `comment_of()` in `eye/code.c`, and some notes | If the note begins with another name, don't show it as this one's. Example: the note above `wish_empty` in `golem/files.c` says `lines_empty` |
| 11 | The bright row stays behind | `eye_recall()` | Go to the first row |
| 12 | Your texts belong to "save" or "copy" | `whose()` in `eye/owners.c` | Call them "yours" |

1 and 2 belong together, and need a new `ROOM_MARK`, because the size of the room changes. `new_texts` and `new_sizes` in `eye/rename.c` have to grow with the number of scripts. This is already step 1 in Golem 6's `notes/STAGE-4.md`, but the numbers there are from before the list overflowed (19,891 strings on 24 December).

## 5. Good to know

- **How full the lists are:** scripts 284 of 320, code 3.0 of 4.0 MB, names 7,794 of 8,000, strings 28,490 for 24,000 places.
- **golem-18 has it too, a bit worse:** its names are over the edge as well (8,082 for 8,000 places).
- **After a rename the scripts count as yours.** Updates then wait until you type `update`, and that brings the old name back. Eye says so.
- **After "build now" there's no u any more.** The old scripts are still in `mine`.
- **Variables inside a function can't be renamed,** only things with a name of their own. A script's file name can be changed in the file manager, but the lines that name it aren't changed along.
- **An older eye page** (`lantern/eye.c`) has room for 192 scripts, and there are 202. You only reach it with a line of your own in `lantern.txt`. (read)
