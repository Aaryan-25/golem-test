# The map: `needle/editor/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 31

Made by `builder/guides.py` out of the code. Don't change it here.
3 scripts, 24 pieces.

## `needle/editor/draw.c`

the notepad: how it looks, and waiting for a key

*It belongs to needle/editor/lines.c, which says what all of it is about.*

- **In:** Needle
- **It uses:** `golem/tools.c` (`add`, `add_number`, `ask`, `copy` and 8 more); `golem/screen.c` (`cursor`, `key`, `key_now`, `key_within` and 3 more); `needle/editor/lines.c` (`draw_piece`, `hidden`, `line_before`, `margin_of` and 3 more); `drivers/pointer/moves.c` (`pointer_begin`, `pointer_here`, `pointer_look`, `pointer_wait`); `needle/extend.c` (`line_end`, `line_start`, `note_write`, `put_short`); `needle/extensions/turns.c` (`live_before`, `live_call`, `live_change`, `live_moment`); `drivers/pointer/arrow.c` (`pointer_hide`, `pointer_show`); `golem/files.c` (`exists`, `read_file`); `needle/extensions/heads.c` (`key_of`, `needle_set`); and 3 other scripts
- **Used by:** `needle/editor/edit.c` (`draw_text`, `leave_text`, `next_key`, `read_text` and 1 more); `needle/extensions/turns.c` (`draw_text`)
- **It keeps:** `row`, `row_look`, `look_there` (look_there: did an extension say how this line looks?); `owner_left`, `owner_right`; `shift` (without wrapping: how far long lines are moved left); `cursor_x` (how far the cursor is into its line); `drawn_rows`, `drawn_line`; `pointer_owner`, `pointer_busy`

| Piece | Line | What it does |
|---|---|---|
| `draw_row` | 7 | one row of the text on line y of the screen: the letters from p up to r. "start" and e are the start and end of its line, number is the line's number (0 = it's not the first row of its line). p = NO_LINE: an empty row. |
| `panel_owner` | 33 | the panels beside the text. Several extensions may have a panel on the same side (beside and live): the first one that wants to be there now gets the place. |
| `panel_wide` | 35 | does an extension want a strip of the screen beside the text, and how wide? At most half of the screen. |
| `draw_panel` | 46 | draw that strip: the extension is asked for each row. |
| `type_in` | 59 | Needle's own changes: take "remove" letters away at the cursor, put one letter in "times" times. Then tell the extensions. |
| `read_text` | 70 | put a file into the open text. Files from Windows end their lines with two signs; one is enough. |
| `draw_bottom` | 81 | the bottom line: the name, the line number, what the extensions add, the keys, and what one of them just told. |
| `leave_text` | 105 | may we go? First the extensions are asked (save does it). If the text is still not saved then, and nobody saw to it, Needle asks. |
| `draw_text` | 123 | put the text on the screen: 1. how much room is there beside the panels and the margin? 2. is the cursor still on the screen? If not, move the screen ("top") 3. draw: |
| `pointer_tell` | 195 | tell the extension that draws the pointer where it is, or that it's away. |
| `text_wait` | 206 | wait for a key, or for time to pass. If an extension looks after the pointer (bigspider), it's called again and again meanwhile. |
| `next_key` | 227 | wait for a key (or take one that an extension wants to be pressed). Meanwhile, every second, those that want to know are told how long it has been quiet. |

## `needle/editor/edit.c`

the notepad: the pointer, the keys, and the command edit

*It belongs to needle/editor/lines.c, which says what all of it is about.*

- **In:** Needle
- **It uses:** `needle/editor/draw.c` (`draw_text`, `leave_text`, `next_key`, `read_text` and 1 more); `needle/extend.c` (`line_end`, `line_start`, `number_in`, `put_short` and 1 more); `needle/extensions/turns.c` (`live_after`, `live_before`, `live_call`, `live_key` and 1 more); `golem/tools.c` (`copy`, `give`, `same_bytes`, `take`); `needle/editor/lines.c` (`line_before`, `next_line`, `row_end`); `needle/extensions/live.c` (`any_marked`, `live_begin`, `live_end`); `drivers/pointer/moves.c` (`pointer_column`, `pointer_row`); `golem/screen.c` (`clear`, `show`); `needle/extensions/heads.c` (`key_of`, `needle_set`); and 4 other scripts
- **Used by:** `needle/menu/does.c` (`edit`, `open_already`); `needle/commands.c` (`edit`); `needle/extensions/build.c` (`edit`); `needle/files/orders.c` (`edit`); `needle/guide/guide.c` (`edit`)
- **It keeps:** `point_from`, `point_marks`; `open_names`, `open_deep`

| Piece | Line | What it does |
|---|---|---|
| `place_under` | 7 | which place of the text is under the arrow? It goes through the rows as draw_text does. NO_LINE = it isn't over the text. |
| `point_at` | 35 | the button went down (or moved while it was held). A click puts the cursor there. Holding and moving marks the letters in between: the extension "select" does that, as if you had pressed its key at the first place, and gone to the last one. |
| `open_already` | 55 | is this text open, here or in a text that was put aside? Opening it twice would mean two copies, and the one saved last would wipe out the other. (open_names: the names of all that are open, the newest last.) |
| `edit_one` | 71 | open this text, and stay in it until it's closed. |
| `edit` | 150 | open a text. When you leave it for another one (an extension can do that), that one is opened, and so on. |

## `needle/editor/lines.c`

the notepad: lines and rows

*It goes on in needle/editor/draw.c, needle/editor/edit.c.*

Edit: a bare notepad By itself it can show a text, move through it, type and delete, and nothing else. Saving, undo, finding and the line numbers are extensions. At each moment where one could step in, Needle asks needle/extensions/live.c.

- **In:** Needle
- **It uses:** `golem/screen.c` (`color`, `show_n`); `needle/extend.c` (`line_end`, `line_start`); `golem/tools.c` (`length`); `needle/extensions/turns.c` (`live_call`); `needle/menu/place.c` (`open_tabs`)
- **Used by:** `needle/editor/draw.c` (`draw_piece`, `hidden`, `line_before`, `margin_of` and 3 more); `needle/editor/edit.c` (`line_before`, `next_line`, `row_end`)
- **It keeps:** `place_restart` (it switched extensions on or off, or opened another text); `margin_wide`, `margin_all`; `margin_now`; `left_wide`, `right_wide`, `pad`, `row_room`

| Piece | Line | What it does |
|---|---|---|
| `margin_of` | 18 | how wide is what extensions put to the left of this line? |
| `hidden` | 37 | is this place in a hidden piece? Then the start of the line after it, else 0. |
| `next_line` | 45 | the next (or last) line that is shown. NO_LINE = there is none. |
| `line_before` | 52 | the beginning of the line before this one, leaving out lines that an extension has hidden (fold). |
| `row_end` | 58 | a row begins at p, its line ends at e: where does the row end? |
| `rows_of` | 65 | over how many rows of the screen a line goes, when long lines are wrapped. |
| `draw_piece` | 68 | show letters that all look the same. |
