# The map: `lantern/pages/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 31

Made by `builder/guides.py` out of the code. Don't change it here.
6 scripts, 57 pieces.

## `lantern/pages/air.c`

the page WI-FI: every network is a line. Enter on it, type the password, Enter: joined. The next time Golem does it by itself.

Lantern has no radio of its own. Golem does the work (drivers/wifi/shelf.c, which also says what lies where on the shelf), and Lantern only shows it, and hands over what you type. How you get there: SYSTEM, SETTINGS, the first line. Or just type: wifi While a task presses the keys, the lines are called "network 1", "network 2": a photo goes to golem-reports, and the names around tell where this laptop is.

- **In:** Lantern
- **It uses:** `golem/tools.c` (`add`, `add_number`, `copy`, `fill` and 4 more); `lantern/start/pages.c` (`open_home`, `open_panel`, `open_setting`); `lantern/look/pixels.c` (`ink_plain`, `wipe`); `lantern/sets/change.c` (`row_put`, `set_count`); `lantern/start/close.c` (`golem_call`, `lantern_says`); `lantern/pages/page.c` (`page_load`); `lantern/pages/words.c` (`say`); `lantern/sets/file.c` (`put_text`); `lantern/sets/use.c` (`look_keep`); and 1 other scripts
- **Used by:** `lantern/pages/blue.c` (`air_loud`, `air_tell`); `lantern/start/start.c` (`air_golem`, `air_key`); `lantern/sets/change.c` (`air_row`); `lantern/start/act.c` (`open_air`)
- **It keeps:** `air_types`, `air_pass`, `air_letters`, `air_open_`; `air_drops` (1 = "forget it?" was asked)

| Piece | Line | What it does |
|---|---|---|
| `air_shelf` | 15 | the shelf that Golem and this page share. 0 = this Golem has none. |
| `air_find` | 21 | line i of the page: where does it lie on the shelf? 0 = there's no such line. (The loudest come first there.) (nets_shown: a setting; as it came, 8) |
| `air_many` | 36 | how many networks the page WI-FI shows. |
| `air_line` | 38 | the network of this line. 0 = the line isn't a network. |
| `air_none` | 43 | is there nothing on the shelf yet? |
| `air_wipe` | 45 | forget the password that was typed. After every use, and when the page closes. |
| `air_loud` | 49 | how strong a network is, in a word. (The number is how much was lost on the way, so small is good.) |
| `air_row` | 58 | a line of the page WI-FI: a network with its strength, or one of the things to do below them. A task sees "network 1" instead of the name, so no name gets onto a photo. |
| `air_golem` | 114 | let Golem do this order, and say meanwhile what goes on. What it writes as text isn't needed: the shelf has it. 1 = Lantern has to close now. |
| `air_tell` | 123 | one sentence at the bottom of the page. |
| `air_how` | 125 | how it's going: Golem writes that number onto the shelf while it joins. |
| `air_listens` | 127 | look for networks, and stand on the first line. |
| `open_air` | 134 | the page. What is remembered stands there at once; if nothing is joined, it listens right away. |
| `air_joins` | 147 | the line you're on, with what you typed (or nothing: then the remembered password). |
| `air_key` | 163 | a key on this page. 1 = Lantern has to close now. |

## `lantern/pages/blue.c`

the page BLUETOOTH: your headphones, and everything that is around. Made like the page WI-FI (lantern/pages/air.c).

His words, 26 Dec 2026: "do bluetooth the same way it is for wifi. Dedicated proper space". SIMPLE TRICK, BLUETOOTH opens it, or just type: blue Lantern has no radio of its own. Golem does the work (drivers/blue/), with the same commands you can type: blue list, blue pair NAME, blue tone, blue forget. What blue list shows is taken apart here, line by line: a name, what it is, its address, how loud. Golem only talks to headphones and loudspeakers. Whatever else is around stands here too, but can't be chosen. While a task presses the keys, the lines are called "device 1", "device 2": names tell whose things are near.

- **In:** Lantern
- **It uses:** `golem/tools.c` (`add`, `add_number`, `copy`, `fill` and 9 more); `lantern/look/pixels.c` (`ink_plain`, `wipe`); `lantern/pages/air.c` (`air_loud`, `air_tell`); `lantern/sets/change.c` (`row_put`, `set_count`); `lantern/start/close.c` (`golem_call`, `lantern_says`); `lantern/start/pages.c` (`open_home`, `open_panel`); `golem/files.c` (`read_file`); `lantern/box/pool.c` (`piece_line`); `lantern/pages/page.c` (`page_load`); and 4 other scripts
- **Used by:** `lantern/sets/change.c` (`blue_row`); `lantern/start/act.c` (`open_blue`); `lantern/start/start.c` (`blue_key`)
- **On the pendrive:** `golem\token-blue.txt`
- **It keeps:** `blue_all`, `blue_many`; `blue_mine`, `blue_mine_many` (the names of the headphones that are paired); `blue_drops` (1 = "forget them?" was asked); `blue_heard` (1 = it has listened since this page opened)

| Piece | Line | What it does |
|---|---|---|
| `blue_kept` | 21 | which headphones are paired? Golem keeps them in a file with their secrets (drivers/blue/pipes.c: four of 64 bytes, 24 "in use", 25 the name). Only the names are taken out, and the rest is wiped from memory at once. (A task can't read that file.) |
| `blue_is_mine` | 31 | is one with this name paired? |
| `blue_sounds` | 37 | does it say of itself that it makes sound? |
| `blue_take` | 44 | one line of blue list: " NAME WHAT IT IS aa:bb:cc:dd:ee:ff -61 dB". The names begin at 2, what it is at 35. (A name longer than its column pushes the rest to the right: then only a space is between the two, and what it is stays unknown.) |
| `blue_row` | 74 | line i of the page: first your headphones, then what was heard, then what can be done. |
| `blue_golem` | 101 | let Golem do this order. What it says is kept for a moment: "last" gets its last line, and the lines of a list are taken apart. 1 = Lantern has to close now. |
| `blue_listens` | 117 | who is around? |
| `open_blue` | 123 | the page. Nothing paired yet: then it listens right away. |
| `blue_pairs` | 134 | get to know the headphones on this line. |
| `blue_key` | 145 | a key on this page. 1 = Lantern has to close now. |

## `lantern/pages/info.c`

the most important keys, in a few lines: what stands beside the word INFO before you open it

INFO itself opens the guide (needle/guide/), where everything is explained. To change these lines: change them here, and type build.

- **In:** Lantern
- **Used by:** `lantern/menu/peek.c` (`info_line`)

| Piece | Line | What it does |
|---|---|---|
| `info_line` | 5 | line i. 0 = there are no more. |

## `lantern/pages/page.c`

a page: what a command showed (check, log, update ...), to read inside Lantern

Golem ran the command and put what it showed on the desk (golem/open/program.c). Here it's cut into lines, and drawn from line "read_top" on. If it ends with a question, y or n answers it, and Golem goes on with the command.

- **In:** Lantern
- **It uses:** `golem/tools.c` (`add`, `add_number`, `get64`); `lantern/menu/peek.c` (`right_lines`, `right_wide`); `lantern/box/box.c` (`bar_x`); `lantern/pages/words.c` (`put_at`)
- **Used by:** `lantern/box/answer.c` (`answer_col`, `page_count`, `page_draw`, `page_go` and 3 more); `lantern/start/start.c` (`page_count`, `page_go`, `page_high`, `page_load`); `lantern/start/act.c` (`page_go`, `page_high`, `page_load`); `lantern/start/pages.c` (`page_count`, `page_go`, `page_last`); `lantern/start/words.c` (`page_draw`, `page_last`, `page_where`); `lantern/start/point.c` (`answer_col`, `page_last`); `lantern/pages/air.c` (`page_load`); `lantern/pages/blue.c` (`page_load`); `lantern/start/type.c` (`page_last`)
- **It keeps:** `read_text`, `read_size` (the text (0 = there is none) and how long it is); `read_asks` (1 = it ends with a question); `read_count`, `read_top` (how many lines it has, and the first one you see); `read_title` (the big word above it); `answer_on` (1 = it's an answer)

| Piece | Line | What it does |
|---|---|---|
| `answer_col` | 19 | the column where an answer begins, right of the box. |
| `page_wide` | 21 | how many letters fit into a line of it. |
| `page_high` | 23 | how many lines of it you see at once. |
| `page_col` | 25 | the column where it begins. |
| `page_row` | 27 | the line where it begins. |
| `page_next` | 29 | where the line after this one begins. A line that is too long goes on in the next. |
| `page_load` | 41 | take it from the desk, as it is. |
| `page_count` | 51 | how many lines is it? (Only known when its place is.) |
| `page_last` | 53 | how far down can you go? |
| `page_go` | 55 | show the page from this line on, but never beyond its last screenful. |
| `page_draw` | 57 | write the lines that fit now. A long line goes on in the next one. |
| `page_where` | 69 | which lines you see, if they aren't all there. |

## `lantern/pages/spider.c`

the alert: the spider made of letters brings the words

It is the spider of the program Spider, with the same legs and the same letters (spider/). It comes along the floor from the left, runs up the wall to where the words begin, and writes them: they appear behind it while it walks along. Then it sits down under them. After a while, or when you press a key, it runs back over them, takes them away, and leaves along the floor. For small things only one leg comes out, and taps on the text box, with the words in it. (The one before was made of sand: old/lantern-sand-spider.)

- **In:** Lantern
- **It uses:** `spider/picture.c` (`ball`, `grid_place`, `leg_piece`, `letters_draw` and 3 more); `spider/body.c` (`next_to`, `on_side`, `spider_live`, `spider_new`); `spider/maths.c` (`dot_of`, `far_`, `num`, `toward`); `lantern/look/sums.c` (`down`, `less`, `wave`); `golem/tools.c` (`fill`, `take`); `spider/marks.c` (`scars_draw`, `scars_fade`); `lantern/box/box.c` (`bar_left`); `lantern/look/fly.c` (`form_start`); `lantern/look/letters.c` (`word_wide`); and 4 other scripts
- **Used by:** `lantern/start/draw.c` (`alert`, `spider_draw`); `lantern/start/act.c` (`notice`); `lantern/start/news.c` (`notice`); `lantern/start/pages.c` (`spider_gone`); `lantern/start/start.c` (`alert_away`); `lantern/start/type.c` (`spider_gone`)
- **It keeps:** `spider_clock` (what it's doing, and for how long, in thousandths of a second); `spider_x`, `spider_y`, `spider_dots` (the words' places (in 16ths of a dot)); `written` (the words are there up to this dot); `words_left`, `words_end`, `words_y` (where they begin and end, and their middle, in dots)

| Piece | Line | What it does |
|---|---|---|
| `spider_ready` | 17 | memory for its picture, once. 0 = there isn't enough. |
| `spider_gone` | 24 | away at once, because you opened something. |
| `alert` | 27 | call the spider, with one or two words to write. |
| `notice` | 55 | something small happened: one leg of the spider comes out, and taps on the box. The words stand in the box as long as it is there (bar_text, lantern/box/box.c). |
| `alert_away` | 62 | a key was pressed: it may go. |
| `spider_to` | 65 | it goes there (in dots), at most this fast. 1 = it's nearly there. |
| `leg_draw` | 75 | the one leg, made of letters: from below the screen, over a high knee, to the thread. Every place of the spider is put onto this leg, so the small picture is just big enough for it, and only the leg is painted. |
| `spider_shadow` | 94 | the shadow of the spider on the lit wall. The spider is nearer to you than the wall, so its shadow is bigger than itself and lies further away from the lantern: |
| `spider_draw` | 108 | one picture further. The answer: is it out? |

## `lantern/pages/words.c`

lines of text, in the firmware's letters

- **In:** Lantern
- **It uses:** `golem/screen.c` (`color`, `cursor`, `show`); `golem/tools.c` (`fill`, `length`); `lantern/look/pixels.c` (`pure_text`, `text_over`); `lantern/menu/place.c` (`text_left`); `lantern/sets/file.c` (`put_text`)
- **Used by:** `lantern/start/words.c` (`keep_none`, `keep_set`, `keep_text`, `lines_of` and 3 more); `lantern/box/answer.c` (`keep_none`, `keep_part`, `keep_set`, `put_at` and 1 more); `lantern/sets/board.c` (`keep_none`, `keep_part`, `keep_set`, `keep_text` and 1 more); `lantern/eye/look.c` (`put_at`, `say`); `lantern/start/draw.c` (`keep_black`, `keep_part`); `lantern/start/pages.c` (`keep_none`, `say`); `lantern/box/box.c` (`put_at`); `lantern/pages/air.c` (`say`); `lantern/pages/blue.c` (`say`); and 4 other scripts
- **It keeps:** `keep_col`, `keep_row`, `keep_wide`, `keep_lines` (in letters and lines. keep_wide 0 = there is none); `keep_x`, `keep_y`, `keep_w`, `keep_h`; `keep_end`

| Piece | Line | What it does |
|---|---|---|
| `text_row` | 5 | which line of the firmware's text is at this height of the grid? |
| `put_at` | 13 | write a text at a place, filled up with spaces to its full width, so nothing of an older one is left. It never goes over the edge of the screen. |
| `say` | 32 | one line in the middle, over the whole width. |
| `wrapped` | 41 | copy one line of a text into "to", broken at a space if it's longer than "wide". The answer: where the next one begins. |
| `lines_of` | 53 | how many lines does it take? |
| `keep_part` | 69 | the dots under it: x, y, wide, high. |
| `keep_black` | 83 | no sand where texts stand: wipe those places in the picture. |
| `keep_none` | 92 | the text goes away. |
| `keep_set` | 99 | from now on a text stands here (k: which of the places). If the place changes, the old one is freed first. |
| `keep_text` | 108 | put a text there, the rest empty. keep_end: is it too long, then its end counts, not its beginning (the log: the newest is last). |
