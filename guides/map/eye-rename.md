# The map: `eye/rename/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 32

Made by `builder/guides.py` out of the code. Don't change it here.
4 scripts, 32 pieces.

## `eye/rename/do.c`

another name for something: trying it, and doing it

*It belongs to eye/rename/find.c, which says what all of it is about.*

- **In:** Eye
- **It uses:** `golem/tools.c` (`add`, `add_date`, `copy`, `get64` and 6 more); `golem/files.c` (`delete`, `make_folder`, `read_file`, `write_file`); `eye/rename/find.c` (`rename_no`, `rename_note`, `rename_texts`); `eye/rename/guides.c` (`guides_rename`, `rename_tell`); `golem/code/scripts.c` (`pack_one`, `script_line`); `eye/code/ask.c` (`def_name`); `eye/code/scripts.c` (`list_name`); `eye/code/words.c` (`script_at`); `golem/code/programs.c` (`list_of`); and 2 other scripts
- **Used by:** `eye/rename/page.c` (`rename_back`, `rename_do`)
- **On the pendrive:** `mine\`
- **It keeps:** `packed_touched`, `packed_shown`

| Piece | Line | What it does |
|---|---|---|
| `name_now` | 7 | under which name script s is written: the one that moves gets its new one. |
| `rename_pack` | 9 | put a program's scripts together for the compiler. fresh: 1 = with the new name, 0 = as it is now. |
| `rename_all` | 20 | pack all scripts of program i. packed_touched: does the name stand in it? packed_shown: in a text that it shows? |
| `rename_there` | 49 | is the list of program i among the scripts? (Danger mode's isn't on every laptop.) |
| `rename_try` | 55 | before anything is written: build every program with the new name. Only if all of them can be built does it go on. |
| `rename_back` | 91 | the first "n" changed scripts get their old text again. 1 = all of them have it. |
| `rename_do` | 100 | steps 3, 4 and 5. |

## `eye/rename/find.c`

another name for something: finding every place where it stands

*It goes on in eye/rename/do.c, eye/rename/page.c.*

Another name for something, everywhere at once

On the page STRINGS, Ctrl+R. You type the new name; then you see every place that will change; and only after a y does it happen. It's the only thing in Eye that writes to the pendrive. In this order, so that it can't leave a broken system behind:

```
  1. May it have that name? Is the name free in every program that uses it?
  2. Find every place. A function's own variable with the same name is something else, and stays.
  3. Put the new name in, in memory, and let the compiler build all programs from that, in memory too. A mistake? Then it stops here.
     It also builds them with the old name, and compares: a name is only for people, so the finished program must be the same to the last
     byte. (Not where the name stands in a text that the program shows: there it has to differ.)
  4. Are the scripts on the pendrive still the ones that were read? Then keep the old ones in a folder of their own in "mine".
  5. Write the new ones. If one can't be written, the ones before it get their old text back.
```

- **In:** Eye
- **It uses:** `golem/tools.c` (`add`, `copy`, `get64`, `give` and 7 more); `eye/code/words.c` (`def_at`, `find_def`, `find_more`, `name_letter` and 3 more); `golem/files.c` (`delete`, `exists`, `read_file`); `eye/code/scripts.c` (`belongs`, `is_extension`); `eye/code/strings.c` (`is_copy_`, `is_list`); `eye/code/ask.c` (`def_name`); `golem/code/scripts.c` (`script_line`)
- **Used by:** `eye/rename/page.c` (`path_letter`, `rename_end`, `rename_find`, `rename_no` and 2 more); `eye/rename/do.c` (`rename_no`, `rename_note`, `rename_texts`); `eye/pages/strings.c` (`rename_start`); `eye/start.c` (`rename_cut`)
- **On the pendrive:** `eye\renaming.txt`
- **It keeps:** `chosen` (the one in the middle of STRINGS: which def); `new_name_`, `rename_now`; `rename_moved` (it's a script that gets another name: which one (plus 1). 0 = it isn't); `guides_were` (the guides before the change (eye/rename/guides.c)); `rename_says`, `rename_told` (why not, or what was done); `rename_places`, `rename_notes`, `rename_scripts`, `rename_left`; `rename_top` (the first place on the screen); `new_list`, `size_list`, `new_texts`, `new_sizes`, `new_count`

| Piece | Line | What it does |
|---|---|---|
| `rename_no` | 29 | it can't be done: why. |
| `rename_end` | 31 | give the memory back. |
| `rename_start` | 39 | is this something that can get another name at all? |
| `name_stands` | 61 | does this name stand here as a whole word? (p: a place in the code) (or behind a \n) |
| `rename_note` | 72 | the note that lies there while the scripts are written. |
| `path_letter` | 74 | may this letter stand in the name of a script, with its folders? |
| `name_counts` | 76 | how often does this name stand in the code (not in notes, and not in a text)? |
| `rename_whole` | 86 | the note says "OLD was to become NEW, ...". Is it all over: does only one of the two names stand in the code? |
| `rename_cut` | 99 | was the PC switched off in the middle of a renaming? Then say what may be half done. |
| `rename_group` | 112 | who gets the new name together with the chosen one? Two programs can each have their own "door", and one script that both of them have uses it. Then that script means both, so both must have the same name, or one program breaks. So: |
| `near_group` | 133 | is this script in a program with one of those that get the new name? |
| `rename_means` | 139 | does this name, in script s, mean one of those that get the new name? |
| `rename_path` | 147 | is this a good new name for the script? 0 = no, and rename_says says why. |
| `rename_find_path` | 163 | steps 1 and 2 for a script: everywhere in the code its whole name stands, with its folders. That's in the lists (golem.c), in the lines "// scripts:", in notes, and in texts. |
| `rename_find` | 193 | steps 1 and 2. 0 = it can't be done, and rename_says says why. |
| `rename_texts` | 279 | step 3, first half: the scripts with the new name in them. |

## `eye/rename/guides.c`

another name for something: the guides change along, and GitHub is told

*It belongs to eye/rename/find.c, which says what all of it is about.*

The guides lie on the pendrive as one text (golem/code/guides.c). A piece of code stands in them between two ` and in links:

```
  [`run`](code:golem/commands/run.c#run)
```

A script stands there with its whole name. Both change along with the code, or the links would lead nowhere. The last line holds the fingerprint of all the text, so that is made anew. An update compares this fingerprint with the one on GitHub. After a new name it's another one, and the old guides would come again at the next look. So the file guides\\from remembers which ones they were made from (carapace/updates/guides.c).

- **In:** Eye
- **It uses:** `golem/tools.c` (`add`, `add_date`, `add_number`, `copy` and 5 more); `golem/files.c` (`exists`, `make_folder`, `read_file`, `write_file`); `eye/code/words.c` (`def_at`, `name_letter`, `script_at`); `golem/code/guides.c` (`guides_file`, `guides_whole`); `eye/code/ask.c` (`kind_name`); `eye/code/strings.c` (`is_copy_`); `golem/code/programs.c` (`fingerprint`)
- **Used by:** `eye/rename/do.c` (`guides_rename`, `rename_tell`); `eye/rename/page.c` (`guides_back`)
- **On the pendrive:** `golem\unsent.txt`, `reports\`
- **It keeps:** `guides_were_size` (how long guides_were is: the text before the change); `told_file` (the report about it (it waits in golem\unsent.txt))

| Piece | Line | What it does |
|---|---|---|
| `link_script` | 15 | a link "S#..." begins at t: does one of the pieces that got the new name stand in script S? |
| `link_before` | 23 | p is behind the # of a link: where does the name of its script begin? 0 = it's no link. |
| `guide_means` | 31 | at p in the guides stands the old name, n letters long. Does it mean the thing that has the new name now? alone: nothing else in the code has this name. |
| `guides_rename` | 43 | put the new name into the guides. 1 = done, or there are no whole guides that could be changed. |
| `guides_back` | 77 | the guides as they were before it. (The file "from" may stay: it still says what they were made from.) |
| `rename_tell` | 82 | a report about the new name, for GitHub. An update would bring the old name back; so whoever makes the updates (KEEPER) reads this, and takes the new one over. Eye has no internet: |

## `eye/rename/page.c`

another name for something: what you see

*It belongs to eye/rename/find.c, which says what all of it is about.*

- **In:** Eye
- **It uses:** `eye/draw.c` (`box`, `box_empty`, `empty_page`, `line` and 3 more); `eye/rename/find.c` (`path_letter`, `rename_end`, `rename_find`, `rename_no` and 2 more); `golem/tools.c` (`add`, `add_number`, `get64`, `length`); `eye/code/words.c` (`def_at`, `name_letter`, `script_at`); `eye/look/gaze.c` (`gaze_at`, `gaze_place`); `eye/pages/top.c` (`bottom_line`, `top_line`); `eye/rename/do.c` (`rename_back`, `rename_do`); `golem/files.c` (`delete`, `write_file`); `eye/code/ask.c` (`def_name`); and 3 other scripts
- **Used by:** `eye/start.c` (`rename_draw`, `rename_key`)

| Piece | Line | What it does |
|---|---|---|
| `rename_rows` | 10 | how many places in the code fit on the page. |
| `rename_draw` | 12 | the page: what will change, and where. |
| `rename_key` | 64 | 0 = it was for us. 1 = build now. |
