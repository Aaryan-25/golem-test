# The map: `needle/files/`

True for: Golem 77, Lantern 64, Needle 48, Eye 29, Spider 22, Mantle 30

Made by `builder/guides.py` out of the code. Don't change it here.
8 scripts, 77 pieces.

## `needle/files/hangs.c`

what hangs on this file? Asked before it is deleted, moved or gets another name

It uses Eye's map of the code (eye/code/words.c). That lies in memory that stays, so it's only read anew when a script has changed.

- **In:** Needle
- **It uses:** `golem/tools.c` (`add`, `add_number`, `get64`, `give` and 5 more); `needle/menu/pick.c` (`ask_yes`, `draw_bar`, `pick`, `pick_add` and 1 more); `eye/code/room.c` (`ears_changed`, `room_keep`, `room_start`); `eye/code/ask.c` (`def_name`, `strings_of`); `eye/code/strings.c` (`is_list`, `read_code`); `eye/code/words.c` (`def_at`, `script_at`); `eye/code/scripts.c` (`list_name`); `golem/code/programs.c` (`list_of`)
- **Used by:** `needle/files/look.c` (`hangs`, `map_ready`); `needle/files/orders.c` (`may_go`); `needle/guide/about.c` (`is_it`)
- **It keeps:** `hang_count`; `hang_to` (if this isn't 0, the rows go here, one on each line (needle/files/panes.c))

| Piece | Line | What it does |
|---|---|---|
| `map_ready` | 5 | is the map there, and is it up to date? 0 = there isn't enough memory for it. |
| `is_it` | 15 | is this name the file, or something in the folder? Big and small letters, and / and \, are the same. |
| `hang_row` | 24 | one row of the list "what hangs on this file". |
| `hangs` | 31 | fill the list on the screen with everything that hangs on it. |
| `may_go` | 59 | show what hangs on it, and ask. "what" is what you want to do. 1 = go on. Nothing hangs on it: then "quick" says if it is asked at all. |

## `needle/files/look.c`

the look at a file, at the right, and what hangs on it

*It belongs to needle/files/panes.c, which says what all of it is about.*

- **In:** Needle
- **It uses:** `golem/tools.c` (`add`, `add_number`, `ask`, `get64` and 6 more); `needle/files/paint.c` (`ink_box`, `ink_end`, `ink_start`, `ink_word` and 1 more); `needle/files/panes.c` (`list_draw`, `panes_head`, `panes_keys`, `panes_lines` and 1 more); `golem/files.c` (`close`, `next_in`, `open`, `read_file`); `drivers/pointer/moves.c` (`pointer_column`, `pointer_row`, `pointer_wait`); `needle/files/shelf.c` (`golems_own`, `size_say`, `tree_row`); `needle/menu/pick.c` (`draw_bar`, `pick_hidden`, `pick_shown`); `needle/files/hangs.c` (`hangs`, `map_ready`); `needle/files/open.c` (`golem_needs`, `path_of`); and 5 other scripts
- **Used by:** `needle/files/orders.c` (`panes_wait`); `needle/guide/guide.c` (`cursor_shown`); `needle/menu/does.c` (`cursor_shown`); `needle/menu/place.c` (`cursor_shown`)
- **It keeps:** `look_end` (the line under it, where "what hangs on it" begins); `files_line` (a command that was chosen meanwhile, to do when the files have closed)

| Piece | Line | What it does |
|---|---|---|
| `look_line` | 6 | one line of it. |
| `look_empty` | 8 | make all of the right part empty. |
| `look_secret` | 15 | may what's in this file not be shown just like that? The token and the Wi-Fi password never. And while a task presses keys, only Golem's files, because a photo of the screen goes to GitHub. |
| `look_text` | 25 | the first lines of a text, with their numbers. |
| `look_folder` | 38 | what is in this folder: the first names. |
| `panes_look` | 53 | the first half: its name in big letters, and how it begins. |
| `panes_hangs` | 78 | the second half: what hangs on this file: which programs and scripts couldn't do without it. |
| `tree_go` | 104 | up or down in the tree, over the headlines. |
| `cursor_shown` | 112 | the firmware's own blinking line: not on these pages, only where you type. |
| `files_tell` | 118 | the left button: what is this file? The guide tells about it. "" = Golem's own files, or the first page. 1 = a link there was a command: it stands in files_line, and the files close for it. |
| `panes_all` | 126 | the whole page. |
| `panes_wait_` | 136 | show the page, let the arrow keys move, and give back the first key that means something else, as pick does. Where you stand is in pick_at, or in tree_at if in_tree is 1. |
| `panes_wait` | 204 | the same, for everybody: without the blinking line. |

## `needle/files/open.c`

what the file manager does with one file: open it, put it into the bin, and which ones are Golem's

(The pages themselves: needle/files/shelf.c fills them, needle/files/panes.c draws them, needle/files/orders.c knows the keys.)

- **In:** Needle
- **It uses:** `golem/tools.c` (`add`, `ask`, `get64`, `length` and 4 more); `golem/files.c` (`close`, `open`); `needle/extensions/keys.c` (`ends`)
- **Used by:** `needle/files/orders.c` (`bin_far`, `golem_needs`, `good_name`, `into_bin` and 3 more); `needle/files/shelf.c` (`golem_needs`, `is_folder_`, `path_of`); `needle/files/look.c` (`golem_needs`, `path_of`); `needle/menu/does.c` (`into_bin`)
- **On the pendrive:** `bin\`, `extensions\`
- **It keeps:** `here` (the folder you are in: "" is the pendrive itself, or like golem\old)

| Piece | Line | What it does |
|---|---|---|
| `path_of` | 7 | the full name of something in this folder. |
| `golem_needs` | 11 | may this never be deleted, moved or written over? Everything in EFI (the first Golem), every program that Golem starts, and the folders they are in. Your extensions are yours. |
| `is_folder_` | 22 | is this name a folder? |
| `good_name` | 31 | can a file have this name? |
| `open_file` | 40 | open it in the editor, if it is text. A file with a 0 in it is something else (a program, a picture). |
| `into_bin` | 64 | put it into the bin, as the command delete does (golem/filing/bin.c): first a copy there, and only if all of it is there, the old one goes. So no key in here takes anything away for good. 1 = it's in the bin. 0 = nothing changed, and a note says why. |
| `bin_far` | 87 | does it lie in the bin already, or on another pendrive (3:) or part (2:)? The bin is only for Golem's own part, so from there it goes for good, and the question says so. |

## `needle/files/orders.c`

files: the file manager itself: what each of its keys does

The letters are orders (they stand at the bottom), / searches. Left goes to the tree of folders, right comes back. No key takes anything away for good, except out of the bin itself or on another part or pendrive, and then the question says so.

- **In:** Needle
- **It uses:** `golem/tools.c` (`add`, `add_number`, `copy`, `give` and 4 more); `needle/files/open.c` (`bin_far`, `golem_needs`, `good_name`, `into_bin` and 3 more); `golem/files.c` (`delete`, `exists`, `make_folder`, `read_file` and 2 more); `needle/menu/pick.c` (`ask_text`, `ask_yes`, `pick_end`, `pick_hidden` and 2 more); `needle/files/shelf.c` (`golems_own`, `read_folder`, `tree_read`, `tree_row`); `needle/files/pins.c` (`pin_change`, `pin_next`, `pin_or_not`); `needle/extend.c` (`put_short`, `same_path`); `needle/files/paint.c` (`ink_end`, `ink_start`); `golem/play.c` (`play_over`); and 5 other scripts
- **Used by:** `needle/commands.c` (`files`)

| Piece | Line | What it does |
|---|---|---|
| `list_put` | 8 | one path more in a list with one on each line. 0 = it doesn't fit. |
| `chosen_put` | 14 | a list of all chosen files; if none is chosen, only the one you stand on ("path"). 0 = too many. |
| `choose_row` | 23 | the space bar: choose the row you stand on, or not any more, and go one down. |
| `hold_up` | 32 | c or x: remember what is meant. v puts it down somewhere else. |
| `put_down` | 48 | one of the files you picked up comes into this folder. Moving is: write it here, look if it's really the same (write_file does that), and only then take the old one away. So it is never nowhere. 1 = done. |
| `put_all` | 67 | v: all of them, one after the other. It stops at the first one that doesn't go. |
| `drop_one` | 77 | d: one file into the bin. What lies there already, or on another part, goes for good. sure: 1 = you said yes to all of them already; then it's only asked about one that something hangs on. 0 = it stayed. |
| `drop` | 88 | d: the chosen ones, or the one you stand on. |
| `new_one` | 105 | n: a new file, f: a new folder. |
| `other_name` | 121 | r: another name. Golem's own files keep theirs, and pins move along. |
| `shelf_go` | 137 | into this folder ("" is the first page; golem_: 1 = with Golem's own files). |
| `shelf_up` | 144 | Backspace: one folder up. You stand on the one you came from. |
| `shelf_begin` | 153 | which folder is meant by the word behind "files"? No detours ("box\..\golem"): everything that protects Golem's own folders goes by their plain names. Then it begins on the first page. |
| `find_key` | 164 | a key while you search. 1 = it belonged to the search. The list becomes shorter with every letter. |
| `files` | 174 | show the folder, wait for a key, do it, and show the folder again. |

## `needle/files/paint.c`

thin lines, big words and pure white bars, for the pages with a look of their own

The text itself is the firmware's. Three things it can't do: a line as thin as one dot, the big letters of Lantern (lantern/look/letters.c), and black letters on PURE white (its own white ground is grey). They go to the screen by the firmware's order for pictures, "Blt": so the CRT lies over them too (drivers/screen/glass.c).

- **In:** Needle
- **It uses:** `golem/tools.c` (`ask`, `fill`, `get32`, `get64` and 4 more); `lantern/look/letters.c` (`letter_dot`, `letter_names`, `letter_of`, `word_wide`); `golem/screen.c` (`color`, `cursor`, `show`); `needle/files/shelf.c` (`put_wide`)
- **Used by:** `needle/files/look.c` (`ink_box`, `ink_end`, `ink_start`, `ink_word` and 1 more); `needle/guide/draw.c` (`ink_box`, `ink_order`, `ink_turn`, `ink_word` and 1 more); `needle/menu/board.c` (`ink_box`, `ink_end`, `ink_start`, `ink_word` and 1 more); `needle/files/panes.c` (`ink_box`, `ink_word`, `put_at`); `needle/menu/draw.c` (`ink_box`, `ink_word`, `put_at`); `needle/files/orders.c` (`ink_end`, `ink_start`); `needle/guide/guide.c` (`ink_end`, `ink_start`)
- **It keeps:** `ink_pic`, `ink_left`, `ink_over` (the firmware's picture part; where the first letter of the text begins); `ink_dots` (room for the piece that is worked on, 4 bytes for each dot)

| Piece | Line | What it does |
|---|---|---|
| `ink_start` | 10 | find the picture. 0 = there is none, then everything here does nothing. |
| `ink_end` | 20 | give the room back. |
| `ink_order` | 23 | what: 0 one colour, 1 from the screen into ink_dots, 2 from there onto the screen. In dots, from the first letter on. |
| `ink_box` | 31 | a box in white (or black). |
| `ink_turn` | 38 | so many letters from here on become black on pure white. |
| `put_at` | 49 | a text at letter "column" of a line, exactly so many letters wide. turned: black on white. |
| `ink_word` | 58 | a word in big letters, 32 dots high, with its left edge at x. Small letters become capitals, because only those are there. A letter that has no picture: 0 comes back, and nothing is drawn. most: how wide it may be. |

## `needle/files/panes.c`

how the file manager looks: the head, the tree and the list

*It goes on in needle/files/look.c.*

How the file manager looks: at the left the tree of folders, in the middle the folder you're in, at the right a look at the file you stand on, and what hangs on it. (The drawing: notes/audit-25dec, 4.)

Everything stands in letters of the firmware's text, so it fits every screen: a narrow one leaves out the right part, a very narrow one the tree too. The look at the file comes a moment after you stop on it, and what hangs on it a moment later, so the arrow keys stay quick.

- **In:** Needle
- **It uses:** `golem/tools.c` (`add`, `add_number`, `copy`, `length`); `needle/files/paint.c` (`ink_box`, `ink_word`, `put_at`); `needle/files/shelf.c` (`put_wide`, `tree_row`); `needle/menu/pick.c` (`draw_bar`, `pick_shown`); `needle/extensions/keys.c` (`line_into`)
- **Used by:** `needle/files/look.c` (`list_draw`, `panes_head`, `panes_keys`, `panes_lines` and 1 more); `needle/files/orders.c` (`panes_place`); `needle/guide/draw.c` (`key_cap`)
- **It keeps:** `list_from`, `list_wide`, `look_from`, `look_wide` (in letters; a width of 0 = that part isn't there (and tree_wide, in shelf.c)); `list_top`, `list_rows` (the first line of the lists, and how many lines they have); `in_tree` (1 = the arrow keys move in the tree); `finding` (1 = letters go into the search); `held`, `held_moves` (what you picked up with c (copy) or x (move), one path on each line); `chosen_many` (how many you chose with the space bar); `looked_at` (how far the right side is: 0 nothing yet, 1 the look, 2 all of it)

| Piece | Line | What it does |
|---|---|---|
| `panes_place` | 20 | work out where everything stands. |
| `path_say` | 29 | where you are, in words: Golem > mine > notes. |
| `key_cap` | 40 | a key in black on white, and behind it what it does. The answer: where the next one begins. |
| `panes_keys` | 49 | the line at the bottom: which key does what. In the tree and in the search there are only a few. |
| `panes_head` | 69 | the top: the big word, where you are, and what you search for (or what you hold). |
| `panes_lines` | 87 | the thin lines, and the headlines over the three parts. |
| `tree_draw` | 97 | row y of the tree. The one you are in (or stand on) is white. |
| `list_draw` | 104 | row y of the folder. The one you stand on is white, a chosen one has a + in front. |

## `needle/files/pins.c`

pins: files and folders you use often, on top of the first page of the file manager

- **In:** Needle
- **It uses:** `golem/tools.c` (`add`, `copy`, `give`, `length` and 1 more); `golem/files.c` (`make_folder`, `read_file`, `write_file`); `needle/extend.c` (`same_path`); `needle/menu/pick.c` (`say_note`)
- **Used by:** `needle/files/orders.c` (`pin_change`, `pin_next`, `pin_or_not`); `needle/files/shelf.c` (`pin_file`, `pin_known`, `pin_next`)
- **On the pendrive:** `extensions\pins.txt`
- **It keeps:** `pin_rows` (so many rows of the list are pins); `pins_text` (the list of pins, read once each time a folder is shown); `pins_count`

| Piece | Line | What it does |
|---|---|---|
| `pin_file` | 11 | the file in which the pins are kept. |
| `pin_next` | 13 | the name on this line of the list goes into "to"; the answer is the next line. 0 = there are no more. |
| `pin_change` | 31 | write the list anew. "old": this one (and what is in it, if it's a folder) gets the name "new_", or goes if that is empty. If "more" isn't empty, it comes at the end. 0 = it couldn't be written. |
| `pin_known` | 56 | the same question for every row of a folder, so it only looks into the list in memory (pins_text). |
| `is_pinned` | 63 | does it have a pin? pins_count: how many there are. |
| `pin_or_not` | 70 | the key p. pinned: you stand on a pin. |

## `needle/files/shelf.c`

what stands on the pages of the file manager: the rows of a folder, and the tree of folders beside them

On the first page your own files and folders come first. Golem's are folded away behind one row, "Golem's own files", so you don't have to look past them. Folders come before files, both by name. A row of the folder lies in the list of needle/menu/pick.c: shown is its text, hidden its name. Behind the text are two signs:

- **In:** Needle
- **It uses:** `golem/tools.c` (`add`, `add_date`, `add_number`, `copy` and 9 more); `golem/files.c` (`close`, `exists`, `mend_own`, `next_in` and 3 more); `needle/menu/pick.c` (`has_in`, `pick_begin`, `pick_hidden`, `pick_shown`); `needle/files/open.c` (`golem_needs`, `is_folder_`, `path_of`); `needle/files/pins.c` (`pin_file`, `pin_known`, `pin_next`); `needle/extend.c` (`put_short`, `same_path`)
- **Used by:** `needle/files/orders.c` (`golems_own`, `read_folder`, `tree_read`, `tree_row`); `needle/files/look.c` (`golems_own`, `size_say`, `tree_row`); `needle/files/panes.c` (`put_wide`, `tree_row`); `needle/files/paint.c` (`put_wide`)
- **It keeps:** `golem_view` (1 = the first page shows Golem's own files instead of yours); `files_find` (what you search for (/): only names with this in them are shown); `tree_wide` (how wide the tree is, in letters; 0 = the screen is too narrow for it); `name_room` (how many letters of a name fit (needle/files/panes.c works it out)); `today` (today's date, asked once for each folder); `golem_many` (how many files and folders of Golem's own the first page hides); `tree_rows`, `tree_count`, `tree_at`, `tree_top` (tree_at: the row of the folder you're in, or the one you stand on)

| Piece | Line | What it does |
|---|---|---|
| `golems_own` | 15 | does this file or folder of the first page belong to Golem? (Your token too: nobody needs to stumble over it.) |
| `letters_in` | 26 | how many letters a text has on the screen. (One beyond English is two or three bytes, but one letter.) |
| `put_wide` | 28 | put a text behind "to", exactly so many letters wide: cut off with .. or filled up with spaces. |
| `size_say` | 38 | how big, short: 620, 1.2K, 38K, 4.1M. |
| `date_say` | 48 | when it was changed last, out of the firmware's note about it: "today 11:40", "24 Dec", or "24 Dec 2025". |
| `row_text` | 63 | the text of a row: a star if it's pinned, the name, how big, and when it was changed. The firmware's note about the file ("info") has to be the one of this file. |
| `row_put` | 72 | write row i of the list. |
| `pins_show` | 78 | the pins come on top of your first page. Behind one lies the whole path, not only the name. |
| `goes_before` | 91 | is a new row to come before row i? A folder before a file; otherwise by name, letter by letter. |
| `read_folder` | 99 | fill the list. Each new name is put in at its place, and the rows behind it move down. 0 = it can't be opened. |
| `tree_row` | 137 | row i of the tree. |
| `tree_put` | 139 | one row: its text comes in as deep as the folder lies. |
| `tree_add` | 146 | one more row at the end. |
| `is_way` | 151 | is this folder the one you're in, or on the way to it? |
| `tree_level` | 158 | put the folders inside of "path" into the tree, from row "to" on, by name. If one is on the way to where you are, the ones inside of it follow. whose: on the first page, 0 = only yours, 1 = only Golem's. |
| `tree_read` | 181 | make the whole tree anew: yours, Golem's, the bin, and the pendrive's second part, if there is one. |
