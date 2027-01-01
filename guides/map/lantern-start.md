# The map: `lantern/start/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 31

Made by `builder/guides.py` out of the code. Don't change it here.
11 scripts, 73 pieces.

## `lantern/start/act.c`

doing what stands behind a word, a key or a line

*It belongs to lantern/start/words.c, which says what all of it is about.*

- **In:** Lantern
- **It uses:** `golem/tools.c` (`add`, `copy`, `get64`, `give` and 5 more); `golem/files.c` (`delete`, `exists`, `read_file`, `rename` and 1 more); `lantern/start/pages.c` (`open_board`, `open_eye`, `open_menu`, `open_page` and 1 more); `lantern/menu/menu.c` (`auto_is_off`, `menu_file`, `menu_find`, `menu_load`); `lantern/sets/use.c` (`config_write`, `look_keep`, `look_save`, `set_put`); `lantern/start/close.c` (`busy`, `golem_call`, `lantern_says`, `leave`); `lantern/box/answer.c` (`answer_beside`, `answer_off`, `answer_take`); `lantern/look/pixels.c` (`ink_plain`, `set_face`, `wipe`); `lantern/pages/page.c` (`page_go`, `page_high`, `page_load`); and 18 other scripts
- **Used by:** `lantern/start/start.c` (`act`, `golem_calls`); `lantern/start/type.c` (`act`, `golem_does`)
- **On the pendrive:** `extensions\places.txt`, `golem\auto-off`, `golem\stay`, `lantern\lantern-old.txt`

| Piece | Line | What it does |
|---|---|---|
| `only_words` | 6 | does this one only answer with words, though its first word stands among those that need the whole screen? Then Lantern stays open for it. |
| `needs_all` | 13 | does this command need the whole screen, or does it close Golem? Then Lantern closes first, as it always did. (photo and task aren't among them any more: a photo is of Lantern itself, and task first only looks: see task_waits.) |
| `task_waits` | 27 | "task" was typed, and Golem has answered. Does a task wait? Then Golem only said so (task, carapace/github/task.c), because a task may need the whole screen: Lantern closes, and the same command asks, and runs it. |
| `golem_does` | 30 | let Golem do this line. "short_": it was typed, so its answer appears beside the bar; else it gets a page. 1 = Lantern has to close now. |
| `golem_calls` | 51 | Golem calls us while it works: it needs a yes or no (1), or the plain screen (2). |
| `act` | 73 | do what stands behind a word, a key or a line of the settings. 1 = Lantern has to close now (everything is written down). |

## `lantern/start/clock.c`

the stopwatch, and waiting for the next picture or a key

*It belongs to lantern/start/words.c, which says what all of it is about.*

- **In:** Lantern
- **It uses:** `golem/screen.c` (`key_now`, `pause`, `rest_now`, `ticker_each`); `golem/tools.c` (`ask`, `copy`); `drivers/pointer/arrow.c` (`pointer_hide`); `drivers/pointer/moves.c` (`pointer_look`); `lantern/sets/use.c` (`rest_after`)
- **Used by:** `lantern/start/start.c` (`picture_key`, `ticks`, `watch_start`); `lantern/start/act.c` (`picture_key`, `ticks`); `lantern/start/draw.c` (`mark_now`, `ticks`); `lantern/start/wake.c` (`mark_now`, `ticks`); `lantern/eye/gaze.c` (`ticks`); `lantern/look/shadow.c` (`ticks`); `lantern/start/close.c` (`ticks`); `lantern/start/pages.c` (`mark_now`)
- **It keeps:** `order_ticks`; `tick_long`; `rests` (1 = the firmware's clock is fine enough to rest between two pictures (drivers/power/clock.c)); `watch`, `next_picture`; `pointer_at` (when we last looked at the pointer); `lamp_held` (1 = the lantern is in your hand (it's the pointer), so it doesn't stand beside the word)

| Piece | Line | What it does |
|---|---|---|
| `ticks` | 15 | how many ticks the processor has counted since it was switched on. |
| `watch_start` | 18 | get the stopwatch ready, and measure how many ticks of the processor one picture lasts. 0 = there's no stopwatch, and nothing can move. |
| `picture_key` | 29 | wait for the next picture, or a key. 0 = it's time for the next picture. (At rest only the eye moves: then half as many pictures do, and the laptop stays cooler.) |
| `mark_now` | 53 | does the diamond stand beside the word now? |

## `lantern/start/close.c`

closing for a moment, and drawing while Golem works

*It belongs to lantern/start/words.c, which says what all of it is about.*

- **In:** Lantern
- **It uses:** `golem/tools.c` (`add`, `add_number`, `ask`, `copy` and 5 more); `golem/screen.c` (`call_other`, `color`, `cursor`, `pause` and 1 more); `lantern/look/pixels.c` (`edges_clear`, `ink_plain`, `set_face`); `golem/code/programs.c` (`fingerprint`, `my_entry`); `golem/files.c` (`files_end`, `write_file`); `lantern/menu/menu.c` (`menu_count`, `menu_row`); `lantern/sets/use.c` (`look_keep`, `rest_after`); `lantern/start/news.c` (`face_now`, `news`); `drivers/pointer/arrow.c` (`pointer_hide`); and 11 other scripts
- **Used by:** `lantern/start/start.c` (`busy_draw`, `golem_look`, `lantern_says`, `leave` and 2 more); `lantern/start/act.c` (`busy`, `golem_call`, `lantern_says`, `leave`); `lantern/pages/air.c` (`golem_call`, `lantern_says`); `lantern/pages/blue.c` (`golem_call`, `lantern_says`); `lantern/start/point.c` (`busy`, `leave`); `lantern/start/type.c` (`leave`)
- **On the pendrive:** `lantern\speed.txt`
- **It keeps:** `busy_timer` (see "WHILE GOLEM WORKS" further down); `speed_state`, `speed_from`, `speed_at`, `speed_last`; `busy_now`, `busy_next` (1 = Golem is working; not before this moment. (busy_in: lantern/eye/dial.c)); `him_works` (1 = it does what you asked for, so Matsya may show it (not only a look on GitHub))

| Piece | Line | What it does |
|---|---|---|
| `word_mark` | 5 | a fingerprint of what the word you're on does. |
| `word_again` | 8 | Lantern was closed for a moment, and is back. The menu ROOMS may have more or fewer words now (a room waits, or was thrown away), so find the word you were on by what it does. It's gone: the one in its place, or the last one. |
| `lantern_says` | 19 | write on the desk what we want from Golem, keep the sand, and tidy up. |
| `second_now` | 55 | the second within this hour, from the PC's own clock. |
| `speed_note` | 57 | measure once how many pictures a second Lantern really draws, and write it down for reports. |
| `leave` | 77 | to Needle, with a line for it to do or without. The hit throws the sand first. |
| `busy` | 88 | Lantern closes, Golem does this line, and the picture stays. So say at the bottom what is going on. (Not in a photo of Lantern itself.) |
| `busy_draw` | 103 | the timer rang while Golem works: draw one more picture. |
| `golem_call` | 109 | let Golem do something: 1 = the line on the desk, 2 = look on GitHub. The answer is Golem's: see lantern_asks. |
| `golem_look` | 124 | nobody typed for a while: look on GitHub. 1 = there's something to do, and Lantern has to close for it. (While a task presses keys, nothing is looked for: Lantern stays open, as it does when you leave it alone.) |

## `lantern/start/draw.c`

one picture further

*It belongs to lantern/start/words.c, which says what all of it is about.*

- **In:** Lantern
- **It uses:** `lantern/box/answer.c` (`answer_off`, `side_draw`, `side_lines`); `lantern/box/box.c` (`bar_draw`, `bar_left`, `bar_text`); `lantern/look/drift.c` (`dust_draw`, `flight_part`, `sand_step`); `drivers/pointer/arrow.c` (`pointer_hide`, `pointer_show`); `lantern/look/pixels.c` (`set_face`, `show_cells`); `lantern/pages/spider.c` (`alert`, `spider_draw`); `lantern/pages/words.c` (`keep_black`, `keep_part`); `lantern/start/clock.c` (`mark_now`, `ticks`); `lantern/start/pages.c` (`lamp_to_x`, `lamp_to_y`); and 13 other scripts
- **Used by:** `lantern/start/act.c` (`draw`); `lantern/start/close.c` (`draw`); `lantern/start/start.c` (`draw`)
- **It keeps:** `wakes` (when the words come, in ticks. 0 = they're there (lantern/start/wake.c))

| Piece | Line | What it does |
|---|---|---|
| `draw` | 7 | one picture further. The lamp breathes slowly when everything may move. The answer: how much moved. |

## `lantern/start/news.c`

what is new: the spider's words, and white and black

*It belongs to lantern/start/words.c, which says what all of it is about.*

- **In:** Lantern
- **It uses:** `golem/tools.c` (`copy`, `get64`, `length`, `put64` and 1 more); `lantern/start/words.c` (`news_words`, `say_all`); `golem/code/programs.c` (`fingerprint`); `lantern/avatar/matsya.c` (`matsya_when`); `lantern/box/pool.c` (`has`); `lantern/look/pixels.c` (`set_face`); `lantern/look/sand.c` (`ring_start`); `lantern/pages/spider.c` (`notice`)
- **Used by:** `lantern/start/act.c` (`face_now`, `turn`); `lantern/start/close.c` (`face_now`, `news`); `lantern/start/start.c` (`face_now`, `news`); `lantern/start/draw.c` (`face_now`)
- **It keeps:** `last_draw` (the stopwatch at the last picture); `spider_words` (the spider is called, with these words (they lie in the room, so they wait there if you're busy)); `wait_long` (how long to wait before that, in thousandths of a second (0 = never)); `turn_left`

| Piece | Line | What it does |
|---|---|---|
| `spider_says` | 7 | call the spider with these words. It comes when the sand has come together and you're not reading or typing. |
| `face_now` | 10 | 1 = white. As long as Golem is online the desktop is always white, and without internet it has the face you chose. (Golem says it: online_down, golem/open/page.c. SETTINGS can switch it off.) |
| `turn` | 15 | the yin-yang switch: black and white change places, and after a moment back. |
| `news_bare` | 23 | what Golem left for us, without "auto 22:13: " in front. The time is new at every look, so with it the same trouble looked like another one each time, and the spider came again and again. |
| `news_failed` | 31 | the spider's words for a trouble: they name what failed. (The whole reason stands in the lowest line.) The order counts: "GitHub: this token isn't right" is about the token. |
| `news` | 43 | is there something new in the line that Golem left for us? Then the spider brings it, or only its leg, or nothing at all. |

## `lantern/start/pages.c`

going from one menu or page to another

*It belongs to lantern/start/words.c, which says what all of it is about.*

- **In:** Lantern
- **It uses:** `lantern/sets/taken.c` (`place_rows`, `place_tab`, `set_find`, `sets_build` and 2 more); `lantern/menu/place.c` (`menu_dots`, `menu_place`, `word_x`, `word_y` and 1 more); `lantern/pages/page.c` (`page_count`, `page_go`, `page_last`); `golem/tools.c` (`add`, `same`); `lantern/eye/look.c` (`eye_dots`, `eye_place`); `lantern/look/fly.c` (`form`, `form_start`); `lantern/look/pixels.c` (`fill_grid`, `wipe`); `lantern/pages/words.c` (`keep_none`, `say`); `lantern/sets/board.c` (`board_look`, `board_rows`); and 13 other scripts
- **Used by:** `lantern/start/start.c` (`board_go`, `board_step`, `close_page`, `go_to` and 6 more); `lantern/start/act.c` (`open_board`, `open_eye`, `open_menu`, `open_page` and 1 more); `lantern/pages/air.c` (`open_home`, `open_panel`, `open_setting`); `lantern/start/point.c` (`board_go`, `go_to`, `open_board`); `lantern/pages/blue.c` (`open_home`, `open_panel`); `lantern/start/draw.c` (`lamp_to_x`, `lamp_to_y`); `lantern/start/type.c` (`open_board`, `open_page`); `lantern/start/wake.c` (`lamp_to_x`, `lamp_to_y`)

| Piece | Line | What it does |
|---|---|---|
| `menu_form` | 5 | let the sand take the shape of the menu and its picture. |
| `open_menu` | 11 | another menu: its words are made of the sand of the old ones. |
| `go_to` | 18 | another word of the same menu. Only the words move. But if a text comes in place of the picture, or the other way round, all sand does. The same when the other word has another face. |
| `open_panel` | 27 | open a page at the right: settings, info, a text, Wi-Fi or the eye. |
| `open_board` | 38 | SETTINGS, at this tab, page and row. |
| `open_setting` | 46 | SETTINGS, on the row with this key. There's none: the first page. |
| `board_go` | 53 | another page of the same tab, at row l. Only the words move, as in the menu. |
| `board_step` | 58 | up or down one row. After the last row comes the next page, and before the first one the page before. |
| `open_home` | 68 | back to the menu that has the word with this behind it (SETTINGS stands under SYSTEM), and onto that word. There's none: the first menu. |
| `open_page` | 77 | what a command showed. Its big word gathers quickly, and the text is there at once. |
| `close_page` | 84 | back to where you were. |
| `open_eye` | 94 | where is my eye. |
| `lamp_to_x` | 114 | where the lamp wants to be, from left to right. |
| `lamp_to_y` | 121 | how high the lamp should go: to the pointer if you use it, else to the chosen word. |

## `lantern/start/point.c`

the pointer in Lantern

*It belongs to lantern/start/words.c, which says what all of it is about.*

- **In:** Lantern
- **It uses:** `golem/tools.c` (`add`, `length`, `same`); `lantern/sets/board.c` (`board_set`, `under_set`, `under_tab`); `lantern/start/pages.c` (`board_go`, `go_to`, `open_board`); `lantern/start/words.c` (`page_of`, `say_all`, `set_page`); `drivers/pointer/moves.c` (`pointer_column`, `pointer_row`); `lantern/box/find.c` (`tip`, `tip_rows`); `lantern/menu/place.c` (`big_room`, `word_y`); `lantern/pages/page.c` (`answer_col`, `page_last`); `lantern/start/close.c` (`busy`, `leave`); and 8 other scripts
- **Used by:** `lantern/start/start.c` (`point`)

| Piece | Line | What it does |
|---|---|---|
| `under_word` | 7 | which word of the menu is under the arrow? 99 = none. |
| `under_line` | 20 | on which line of an open page the pointer stands. 99 = on none. |
| `under_tip` | 27 | on which line of the list above the bar the pointer stands. 99 = on none. |
| `under_box` | 34 | does the pointer stand on the bar? |
| `tells` | 42 | the left button: Needle opens the guide with a page about it (needle/guide/about.c), and Esc there comes back here. kind: word, set or page. The answer: Lantern closes for it. |
| `tells_set` | 48 | about the row of SETTINGS you point at. |
| `tells_head` | 55 | about a tab, or a page, of SETTINGS. mark: how its headline begins in the guide. |
| `point` | 62 | what a move or a click means here. The left button (P_CLICK) tells about the thing under the pointer, the right one opens it: that is the key that does the same, so everything goes on as if you had typed it. 0 = nothing more to do. Going back is Esc alone. |

## `lantern/start/start.c`

the start of Lantern, and the keys

*It belongs to lantern/start/words.c, which says what all of it is about.*

- **In:** Lantern
- **It uses:** `golem/tools.c` (`add`, `alarm_clock`, `ask`, `copy` and 6 more); `lantern/start/pages.c` (`board_go`, `board_step`, `close_page`, `go_to` and 6 more); `lantern/look/pixels.c` (`behind_look`, `hand_over_`, `ink_plain`, `lamp_start` and 4 more); `lantern/start/close.c` (`busy_draw`, `golem_look`, `lantern_says`, `leave` and 2 more); `lantern/pages/page.c` (`page_count`, `page_go`, `page_high`, `page_load`); `lantern/sets/taken.c` (`set_kind`, `set_piece`, `set_wears`, `tab_pages`); `golem/files.c` (`delete`, `exists`, `files_start`); `lantern/box/answer.c` (`answer_key`, `answer_off`, `answer_take`); `lantern/look/fly.c` (`form`, `form_start`, `let_words_go`); and 31 other scripts
- **On the pendrive:** `lantern\speed.txt`, `lantern\trying`

| Piece | Line | What it does |
|---|---|---|
| `efi_main` | 5 | here Lantern begins, each time it is opened. |

## `lantern/start/type.c`

typing in the text box

*It belongs to lantern/start/words.c, which says what all of it is about.*

- **In:** Lantern
- **It uses:** `golem/tools.c` (`copy`, `length`, `lower`, `same` and 2 more); `lantern/box/find.c` (`cmd_find`, `first_word`, `older_add`, `tip` and 1 more); `lantern/box/pool.c` (`begins`, `has`, `pool_make`); `lantern/start/act.c` (`act`, `golem_does`); `lantern/start/pages.c` (`open_board`, `open_page`); `lantern/box/answer.c` (`answer_key`); `lantern/pages/page.c` (`page_last`); `lantern/pages/spider.c` (`spider_gone`); `lantern/sets/file.c` (`put_text`); and 2 other scripts
- **Used by:** `lantern/start/act.c` (`find_fill`, `find_new`, `find_open`); `lantern/start/point.c` (`find_fill`, `find_new`); `lantern/start/start.c` (`find_key`, `find_open`)
- **It keeps:** `letter_from_board` (1 = the letter was typed on the page SETTINGS)

| Piece | Line | What it does |
|---|---|---|
| `find_new` | 7 | you typed or took away a letter: another list. (Tab and the older lines change what stands there too: then the list may stay.) |
| `find_fill` | 16 | put this line into the bar, as if you had typed it. |
| `find_open` | 19 | open the bar, with the letter you typed already in it (0 = none). |
| `find_close` | 27 | leave the bar: what was typed goes away, and so does its list. |
| `name_of` | 29 | a file's name without its folders. |
| `find_enter` | 33 | do it. 1 = Lantern has to close. A line whose first word is a command is run as it stands; else the marked row of the list is taken. If it isn't sure what you mean, the first Enter only writes the whole thing into the box, and the next one does it. |
| `find_key` | 78 | a key, while you type. 1 = Lantern has to close. |

## `lantern/start/wake.c`

the PC was switched on: first somebody wakes up, then the words come

*It belongs to lantern/start/words.c, which says what all of it is about.*

His words, 27 Dec 2026: "the start screen must have only the right side lantern animation to come up first like the eye, and then the options of the left, like waking up from an idle screen".

HOW: Lantern begins as if it were asleep: no words, no lamp, only who stands at the right. The eye gathers out of the sand with its lids shut, and opens them. A moment later the words grow out of the sand that the eye didn't need, and the lamp goes on. The eye itself isn't touched: it doesn't fall apart and come together again. Any key, or the touchpad: the words come at once.

WHO: a setting (start-with). Each of the three has its word on the first screen, so Lantern simply begins on that word. Only at the first opening after the PC was switched on (or when a new Lantern has come), not each time you come back. (start_alone and start_with, the settings, are declared in lantern/sets/use.c; wakes, when the words come, in lantern/start/draw.c. Both need them before this script.) Golem waits a few seconds before it joins the Wi-Fi. That work takes the whole PC, so it's put off until the words are there.

- **In:** Lantern
- **It uses:** `lantern/look/fly.c` (`form`, `form_start`, `let_words_go`); `lantern/menu/place.c` (`menu_dots`, `menu_place`, `words_move`); `lantern/start/clock.c` (`mark_now`, `ticks`); `lantern/start/pages.c` (`lamp_to_x`, `lamp_to_y`); `lantern/eye/gaze.c` (`face_leaves`); `lantern/look/light.c` (`shadow_none`); `lantern/look/picture.c` (`picture_dots`); `lantern/menu/face.c` (`face_word`); `lantern/menu/menu.c` (`menu_count`); and 1 other scripts
- **Used by:** `lantern/start/start.c` (`wake_begin`, `wake_up`); `lantern/start/draw.c` (`wake_grown`)
- **It keeps:** `wake_light` (when they came: the light on the wall grows from then on)

| Piece | Line | What it does |
|---|---|---|
| `wake_word` | 18 | on which word of the first screen does this one stand? Nobody has him: the first word. |
| `wake_begin` | 26 | only the one at the right. 0 = not this time: it's switched off, nothing may fly, or there's no room for a picture. |
| `wake_up` | 40 | the words come, out of the spare sand. Slowly, this once. |
| `wake_grown` | 47 | how much of the light on the wall is there (to 256)? It takes a second. |

## `lantern/start/words.c`

every text on the screen, and when it's written

*It goes on in lantern/start/clock.c, lantern/start/pages.c, lantern/start/news.c, lantern/start/draw.c, lantern/start/close.c, lantern/start/act.c, lantern/start/type.c, lantern/start/point.c, lantern/start/start.c.*

The start of Lantern, the keys, and the lines of text at the bottom

Lantern draws about 30 pictures a second while something moves. After a while without a key (a setting) it lets the sand come to rest, and then it only waits, so the processor rests too.

- **In:** Lantern
- **It uses:** `lantern/pages/words.c` (`keep_none`, `keep_set`, `keep_text`, `lines_of` and 3 more); `lantern/box/find.c` (`cmd_find`, `first_word`, `tip`, `tip_rows` and 1 more); `lantern/sets/board.c` (`board_draw`, `board_help`, `board_rows`, `board_set`); `lantern/sets/taken.c` (`place_name`, `set_piece`, `tab_pages`, `tab_place`); `golem/tools.c` (`add`, `length`, `starts`); `lantern/menu/place.c` (`col_of`, `word_x`, `word_y`); `lantern/pages/page.c` (`page_draw`, `page_last`, `page_where`); `lantern/box/answer.c` (`side_draw`, `side_size`); `lantern/box/box.c` (`bar_text`, `bar_x`); and 8 other scripts
- **Used by:** `lantern/start/point.c` (`page_of`, `say_all`, `set_page`); `lantern/menu/place.c` (`page_of`, `pages_`); `lantern/start/news.c` (`news_words`, `say_all`); `lantern/pages/air.c` (`say_all`); `lantern/pages/blue.c` (`say_all`); `lantern/start/act.c` (`say_all`); `lantern/start/close.c` (`say_all`); `lantern/start/draw.c` (`say_all`); `lantern/start/pages.c` (`say_all`); and 3 other scripts
- **It keeps:** `still` (pictures since the last key); `place_word`; `from_panel`, `from_menu`, `from_on`, `from_line` (where you were when a page came, so Esc brings you back there); `set_cut`; `says_cut`; `sure`, `sure_does` (you chose to switch off, restart, or delete a room's settings: are you sure?); `keys_seen`; `spider_why` (the whole reason why the spider came: at rest it stands in the lowest line, until a key)

| Piece | Line | What it does |
|---|---|---|
| `set_page` | 17 | which lines stand at the right on a page that isn't SETTINGS: today only those of WI-FI (3) and BLUETOOTH (4). |
| `pages_` | 19 | how many pages stand in the column now. |
| `page_of` | 26 | the title of the page that is open. |
| `panel_draw` | 38 | the lines of the page that is open (SETTINGS has its own: lantern/sets/board.c). The one you're on is turned round. set_cut: its value didn't fit, so it stands in the line below too. |
| `explain` | 66 | the explanation, under the word you're on; and the look at it, at the right. says_cut: it's longer than the place under the word; then the whole of it stands in the line at the bottom (say_all). |
| `box_wide` | 95 | how wide that list is, in letters. |
| `box_lines` | 97 | how many lines the box above the bar needs now. |
| `box_size` | 99 | make its place as big as it has to be. |
| `box_draw` | 106 | draw the rows you see of that list. |
| `news_words` | 123 | what Golem left for us ("auto 22:13: a new task: 2026-12-24_zd-wifi.txt"), as a person would say it ("22:13 a new |
| `bar_wrong` | 135 | the word in front is no command, and nothing fits: Enter would do nothing. |
| `say_all` | 139 | write every text that belongs to what is open now. Called after each change: nothing here remembers what stood there before. |
