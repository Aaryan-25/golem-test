# The map: `lantern/sets/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 31

Made by `builder/guides.py` out of the code. Don't change it here.
7 scripts, 69 pieces.

## `lantern/sets/board.c`

the page SETTINGS, as a game menu

```
  PC  LOOK  ALERTS  BOX  NEEDLE  ROOMS  UPDATES          the tabs: q and e
```

```
     LAMP         Faster mode       off   [ON]           | LOW BATTERY AT
     SAND         Slower above      [85 C]               | what it means,
  <> POWER        Low battery at    [20 %]               | how it is now,
     HEALTH                                              | and how it came
```

Tabs and pages are words of sand, as in the menu, with the lantern beside the page you're on (its light: lantern/look/light.c). The rows, and the explanation, are text. What stands in them comes from the list in lantern/sets/list.c. (His words, 25 Dec: "update the settings layout"; the drawings: notes/audit-25dec, 2 and 2b.)

- **In:** Lantern
- **It uses:** `lantern/sets/taken.c` (`opt_word`, `place_rows`, `set_came`, `set_kind` and 5 more); `lantern/pages/words.c` (`keep_none`, `keep_part`, `keep_set`, `keep_text` and 1 more); `golem/tools.c` (`add`, `fill`, `is_number`, `length`); `lantern/look/letters.c` (`letter_dot`, `letter_names`, `letter_of`); `lantern/sets/change.c` (`room_of`, `set_about`, `set_look`); `drivers/pointer/moves.c` (`pointer_column`, `pointer_row`); `lantern/look/pixels.c` (`dot`, `ink_plain`); `golem/code/programs.c` (`fingerprint`); `lantern/menu/place.c` (`word_small`); and 3 other scripts
- **Used by:** `lantern/start/words.c` (`board_draw`, `board_help`, `board_rows`, `board_set`); `lantern/start/point.c` (`board_set`, `under_set`, `under_tab`); `lantern/start/start.c` (`board_look`, `board_rows`, `board_set`); `lantern/start/pages.c` (`board_look`, `board_rows`); `lantern/menu/place.c` (`tabs_dots`); `lantern/start/act.c` (`board_look`); `lantern/start/draw.c` (`board_lines`)
- **It keeps:** `set_tab` (the tab you're on ("on" is its page, "line_on" the row)); `tab_from`, `tab_to` (where each begins and ends (in dots), for its line and for the pointer); `board_wipes` (how often the screen was wiped, when it was written); `board_print` (a fingerprint of each line that's on the screen: only new ones are written)

| Piece | Line | What it does |
|---|---|---|
| `board_place` | 17 | the page you're on, counted in the whole list. |
| `board_set` | 19 | the number of the row you're on, in the list. |
| `board_rows` | 21 | how many rows this page has. |
| `board_help` | 23 | where the explanation begins. 0 = the screen is too narrow; then it stands in the line below. |
| `board_wide` | 25 | how wide a row may be. |
| `board_each` | 27 | how many lines it is from one row to the next: two, if there's room. |
| `tabs_dots` | 31 | the tabs as homes for sand. They're words too: number n is the first. The one you're on is lit all over. |
| `row_text` | 43 | one row as text: its name, all it can be, and what it is now in [ ]. A * in front: you changed it. |
| `title_break` | 72 | the big title is too wide for one line? Then the place of the space where its second line begins. 0 = it fits. |
| `board_draw` | 86 | write the rows, and at the right what the one you're on means. |
| `board_lines` | 128 | what is drawn into each picture: the line under your tab, the long line beside the explanation, and its title. |
| `board_look` | 146 | ask how everything on this page is now (files, rooms). |
| `under_tab` | 148 | which tab is under the arrow? 99 = none. |
| `under_set` | 155 | on which row the pointer stands. 99 = on none. |

## `lantern/sets/change.c`

changing a setting; and the rows of the page WI-FI

*It belongs to lantern/sets/file.c, which says what all of it is about.*

- **In:** Lantern
- **It uses:** `golem/tools.c` (`add`, `add_date`, `add_number`, `copy` and 5 more); `lantern/sets/taken.c` (`opt_word`, `set_came`, `set_kind`, `set_numbers` and 3 more); `lantern/menu/rooms.c` (`right_is`, `right_memory`, `right_name`, `rooms_menu` and 1 more); `golem/files.c` (`delete`, `exists`, `read_file`, `write_file`); `golem/code/programs.c` (`installed`, `program`, `version_of`); `mantle/walls/rights.c` (`may_read`, `may_set`, `next_is`); `lantern/sets/use.c` (`look_keep`, `look_use`); `lantern/pages/air.c` (`air_row`); `lantern/pages/blue.c` (`blue_row`); and 1 other scripts
- **Used by:** `lantern/sets/board.c` (`room_of`, `set_about`, `set_look`); `lantern/pages/air.c` (`row_put`, `set_count`); `lantern/pages/blue.c` (`row_put`, `set_count`); `lantern/start/words.c` (`set_count`, `set_row`); `lantern/start/point.c` (`set_count`); `lantern/start/start.c` (`set_change`)
- **On the pendrive:** `golem\light-works`, `lantern\picture.bmp`, `lantern\speed.txt`
- **It keeps:** `room_name`; `set_order`; `set_name`, `set_value`, `set_says`, `set_does`; `versions`, `versions_read`

| Piece | Line | What it does |
|---|---|---|
| `room_of` | 7 | the room that a row is about: its name, and the number of the right. |
| `set_look` | 10 | how is this one now? For the kinds that lie in a file of their own, and for rooms. Asked when a page opens, and after each change there. |
| `set_step` | 28 | left, right, or back as it came (up 2): which value comes next? Words go round, numbers stop at their ends. |
| `set_change` | 44 | change row i. The answer: 0 = done, 1 = done, and the sand has to be made anew (another number of grains), 2 = Golem has to do it: its order is in set_order. |
| `row_put` | 84 | fill in the line that is asked for: name, value, explanation, and what Enter does. |
| `version_row` | 91 | the version of program i. |
| `set_about` | 102 | what stands in a row that is only to read. "i": which one (the piece WHERE in the list). |
| `set_row` | 125 | row i of a page that has its rows from somewhere else: today the pages WI-FI (3) and BLUETOOTH (4). |
| `set_count` | 127 | how many lines that page has. |

## `lantern/sets/file.c`

the settings in lantern.txt: reading one line of it

*It goes on in lantern/sets/taken.c, lantern/sets/use.c, lantern/sets/change.c.*

The settings: what each one is now, reading them, keeping them, changing them

WHICH settings there are, stands in one list: lantern/sets/list.c. Here it is read (sets_build), and each row gets its number: for a setting with words that is the place of the word (0, 1, 2 ...), for the others the number itself. Lantern's own stand in lantern\\lantern.txt, in lines like "set lamp on", and Golem's in golem\\settings.txt. SETTINGS only changes those lines; you can also do it with any editor. (Until Lantern 24 the look had a file of its own, look-1366x768.txt, with numbers. It's still read once, when lantern.txt has no "set" lines yet. The page that was here until Lantern 49: old/lantern-settings-page.)

- **In:** Lantern
- **It uses:** `golem/tools.c` (`add`, `add_number`, `copy`, `is_number` and 1 more); `lantern/menu/menu.c` (`line_after`, `word_here`)
- **Used by:** `lantern/sets/use.c` (`look_file`, `look_value`, `one_word`); `lantern/sets/taken.c` (`one_word`, `put_text`); `lantern/box/answer.c` (`put_text`); `lantern/box/find.c` (`put_text`); `lantern/eye/gaze.c` (`put_text`); `lantern/eye/ring.c` (`put_text`); `lantern/pages/air.c` (`put_text`); `lantern/pages/blue.c` (`put_text`); `lantern/pages/spider.c` (`put_text`); and 8 other scripts
- **On the pendrive:** `lantern\look-`
- **It keeps:** `look_face`, `look_motion`, `look_lamp`, `look_grains`, `look_rest`, `look_idle`, `look_drift`, `look_dust`, `look_speed`, `look_ring`, `look_mark`; `look_online`, `look_eye_words`, `look_eye_names`, `look_eye_photos` (white when online; the words and names of the eye); `look_form`, `look_him_size`, `look_him_place`, `look_him_speed`, `look_him_ring`, `look_him_feels`, `feel_when`; `look_koi_where`, `look_koi_friends`, `look_koi_leaves`, `look_koi_ink`, `look_koi_rings`; `look_pig_speed`, `look_pig_ring` (the pig: how quickly it dances, and with the ring or without); `tell_updates`, `tell_internet`, `tell_failures`, `tell_battery` (what the spider comes for); `spider_long`, `leg_may`, `leg_talks` (how long it stays (thousandths of a second); the one leg, its words); `list_rows`, `list_says`, `answer_there`, `answer_long` (the text box: its list, the explanation, the answer and its time); `bar_may`, `older_most`, `keys_known` (what it may run; how many old lines; when the line of keys goes); `nets_shown`, `sleep_minutes` (the page WI-FI; and sleep after so many minutes (0 = never)); `motion` (0 still, 1 light, 2 full: what "automatic" comes down to)

| Piece | Line | What it does |
|---|---|---|
| `look_file` | 32 | the file in which Lantern kept its look before lantern.txt had it all. |
| `look_value` | 41 | the number behind this name in the file, or "else_". |
| `one_word` | 56 | copy the word that begins here; the answer: the place behind it and its spaces. |
| `put_text` | 70 | copy a text, but at most so many letters. |

## `lantern/sets/list.c`

the one list of all settings: the PC, the look, the alerts, the box

*It goes on in lantern/sets/more.c.*

THE LIST OF ALL SETTINGS. Everything that can be a setting stands here, each in one line

The page SETTINGS (lantern/sets/board.c), the text box (lantern/box/pool.c) and the file lantern.txt (lantern/sets/file.c) are all made from this list. So a new setting needs one line here, and nobody can forget it anywhere. (His must rule M1, 25 Dec: "Everything that can be a setting must be one, and be there".)

```
page T NAME      a page, on tab number T: 0 PC, 1 LOOK, 2 ALERTS, 3 BOX, 4 NEEDLE, 5 ROOMS, 6 UPDATES
```

row NAME | KEY | KIND | VALUES | AS IT CAME | WHAT IT MEANS | WHERE | COMMAND

```
  KEY     its short name: in lantern.txt, and what you can type to find it
  KIND    l  Lantern's own: a line "set KEY VALUE" in lantern\lantern.txt
          g  Golem's: the same kind of line in golem\settings.txt (golem/keeps/wishes.c reads it). COMMAND: then it counts at once
          f  a small file on the pendrive: if it's there, it's "on". WHERE: which file. COMMAND: what does the change, if a file alone isn't enough
          h  the other way round: if the file is there, it's "off"
          n  a number that lies in a file of its own (WHERE)
          d  something to do: COMMAND is written as in the menu (lantern/menu/menu.c)
          i  nothing to change, only to read (WHERE: which line of set_about)
          r  what a room may do (WHERE: the room and the number of the right)
  VALUES  the words it can be, with a space between them (a - inside a word is shown as a space); or a number: # LEAST MOST STEP UNIT
```

- **In:** Lantern
- **It uses:** `golem/tools.c` (`add`)
- **Used by:** `lantern/sets/taken.c` (`sets_alerts`, `sets_box`, `sets_look`, `sets_pc`); `lantern/sets/more.c` (`page`, `row`); `lantern/sets/board.c` (`tab_name`); `lantern/start/point.c` (`tab_name`)
- **It keeps:** `sets`

| Piece | Line | What it does |
|---|---|---|
| `row` | 25 | one line of the list. |
| `page` | 27 | a new page begins here: its tab, a space, and its name. |
| `tab_name` | 30 | the words on top. |
| `sets_pc` | 42 | the tab PC: what belongs to the laptop itself. |
| `sets_him` | 86 | the page MATSYA: how he looks, and what he feels when something happens (lantern/avatar/matsya.c). |
| `sets_koi` | 107 | the page KOI: the pond he swims in when his form is koi (lantern/avatar/pond.c). |
| `sets_look` | 117 | the tab LOOK: how Lantern looks and moves. |
| `sets_alerts` | 168 | the tab ALERTS: when the spider comes. |
| `sets_box` | 183 | the tab BOX: the text box. |

## `lantern/sets/more.c`

the list goes on: Needle, updates, and the rooms

*It belongs to lantern/sets/list.c, which says what all of it is about.*

- **In:** Lantern
- **It uses:** `mantle/walls/rights.c` (`may_list`, `may_read`, `may_row`, `next_is`); `golem/tools.c` (`add`, `copy`, `length`); `lantern/menu/rooms.c` (`right_name`, `rooms_no_disk`); `lantern/sets/list.c` (`page`, `row`)
- **Used by:** `lantern/sets/taken.c` (`sets_needle`, `sets_rooms`, `sets_updates`)

| Piece | Line | What it does |
|---|---|---|
| `ext_row` | 6 | one extension as a row. It says whether it's on (then its program lies there). Enter opens Needle's menu at this one: there it's switched, because switching it on means building it, and there its own settings and keys stand. |
| `sets_needle` | 13 | the tab NEEDLE: a page for each group of extensions, as in Needle's own menu (needle/menu/groups.c). |
| `sets_updates` | 67 | what comes by itself, and what is remembered about it. |
| `sets_room` | 96 | one room of yours as a page: what it may do (lantern/menu/rooms.c). Its rows are made here, because nobody knows before how many rooms you have. |
| `sets_rooms` | 127 | the tab ROOMS. |

## `lantern/sets/taken.c`

the list of settings, taken apart: one row, one value, one page

*It belongs to lantern/sets/file.c, which says what all of it is about.*

- **In:** Lantern
- **It uses:** `golem/tools.c` (`add`, `add_number`, `copy`, `is_number` and 2 more); `lantern/sets/list.c` (`sets_alerts`, `sets_box`, `sets_look`, `sets_pc`); `lantern/menu/menu.c` (`line_after`, `piece_of`, `word_here`); `lantern/sets/more.c` (`sets_needle`, `sets_rooms`, `sets_updates`); `lantern/sets/file.c` (`one_word`, `put_text`)
- **Used by:** `lantern/sets/board.c` (`opt_word`, `place_rows`, `set_came`, `set_kind` and 5 more); `lantern/sets/use.c` (`set_came`, `set_find`, `set_kind`, `set_num` and 5 more); `lantern/sets/change.c` (`opt_word`, `set_came`, `set_kind`, `set_numbers` and 3 more); `lantern/start/pages.c` (`place_rows`, `place_tab`, `set_find`, `sets_build` and 2 more); `lantern/start/start.c` (`set_kind`, `set_piece`, `set_wears`, `tab_pages`); `lantern/start/words.c` (`place_name`, `set_piece`, `tab_pages`, `tab_place`); `lantern/box/pool.c` (`set_piece`); `lantern/start/point.c` (`set_piece`)
- **It keeps:** `set_at`, `set_place`, `set_is` (for each row: where its line is, its page, and how it is now); `sets_many`; `place_at`, `place_first` (for each page: where its line is, and its first row); `places_many`; `num_least`, `num_most`, `num_step`, `num_unit`

| Piece | Line | What it does |
|---|---|---|
| `set_piece` | 11 | piece k of row i (0 name, 1 key, 2 kind, 3 values, 4 as it came, 5 what it means, 6 where, 7 command). |
| `set_kind` | 16 | its kind, one letter. |
| `set_find` | 18 | which row has this key? sets_many = none. |
| `opt_word` | 24 | word number v of a row of words, into "to". 0 = it hasn't so many. |
| `set_numbers` | 31 | is this a setting with a number? Then its least, its most, its step and its unit. |
| `set_read` | 44 | what this word means for row i: its number. SET_NOT = the setting can't be that. |
| `set_came` | 56 | how it came. |
| `set_num` | 58 | how it is now, by its key. |
| `set_say` | 60 | a value as it stands in the file. |
| `set_show` | 66 | the same for your eyes: a space instead of -, and the unit behind a number. |
| `set_wears` | 76 | does this row have a value at all (or is it only something to do, or to read)? |
| `sets_build` | 79 | make the list, and note where every row and page begins. The rooms come last, so a new room moves nobody's place. |
| `place_tab` | 97 | to which tab does page p belong? |
| `place_name` | 99 | the big word for it, in capitals. |
| `place_rows` | 105 | how many rows stand on it. |
| `tab_place` | 111 | page number i of this tab, counted in the whole list. PLACES_MOST = there is none. |
| `tab_pages` | 117 | how many pages it has. |

## `lantern/sets/use.c`

making the settings real, and writing the two files

*It belongs to lantern/sets/file.c, which says what all of it is about.*

- **In:** Lantern
- **It uses:** `golem/tools.c` (`add`, `add_number`, `copy`, `fill` and 6 more); `lantern/sets/taken.c` (`set_came`, `set_find`, `set_kind`, `set_num` and 5 more); `golem/files.c` (`delete`, `exists`, `read_file`, `rename` and 2 more); `lantern/menu/menu.c` (`line_after`, `made_number`, `menu_file`, `word_here` and 1 more); `lantern/sets/file.c` (`look_file`, `look_value`, `one_word`); `lantern/menu/rooms.c` (`rooms_cut`, `rooms_menu`); `lantern/look/light.c` (`light_reaches`)
- **Used by:** `lantern/start/act.c` (`config_write`, `look_keep`, `look_save`, `set_put`); `lantern/start/start.c` (`look_keep`, `look_load`, `rest_after`); `lantern/sets/change.c` (`look_keep`, `look_use`); `lantern/start/close.c` (`look_keep`, `rest_after`); `lantern/start/pages.c` (`golem_read`, `look_keep`); `lantern/pages/air.c` (`look_keep`); `lantern/pages/blue.c` (`look_keep`); `lantern/start/clock.c` (`rest_after`); `lantern/start/draw.c` (`rest_after`)
- **On the pendrive:** `lantern\lantern-old.txt`, `lantern\picture.bmp`, `lantern\speed.txt`
- **It keeps:** `start_alone`, `start_with` (how many seconds alone; 0 the eye, 1 the pig, 2 Matsya (lantern/start/wake.c)); `look_changed`, `golem_changed`

| Piece | Line | What it does |
|---|---|---|
| `look_use` | 8 | hand every number to the piece of Lantern that works with it. (By its key. A new setting of Lantern's own gets a line here.) |
| `opt_line` | 79 | one setting as a line of lantern.txt, with all it can be behind it, as a help. |
| `config_write` | 93 | write lantern.txt: all lines as they are, only the ones with "set" as things are now. A setting that has no line gets one at the end. |
| `golem_write` | 127 | the same for Golem's settings, in golem\\settings.txt. Golem reads it when Lantern calls it or closes. |
| `look_save` | 138 | write the settings now. |
| `look_keep` | 142 | write what you changed in SETTINGS, once, when you leave the page (or Lantern closes). Not at every key: that's slow, and wears the pendrive. |
| `set_put` | 149 | give the setting with this key a value, from somewhere else in Lantern (the command flip). |
| `look_older` | 151 | a setting out of the file with numbers that Lantern 24 and older had. |
| `golem_read` | 157 | Golem's settings: only the lines that the file has; the others are as they came. Asked again whenever SETTINGS opens, because a command can change them too (crt on). |
| `look_load` | 169 | read the settings. First everything is as it came; then the lines of the two files count. A name or word that Lantern doesn't know is told, and left as it was. |
| `rest_after` | 215 | after how many pictures without a key the sand comes to rest. |
