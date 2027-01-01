# The map: `needle/menu/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 32

Made by `builder/guides.py` out of the code. Don't change it here.
8 scripts, 61 pieces.

## `needle/menu/about.c`

Needle's menu: what a row means, at the right

*It belongs to needle/menu/groups.c, which says what all of it is about.*

- **In:** Needle
- **It uses:** `golem/tools.c` (`add`, `copy`, `give`, `length` and 1 more); `needle/extensions/keys.c` (`ext_called`, `failed_file`, `key_text`, `line_into` and 1 more); `needle/extensions/heads.c` (`field`, `key_of`, `set_now`, `set_read`); `needle/extensions/moments.c` (`ext_find`, `ext_says`, `key_owner`); `golem/files.c` (`read_file`)
- **Used by:** `needle/menu/draw.c` (`row_about`)

| Piece | Line | What it does |
|---|---|---|
| `about_ext` | 6 | what an extension is, with its settings, its keys, what it needs, and who is in its way. |
| `row_about` | 32 | the big word and the explanation for the row with this hidden word. |

## `needle/menu/board.c`

how Needle's menu looks: tabs on top, pages at the left in the light of the lantern, rows in the middle, and at

the right what the row means. (The drawing: notes/audit-25dec, 3. It's the same design as SETTINGS in Lantern.)

The light, the shadows and the big words are a picture at the left. The rows and explanations are the firmware's text. The picture lies only where no text is, so neither has to know about the other.

- **In:** Needle
- **It uses:** `needle/files/paint.c` (`ink_box`, `ink_end`, `ink_start`, `ink_word` and 1 more); `golem/tools.c` (`copy`, `fill`, `give`, `take`); `lantern/look/pixels.c` (`dot`, `pixels_start`, `set_shades`, `show_cells`); `lantern/look/light.c` (`is_edge`, `shadow_start`, `shadow_words`); `lantern/look/shadow.c` (`wall_copy`, `wall_draw`); `lantern/look/sums.c` (`size_`, `sums_start`); `drivers/pointer/moves.c` (`pointer_wait`); `golem/screen.c` (`page_begin`); `needle/menu/lamp.c` (`word_add`); and 1 other scripts
- **Used by:** `needle/menu/place.c` (`light_anew`, `light_begin`, `light_close`, `light_words`); `needle/menu/does.c` (`read_begin`, `read_show`, `text_read`); `needle/menu/draw.c` (`light_draw`, `say_wrapped`)
- **It keeps:** `menu_tab`, `menu_page` (which tab, and which of its pages (a group: needle/menu/groups.c)); `menu_words`, `menu_words_many` (the pages that stand at the left: 20 letters for the name of each); `menu_group` (... and which group each of them is); `menu_from`, `menu_wide`, `menu_help`, `menu_help_wide` (in letters: the rows, and the explanation (a width of 0: there's none)); `light_there` (1 = there is a picture); `lamp_to_x`, `lamp_to_y` (where the lantern belongs now (in cells)); `tab_from`, `tab_to`, `page_y` (where each tab and page stands, in dots, for its line and the pointer)

| Piece | Line | What it does |
|---|---|---|
| `menu_tab_name` | 16 | the word of a tab. |
| `light_begin` | 25 | get everything ready. If this PC has no picture we can draw, the rows are there all the same. |
| `light_close` | 38 | give all the memory back. |
| `light_anew` | 46 | the screen was just emptied: so nothing of the picture is on it any more. (The text beside it stays untouched, because there our picture is black too.) |
| `light_words` | 49 | the words have changed (another tab, another page): lay them out. The page you're on is bigger, and the lantern belongs beside it. |
| `light_draw` | 70 | one picture. The lantern glides a bit towards its place, and all shadows with it. 1 = it isn't there yet. |
| `say_wrapped` | 94 | a text in lines of at most so many letters, broken at the spaces. It begins at this line and goes to "end" at most. Lines that are there already (after a new line) stay. The answer is the line after it. |
| `text_read` | 108 | show a longer text in place of the rows and the explanation, and let it be scrolled, until a key means something else. head: its big word. |
| `read_begin` | 136 | collect what a piece of code shows (it thinks it writes on the screen), and then show it here. |
| `read_show` | 138 | show what was collected. |

## `needle/menu/does.c`

Needle's menu: what its rows do

*It goes on in needle/menu/draw.c, needle/menu/place.c.*

Needle's menu: DO, EXTENSIONS, KEYS, GUIDE. Ctrl+E opens it everywhere

It has the same keys as SETTINGS in Lantern: q and e go to the next tab, Tab and page down to the next page, up and down choose, left and right change, Delete puts back how it came, and every other letter searches on all pages of the tab. Which rows there are: needle/menu/groups.c. How it looks: needle/menu/board.c.

- **In:** Needle
- **It uses:** `golem/tools.c` (`add`, `add_number`, `copy`, `give` and 3 more); `needle/extensions/heads.c` (`field`, `key_of`, `set_good`, `set_now` and 3 more); `needle/extensions/moments.c` (`clashes`, `ext_find`, `ext_path`, `ext_says` and 3 more); `needle/extensions/keys.c` (`ext_called`, `failed_file`, `key_number`, `key_text` and 2 more); `needle/extensions/given.c` (`copy_file`, `ext_new`, `ext_order`, `given_path` and 1 more); `needle/menu/pick.c` (`ask_text`, `ask_yes`, `draw_bar`, `say_note` and 1 more); `golem/screen.c` (`clear`, `show`, `show_line`, `show_number`); `needle/extensions/live.c` (`live_begin`, `live_compare`, `live_end`); `needle/extensions/switch.c` (`choose_key`, `ext_off`, `ext_switch_on`); and 10 other scripts
- **Used by:** `needle/menu/place.c` (`check_page`, `ext_do`, `ext_page`, `run_on_text` and 1 more)

| Piece | Line | What it does |
|---|---|---|
| `place_fresh` | 12 | something was switched, made or deleted: read all heads again. If a text is open, its extensions have to come out first; the editor puts them in again. |
| `ext_page` | 16 | everything about one of them, on a page of its own: made out of its first lines. |
| `check_page` | 44 | try all that are on: is each built and can it be opened, and does nothing clash? |
| `run_on_text` | 68 | run a command on the open text. What it changed in there is told to the others (undo wants to know), and counts as "not saved yet". |
| `ext_do` | 77 | an order about an extension: k says which one (the letters were once keys), h is E and its name. |
| `set_step` | 144 | the next choice (or the one before) of the setting that was just read. |
| `set_do` | 160 | a key on a row of SETTINGS: change that key or setting, or put it back as it came. |

## `needle/menu/draw.c`

Needle's menu: drawing the page, and waiting for a key

*It belongs to needle/menu/does.c, which says what all of it is about.*

- **In:** Needle
- **It uses:** `golem/tools.c` (`add`, `give`, `length`, `take`); `drivers/pointer/moves.c` (`pointer_column`, `pointer_row`, `pointer_wait`); `needle/files/paint.c` (`ink_box`, `ink_word`, `put_at`); `needle/menu/pick.c` (`draw_bar`, `pick_hidden`, `pick_shown`); `needle/menu/board.c` (`light_draw`, `say_wrapped`); `golem/screen.c` (`key_now`); `needle/extensions/keys.c` (`ext_called`); `needle/guide/buttons.c` (`button`); `needle/menu/about.c` (`row_about`)
- **Used by:** `needle/menu/place.c` (`menu_draw`, `menu_key`)
- **It keeps:** `menu_each` (how many lines from one row to the next: 2 if there's room); `menu_told`

| Piece | Line | What it does |
|---|---|---|
| `menu_lines` | 7 | how many lines there are for rows. |
| `menu_row_draw` | 9 | row i. The one you're on is white. |
| `menu_help_draw` | 17 | what the row you're on means. |
| `menu_draw` | 31 | rows, explanation, the search, and the line with the keys. |
| `menu_tell_page` | 51 | about a page of the menu: that chapter of the guide, or the group of extensions. |
| `menu_tell` | 57 | about a row, by its hidden word (needle/menu/groups.c): which page of the guide tells about it? |
| `menu_key` | 75 | wait for a key; meanwhile the lantern glides to its place. The arrow keys, and clicks on another row, are done here. |

## `needle/menu/groups.c`

Needle's menu: its pages, and the rows on each

*It goes on in needle/menu/about.c.*

What stands in Needle's menu: its pages (groups of extensions), the rows on each, and what each row means

The rows aren't written here one by one: most come out of the extensions' own first lines (needle/extensions/keys.c). Behind each row lies a hidden word that says what it is; its first letter:

```
  L a line, as if you had typed it (? = ask for the rest first)      C a command, by its name      Z check all      N a new one
  A what an extension can do with the open text: a letter for the extension, a letter for its key
  E an extension: on or off      G one that came along and that you deleted      O an order about the open extension (ext_do)
  K a key, S a setting: a letter for the extension, a letter for which one      I about an extension      P a page of the guide, by its name
```

- **In:** Needle
- **It uses:** `golem/tools.c` (`add`, `add_number`, `give`, `length` and 4 more); `golem/files.c` (`close`, `exists`, `next_in`, `open` and 1 more); `needle/extensions/keys.c` (`ends`, `ext_called`, `failed_file`, `key_text` and 1 more); `needle/extensions/moments.c` (`ext_find`, `ext_name`, `ext_path`, `ext_says` and 1 more); `needle/extensions/heads.c` (`field`, `key_of`, `set_now`, `set_read`); `golem/code/guides.c` (`guides_file`, `guides_whole`); `needle/extensions/given.c` (`given_path`, `same_file`); `needle/menu/pick.c` (`has_in`, `pick_add`); `needle/extend.c` (`put_short`); and 1 other scripts
- **Used by:** `needle/menu/place.c` (`group_name`, `group_of`, `menu_fill`, `menu_pages`)
- **On the pendrive:** `extensions\given`
- **It keeps:** `place_find` (what you typed to search); `place_text` (1 = a text is open); `place_ext` (the extension whose own page is open (right on it); "" = none); `guide_pages`

| Piece | Line | What it does |
|---|---|---|
| `group_name` | 16 | the big word for a page. |
| `group_of` | 32 | where an extension belongs. It can say so itself, with a line "// group: look" among its first ones. The ones that came along stand in this list, with the number of their group. All others are yours: MINE. |
| `place_add` | 51 | one more row, if it has what you search for in it: a name, so many letters wide, and what it is. |
| `hide_two` | 57 | the hidden word of a row with an extension and a number in it. |
| `go_rows` | 61 | where you can go from the screen where you type. |
| `command_rows` | 72 | the extensions that are commands. |
| `key_rows` | 79 | every key of the extensions of this group. acts: 1 = to do it now, on the open text; 0 = to choose another key. |
| `set_rows` | 94 | the settings of one extension: the name, how it is now, and a * if you changed it. |
| `ext_rows` | 106 | the extensions of a group. On MINE also: a new one, looking at all of them, and the ones you deleted. |
| `one_rows` | 129 | the page of one extension: its settings, its keys, and what can be done with it. |
| `guide_pages_read` | 152 | the names and titles of the chapters, out of guides\guides.txt: a line NAME/TITLE for each. It stays in memory as long as Needle is open. |
| `guide_rows` | 171 | what there is to read. |
| `group_rows` | 193 | put the rows of this page of the open tab into the list. |
| `menu_pages` | 201 | which pages does this tab have? Only those where something stands. want: the group to be on, if it's there. |
| `menu_fill` | 213 | the rows that are shown now: one extension's own, or what the search finds on all pages, or those of your page. |

## `needle/menu/lamp.c`

the words of Needle's menu as dots, for the light of Lantern to fall on

lantern/look/light.c makes the light, and asks for a list of all dots that belong to words: new_x and new_y (in 16ths of a dot), and new_word, whose dot it is. In Lantern grains of sand fly to these places. Here nothing flies: the dots are simply there.

- **In:** Needle
- **It uses:** `lantern/look/letters.c` (`glyph_half`, `letter_names`, `letter_of`)
- **Used by:** `lantern/look/shadow.c` (`ticks`); `needle/menu/board.c` (`word_add`)
- **It keeps:** `new_x`, `new_y`, `new_word`, `new_count`

| Piece | Line | What it does |
|---|---|---|
| `ticks` | 10 | the light may take the time it needs: in this menu nothing else moves. |
| `word_add` | 13 | a word as dots, its left edge at x, its top at y. big: how high its letters are, in dots. The answer: where it ends. (Each dot asks the letter's picture, twice as fine as it is, what lies there: so it can have any size.) |

## `needle/menu/pick.c`

a list on the whole screen, to choose from

The file manager, the menu, the info pages and the extensions all use this one. They fill the list, and say what a key does.

- **In:** Needle
- **It uses:** `golem/tools.c` (`add`, `add_number`, `give`, `is_number` and 3 more); `golem/screen.c` (`clear`, `color`, `cursor`, `key` and 2 more); `drivers/pointer/moves.c` (`pointer_row`, `pointer_wait`); `golem/play.c` (`play_over`); `needle/extend.c` (`put_short`); `needle/guide/buttons.c` (`button`)
- **Used by:** `needle/files/orders.c` (`ask_text`, `ask_yes`, `pick_end`, `pick_hidden` and 2 more); `needle/menu/place.c` (`ask_text`, `pick_begin`, `pick_end`, `pick_hidden` and 2 more); `needle/files/hangs.c` (`ask_yes`, `draw_bar`, `pick`, `pick_add` and 1 more); `needle/menu/does.c` (`ask_text`, `ask_yes`, `draw_bar`, `say_note` and 1 more); `needle/files/shelf.c` (`has_in`, `pick_begin`, `pick_hidden`, `pick_shown`); `needle/guide/guide.c` (`ask_text`, `draw_bar`, `say_note`, `wait_key`); `needle/extensions/given.c` (`ask_text`, `list_ask`, `say_note`); `needle/extensions/switch.c` (`ask_yes`, `draw_bar`, `say_note`); `needle/extensions/turns.c` (`ask_text`, `draw_bar`, `list_ask`); and 11 other scripts
- **It keeps:** `pick_rows`, `pick_count`; `pick_at`, `pick_top` (the row you are on, and the first row on the screen); `pick_note` (one line above the bar: what just happened. Shown once); `pick_drawn`; `asked_esc`; `reading`

| Piece | Line | What it does |
|---|---|---|
| `say_note` | 11 | a few words for the line at the bottom, shown with the next picture. |
| `pick_begin` | 14 | an empty list. 0 = no memory. |
| `pick_end` | 16 | the list closes. |
| `pick_shown` | 23 | what row i of the list shows. |
| `pick_hidden` | 25 | what belongs to a row but isn't shown, such as the whole path. |
| `pick_add` | 27 | one more row. |
| `draw_bar` | 34 | a text over the whole width of line y, filled up with spaces, so what was there is gone. |
| `draw_pick` | 41 | draw row i of a list to choose from, at line y. |
| `pick` | 50 | show the list, let the arrow keys move, and give back the first key that means something else (Enter, Esc, a letter). The row you were on is in pick_at. When you move by one, only two rows are drawn again, so it stays quick. |
| `ask_text` | 86 | a question on the line above the bar. What is in "to" already stands there, to change. 1 = you typed something, 0 = just Enter, or Esc (then asked_esc is 1). |
| `ask_yes` | 95 | a question where only the key y means yes. |
| `wait_key` | 103 | after something was shown: wait until you have read it. (reading: it is only collected, for the menu to show it: needle/menu/board.c) |
| `has_in` | 107 | is this text somewhere in that one? Big or small letters don't matter. |
| `list_ask` | 113 | a list to choose from, with a line to search in. The answer is the number of the row, 0 = Esc. |

## `needle/menu/place.c`

Needle's menu: opening it, and its keys

*It belongs to needle/menu/does.c, which says what all of it is about.*

- **In:** Needle
- **It uses:** `needle/menu/pick.c` (`ask_text`, `pick_begin`, `pick_end`, `pick_hidden` and 2 more); `needle/menu/does.c` (`check_page`, `ext_do`, `ext_page`, `run_on_text` and 1 more); `golem/tools.c` (`add`, `copy`, `length`, `lower`); `needle/menu/board.c` (`light_anew`, `light_begin`, `light_close`, `light_words`); `needle/menu/groups.c` (`group_name`, `group_of`, `menu_fill`, `menu_pages`); `needle/extensions/moments.c` (`ext_find`, `heads_read`); `needle/menu/draw.c` (`menu_draw`, `menu_key`); `golem/play.c` (`play_over`); `golem/screen.c` (`clear`); and 6 other scripts
- **Used by:** `needle/commands.c` (`menu_open`, `open_tabs`); `needle/editor/edit.c` (`open_tabs`); `needle/editor/lines.c` (`open_tabs`); `needle/files/orders.c` (`menu_open`); `needle/guide/guide.c` (`menu_open`)
- **It keeps:** `menu_want` (a group or an extension to begin with ("extensions look"); "" = none)

| Piece | Line | What it does |
|---|---|---|
| `menu_first` | 7 | the page to begin with: the wanted one. |
| `menu_enter` | 20 | Enter on a row. 1 = the menu closes: "line" is what to do now (or the open text is worked on already). |
| `open_tabs` | 53 | the menu. tab: which one is open first. line: on the command screen, a line to do afterwards comes back in it (then the answer is 1); 0 = a text is open. |
| `menu_open` | 113 | Needle's menu, as Ctrl+E opens it: on the tab you chose in its settings. 1 = a command was chosen, it's in "line". |
