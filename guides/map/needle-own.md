# The map: `needle/own/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 31

Made by `builder/guides.py` out of the code. Don't change it here.
38 scripts, 160 pieces.

## `needle/own/again.c`

remembers keys while you press them, and presses them again
- **It keeps:** `keys_`, `count`, `on`, `out`

| Piece | Line | What it does |
|---|---|---|
| `touch` | 11 | a key is remembered while it listens. The first action begins or stops that, the second presses all of them again. |

## `needle/own/autosave.c`

saves by itself when you stop typing for a moment

| Piece | Line | What it does |
|---|---|---|
| `touch` | 9 | every so many seconds without a key: if the text was changed, save it. |

## `needle/own/beside.c`

shows a second text next to this one
- **It keeps:** `other`, `other_size`, `name`, `from`, `on`, `asked`

| Piece | Line | What it does |
|---|---|---|
| `end_of` | 13 | where a line of the other text ends. |
| `load` | 15 | read the other text. The one that stood there before goes. |
| `touch` | 23 | draws the other text row by row at the right, and answers to its own keys: open one, move in it, close it. |

## `needle/own/bigspider.c`

the big spider walks over your text, and hunts the pointer
- **It keeps:** `off_`, `slow`, `ready` (ready: 0 = not begun, 1 = all is there, 2 = it can't); `clean`, `made`, `known` (the screen without it; what goes to the screen; and which lines of clean are read); `old_x`, `old_y`, `old_w`, `old_h`; `alive`, `lonely`, `last` (is it here; how long the pointer is gone (thousandths of a second); when was the last picture)

| Piece | Line | What it does |
|---|---|---|
| `get_ready` | 25 | take the memory for the pictures once. If something is missing, the big spider simply doesn't come. |
| `carry` | 36 | a piece between the screen and one of our pictures. how 1 = from the screen, 2 = to it. |
| `know` | 42 | these lines of the clean screen are needed. |
| `away` | 55 | the clean dots go back. |
| `put` | 62 | picture i is this big and here now: take back the last one, and show this one, both in one piece. |
| `wipe` | 100 | take the spider's last place out of the picture. |
| `arrow` | 103 | the exact place you point at. A small white arrow with a black edge. |
| `one_picture` | 114 | "ms" went by. here: the pointer is on the screen, at x, y. |
| `touch` | 152 | when it begins and ends, and at every moment without a key: that is when the spider takes a step. At a letter it's gone. |

## `needle/own/brackets.c`

shows which bracket belongs to the one you are on

| Piece | Line | What it does |
|---|---|---|
| `partner` | 7 | which bracket closes this one, or opens it? Only those two are counted, so a ( never belongs to a }. |
| `is_open` | 13 | does this letter open something? |
| `is_close` | 15 | does it close something? |
| `touch` | 17 | if you stand on a bracket, or just behind it: count through the nested ones to its partner, and mark that. |

## `needle/own/builder.c`

builds what you changed, without leaving the text

| Piece | Line | What it does |
|---|---|---|
| `touch` | 8 | its key was pressed: build. |

## `needle/own/colours.c`

makes code easier to read, only with bright, normal and dim letters

| Piece | Line | What it does |
|---|---|---|
| `kind_of_file` | 10 | what kind of code is this file? 0 = none, 1 = notes start with //, 2 = with #, 3 = with -- |
| `how` | 23 | bright, dim or plain, as you set it. (There are no real colours: Golem is black and white.) |
| `in_word` | 28 | can this letter be part of a name? |
| `own_word` | 30 | is it one of the language's own words? They all stand in one text, with spaces around them. |
| `touch` | 38 | for each line that is drawn: go through it, and give words, notes and texts in quotes their look. |

## `needle/own/compare.c`

shows what is different between two texts
- **On the pendrive:** `extensions\given\`
- **It keeps:** `b_`, `b_size`, `rows_`, `rows_size`, `count`, `to_line`, `waiting`; `ahead_a`, `ahead_b`, `many_a`, `many_b` (many: how many lines there are)

| Piece | Line | What it does |
|---|---|---|
| `b_end` | 12 | where a line of the other text ends. |
| `same_line` | 14 | is this line the same as that line of the other text? |
| `put_row` | 23 | one row of the page: a line of ours, and the other one beside it. |
| `do_it` | 35 | go down both texts at once. As long as the lines are the same, go on. If not, find the nearest place below where they are the same again (so many lines in the one, so many in the other), and everything before that is the difference. |
| `touch` | 68 | the action asks which text to compare with. Then for each line: does it stand in the other one too? |

## `needle/own/count.c`

counts words, letters or lines, always there on the bottom line
- **It keeps:** `fresh`, `words_`, `lines_` (fresh: 1 = what was counted is still right)

| Piece | Line | What it does |
|---|---|---|
| `count_all` | 8 | go once through the text, and count. |
| `put` | 16 | add a number and its word, with a comma between. |
| `touch` | 18 | when the bottom line is drawn: words, letters, lines. Counted again only after a change. |

## `needle/own/crt.c`

hides the CRT for a moment, and brings it back
- **It keeps:** `name_glass`

| Piece | Line | What it does |
|---|---|---|
| `glass` | 13 | where the note is. 0 = there is none: the CRT was never on since the start. |
| `touch` | 20 | its key was pressed: turn the note round. |

## `needle/own/find.c`

looks for words in the text
- **It keeps:** `words` (what it looks for)

| Piece | Line | What it does |
|---|---|---|
| `fits` | 12 | are they at this place? |
| `look` | 23 | go through the text from the cursor, one place at a time. The setting is asked for once for the whole way, so it's quick. |
| `touch` | 38 | the first key asks for the words, the second goes on to the next place. |

## `needle/own/fold.c`

hides the inside of a function, and shows it again
- **It keeps:** `pieces`, `count`; `from_`, `to_`

| Piece | Line | What it does |
|---|---|---|
| `piece_of` | 15 | which lines would be hidden under the line that starts at p? The line must end with a {, or the next one must be a { alone. |
| `folded` | 27 | is something folded that begins here? Then its number, plus one. |
| `unfold` | 29 | open that piece again. |
| `show_it` | 31 | tell Needle which pieces it shouldn't show now. |
| `touch` | 34 | fold and unfold, a sign in front of a folded line, and after a change the pieces move along with the text. |

## `needle/own/functions.c`

a list of all functions, and a jump to where one is written
- **It keeps:** `rows_`, `starts_`, `count`, `waiting` (the list, where each one starts, how many; waiting: did we ask?); `name_from`, `name_size`

| Piece | Line | What it does |
|---|---|---|
| `in_word` | 10 | may this letter stand in a name? |
| `name_at` | 14 | does a function start in the line from p up to e? Then where its name is, and how long. (t: the text it's in) |
| `make_list` | 33 | find the line where each function begins, and collect name and line. |
| `look_in` | 52 | is the function w written in this script? Then its line, else 0. |
| `jump` | 63 | to the function on whose name you stand. |
| `touch` | 88 | the first key shows the list, the second one jumps. |

## `needle/own/goto.c`

goes to a line by its number

| Piece | Line | What it does |
|---|---|---|
| `number_here` | 6 | in which line you are. |
| `touch` | 8 | asks for the number, and goes there. |

## `needle/own/indent.c`

moves the marked lines to the right or to the left, all at once
- **It keeps:** `again_from`, `again_to`, `again_at`, `again_long` (which lines it was last time, so you can press it a few times)

| Piece | Line | What it does |
|---|---|---|
| `shift_lines` | 11 | move all marked lines (or the one you're on) one step to the right or left. |
| `touch` | 46 | one key moves the line, or all marked ones, to the right, the other one to the left. |

## `needle/own/line.c`

marks the line you are on, and shows how far to the right you are
- **It keeps:** `was_line` (where the line you were on begins); `known_at`, `known_long`, `known_number` (the number of your line, so it's counted only once for each picture)

| Piece | Line | What it does |
|---|---|---|
| `my_number` | 10 | the number of the line you're on. It's only counted anew when you moved or typed. |
| `touch` | 17 | the line in which you stand looks different. When you leave it, it's drawn again as it was. |

## `needle/own/lines.c`

moves, doubles and deletes whole lines

| Piece | Line | What it does |
|---|---|---|
| `swap` | 9 | the line that starts at a, and the one behind it, change places. "stay" 1 = the cursor stays with the first of them. |
| `touch` | 20 | move the line up, down, or make a second one of it. |

## `needle/own/live.c`

runs the extension you are writing each time you save it, and shows what it says beside it
- **It keeps:** `said`, `on`, `asked`

| Piece | Line | What it does |
|---|---|---|
| `touch` | 11 | when the script was saved, it's tried at once, and what comes out stands beside the lines. |

## `needle/own/numbers.c`

shows the number of each line on the left

| Piece | Line | What it does |
|---|---|---|
| `touch` | 11 | before each line, put its number into the margin. |

## `needle/own/pairs.c`

closes brackets and quotes by itself, and keeps a new line as far to the right as the one before

| Piece | Line | What it does |
|---|---|---|
| `closes` | 10 | what closes this bracket or quote. 0 = nothing does. |
| `wanted` | 15 | did you switch it on for this one? |
| `next_one` | 20 | the letter behind you. At the end of the text it counts as the end of a line. |
| `touch` | 23 | you type an opening one: its partner comes too. You type the closing one where it already stands: you only step over it. |

## `needle/own/redo.c`

brings back what undo took away
- **It keeps:** `steps`, `count`

| Piece | Line | What it does |
|---|---|---|
| `step` | 12 | one remembered step. |
| `forget_all` | 14 | no step is left to do again. |
| `touch` | 17 | whatever undo takes back is remembered here. As soon as you change something yourself, it's forgotten. |

## `needle/own/reopen.c`

opens a text again where you left it, and remembers which texts you had open
- **It keeps:** `looked` (only the first time: later the cursor must stay where you are)

| Piece | Line | What it does |
|---|---|---|
| `touch` | 8 | a text opens: go to the line it was left at. It closes: write down where you are. |

## `needle/own/replace.c`

finds words and puts others in their place
- **It keeps:** `old_words`, `new_words`, `state`; `done` (how many were replaced); `here_` (the place it's at)

| Piece | Line | What it does |
|---|---|---|
| `in_word` | 16 | can this letter be part of a word? |
| `next_place` | 18 | the next place from p on. text_length = there's none. |
| `finish` | 31 | say how many were replaced. |
| `show_next` | 36 | go to the next place, mark it, and ask. |
| `all_left` | 44 | everything from here on at once: the text is written again next to itself, and then put in its place. |
| `touch` | 61 | asks for the old words, for the new ones, and then for every place: yes, no, or all. |

## `needle/own/save.c`

writes the text to the pendrive

| Piece | Line | What it does |
|---|---|---|
| `no_spaces` | 13 | take the spaces at the end of every line away. From the end to the start, so what is still to do doesn't move. |
| `write_it` | 27 | write the text into its file, with the kind of line ends you set, and without spaces at the ends of lines if you want that. |
| `touch` | 40 | its key, the moment of saving, and leaving with something that isn't saved. |

## `needle/own/search.c`

looks for words in all files
- **On the pendrive:** `extensions\given`, `needle\own`
- **It keeps:** `want`, `rows_`, `rows_size`, `count`, `waiting`, `differ`; `name_long` (for each row: how many letters of it are the file's name (a name can have a space and a digit in it))

| Piece | Line | What it does |
|---|---|---|
| `fits` | 15 | do these letters fit what is looked for? |
| `look_in` | 20 | look through one file. What isn't a text, or is very big, is left out. |
| `text_file` | 42 | by its name: can this be a text? The token is never looked into. |
| `walk` | 49 | through a folder, and the folders in it, but not deeper than 6. |
| `do_it` | 64 | begin with an empty list, and go through all folders. |
| `extension` | 72 | as a command: search WORDS. |
| `touch` | 78 | as a key in a text: asks for the words, shows the places, and goes to the one you choose. |

## `needle/own/select.c`

marks a piece of text, to copy, cut and paste it
- **On the pendrive:** `extensions\copied.txt`
- **It keeps:** `marking`, `first_`, `last_`; `held`, `held_size` (what was copied); `held_line` (1 = it's a whole line, taken with nothing marked)

| Piece | Line | What it does |
|---|---|---|
| `low` | 21 | where the marked piece begins, whichever way you marked it. |
| `high` | 23 | where it ends. |
| `stop_marking` | 25 | nothing is marked any more. |
| `held_file` | 28 | what you copied is kept here, so it's still there after a restart. |
| `secret` | 30 | is the open file a token? Then its text doesn't go into another file. |
| `take_it` | 37 | copy the marked piece, or cut it out. If nothing is marked, it takes the whole line. |
| `paste` | 58 | put it in where you stand. If something is marked, it takes its place. A whole line becomes a line of its own again: it comes above the one you're on, and the cursor stays in its line. |
| `touch` | 68 | its keys, and every step you make while marking. |

## `needle/own/start.c`

a page to begin with: the texts you had open last

| Piece | Line | What it does |
|---|---|---|
| `extension` | 7 | a page with the texts you had open last. Enter opens one. |

## `needle/own/sums.c`

works out a sum in the text
- **It keeps:** `p`, `bad` (where we are in the sum; 1 = it isn't right)

| Piece | Line | What it does |
|---|---|---|
| `minus` | 12 | is this number below zero? |
| `size_of` | 14 | how big a number is, whether below 0 or not. |
| `not_too_big` | 18 | every number on the way stays below this one (a hundred million million). So two of them can always be added, and a minus stays a minus. |
| `times` | 21 | multiply two numbers that have four places behind the point. The whole and the broken part are done apart, or it would run over. |
| `divided` | 32 | divide, digit by digit, to four places behind the point. |
| `spaces` | 43 | step over spaces. |
| `smallest` | 46 | read the smallest piece: a number, something in ( ), or either with a - in front. |
| `product` | 58 | * and / come before + and -: so this is asked for each piece of a sum. |
| `whole_sum` | 72 | pieces, put together with + and -. |
| `say_it` | 87 | the answer as text, with only as many digits behind the point as needed. |
| `in_sum` | 95 | can this letter be part of a sum? |
| `why` | 100 | what's wrong with it, in words. |
| `extension` | 107 | as a command: sums 3*4. |
| `touch` | 113 | in a text: works out the sum in this line, and writes the answer behind =. |

## `needle/own/texts.c`

goes from one text to another
- **It keeps:** `rows_`, `waiting`

| Piece | Line | What it does |
|---|---|---|
| `touch` | 11 | the first key goes back to the text before, the second one shows a list of all. |

## `needle/own/tidy.c`

puts the lines of code neatly under each other

| Piece | Line | What it does |
|---|---|---|
| `is_code` | 11 | a file with { and } in it, by the end of its name. (Only those are tidied by themselves: a letter or a list never is.) |
| `touch` | 20 | puts the code in order: how far each line stands in, by its brackets, and not too many empty lines. By its key, or by itself when you save. |

## `needle/own/todo.c`

things to do, with a box to tick, and one text for your notes
- **It keeps:** `rows_`, `starts_`, `count`, `waiting`

| Piece | Line | What it does |
|---|---|---|
| `extension` | 11 | as a command: every line of your notes that still has an open box. |
| `touch` | 23 | makes a box in this line, ticks it, or shows all that's open. |

## `needle/own/tree.c`

a list of folders and files on the left
- **It keeps:** `here_`, `names_`, `count`, `on`, `at_`, `top_`

| Piece | Line | What it does |
|---|---|---|
| `one` | 12 | name number i of the list. |
| `goes_first` | 14 | folders before files, then by name. |
| `read_it` | 20 | read the folder that is shown. |
| `path_to` | 34 | the whole path of a name in this folder. |
| `touch` | 37 | draws the strip at the left, row by row, and has keys to move in it, open, and go up. |

## `needle/own/undo.c`

takes back what you changed
- **It keeps:** `steps`, `count`

| Piece | Line | What it does |
|---|---|---|
| `step` | 15 | number i of the remembered steps. |
| `forget_all` | 18 | give all steps back. |
| `forget_first` | 20 | the oldest step goes, to make room. |
| `joins` | 27 | does this one letter belong to the step before? Only if it comes right behind it, and no new word (or line) starts. |
| `remember` | 37 | keep what a change took away. Letters typed one after another become one step. |
| `touch` | 47 | remembers each change, and its key takes the last one back. |

## `needle/own/versions.c`

keeps older versions of every text, and shows them
- **It keeps:** `folder_`; `kept_when`; `names_`, `count` (the versions there are, oldest first, 40 letters for each); `shown`, `shown_size`, `which`, `from` (the one on the screen, and which line is at the top)

| Piece | Line | What it does |
|---|---|---|
| `secret` | 19 | is this the token? Then no older copy of it is ever kept. |
| `minute_now` | 25 | the time as one number of minutes. Months count as 31 days: it's only used to see how long ago something was. |
| `folder_name` | 32 | in which folder the older copies of this text lie. |
| `path_to` | 38 | the whole path of one of them. |
| `read_names` | 41 | which versions are there? Their names are dates, so putting them in order by name puts them in order of time. |
| `keep_one` | 58 | put this text into the folder, unless the newest one there is the same. Then throw the oldest away, if there are too many. |
| `show_one` | 73 | read version number "which", and ask Needle to show it with the question underneath. |
| `question` | 82 | the line at the bottom while you look through them. |
| `move` | 90 | scroll in the older copy. |
| `touch` | 100 | keeps a copy when you save, if the last one is old enough. Its key lets you look through them and take one back. |

## `needle/own/view.c`

shows a picture on the whole screen, in pure black and white
- **It keeps:** `grey`, `pic_wide`, `pic_high`; `why` (what went wrong); `in_`, `in_size`, `in_at`, `bits_`, `bits_n`, `bad`; `out_`, `out_size`, `out_at`; `count_`, `signs_`; `order_`; `jp`, `jp_size`, `jp_at`, `jp_box`, `jp_box_n` (the file; bits that wait); `jp_first`, `jp_many`, `jp_from`, `jp_signs`; `jp_steps` (4 tables: by how much each of the 64 numbers was divided); `jp_way`; `jp_quarter` (a quarter of a wave, times 8192); `jp_waves`, `jp_n`, `jp_t`; `gop`, `screen_w`, `screen_h`; `size_` (how big: 1024 = its real size); and more

| Piece | Line | What it does |
|---|---|---|
| `big32` | 13 | a number of four bytes with its big end first. |
| `light_of` | 15 | how bright a colour is. Green counts most, because the eye sees it best. |
| `grey_take` | 18 | take the memory for the picture. One byte for each dot: Golem shows no colours. 0 = too big, or sizes that can't be true. |
| `read_bmp` | 30 | a BMP picture into plain dots. 0 = not one we can read, and "why" says why. |
| `bit_take` | 67 | the next bits of the packed text. |
| `table_make` | 82 | make such a table out of the length of each word. |
| `sign_take` | 92 | PNG: read bits until they make one of the known signs. Common signs are short, rare ones long. |
| `out_byte` | 103 | PNG: one more byte is unpacked. |
| `unpack` | 107 | PNG: unpack the whole of it. It comes in blocks: some are stored as they are, others in signs, which stand for a byte or for "the same as so far back". |
| `apart` | 165 | how far apart two numbers are. |
| `read_png` | 167 | a PNG file to a grey picture: check its head, collect its pieces, unpack them, and undo the filter of each line. |
| `jp_wave` | 238 | how high wave number u is at place x, once worked out and then looked up. |
| `jp_bits` | 240 | JPG: the next n bits. (In a JPG a 0 follows every 255: that one is thrown away.) |
| `jp_sign` | 256 | JPG: read bits until they make one of the known signs. |
| `jp_value` | 267 | a number of so many bits. If its first bit is 0, it's below zero. |
| `jp_square` | 269 | read one square; "keep": and work out its 64 dots, into grey at x, y. |
| `big16` | 303 | two bytes, big end first. |
| `jp_turn` | 305 | phones write down how they were held: 3 = upside down, 6 and 8 = on their side. Then the picture is turned. |
| `jp_held` | 320 | that note, in the piece of the file with the facts about the photo (EXIF). 1 = as it is. |
| `read_jpg` | 339 | a JPG file to a grey picture. Only the brightness is used. It's stored as waves in squares of 8 by 8 dots: read the numbers, and add the waves up again. |
| `part_of` | 460 | so many 16ths of a number that may be below zero. |
| `picture` | 463 | show it: make it fit, and turn grey into black and white dots. What a dot is too bright or too dark goes to its neighbours, so from far away it looks grey. |
| `extension` | 523 | as a command: view FILE. |

## `needle/own/words.c`

moves by whole words, and deletes them

| Piece | Line | What it does |
|---|---|---|
| `in_word` | 9 | can this letter be part of a word? Letters with signs on them count too. |
| `word_before` | 11 | where does the word to the left of p start? First over everything that isn't a word, then over the word. |
| `touch` | 14 | steps from word to word, and takes away the word before you. |

## `needle/own/wrap.c`

long lines go on in the next row, instead of running off the screen
- **It keeps:** `on`

| Piece | Line | What it does |
|---|---|---|
| `do_it` | 10 | tell Needle how to treat long lines. |
| `touch` | 12 | begins as you set it. Its key switches it. |

## `needle/own/writing.c`

only your text, nothing else on the screen
- **It keeps:** `on`

| Piece | Line | What it does |
|---|---|---|
| `touch` | 9 | its key: only the text, narrow, in the middle, and nothing else on the screen. |
