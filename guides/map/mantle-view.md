# The map: `mantle/view/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 32

Made by `builder/guides.py` out of the code. Don't change it here.
9 scripts, 91 pieces.

## `mantle/view/card.c`

the room's picture card: its memory, and its doors

*It goes on in mantle/view/modes.c, mantle/view/paint.c, mantle/view/show.c.*

The picture card (VGA, ports 3c0 to 3df; big pictures): when the room shows pictures instead of letters

A PC's picture card is a piece of memory, and some switches that say how the dots on the glass come out of it. With letters, the memory begins at b8000, and mantle/view/screen.c does everything. This script is for pictures.

THE SWITCHES. The card from 1987 (VGA) has about 80 of them, in five groups. Each group has two doors: into the first goes the number of the switch, through the second its value.

```
  3c0, 3c1 the colours of the 16-colour pictures     3c4, 3c5 the order of the memory     3ce, 3cf how it's written and read     3d4, 3d5 sizes, and where the picture begins (mantle/chips/parts.c keeps those)
  3c7, 3c8, 3c9 the paint box: 256 colours, each made of red, green and blue from 0 to 63      3da "is the beam at the bottom now?" Programs wait for that before they change the picture
```

THE KINDS OF PICTURES

```
  letters        nothing to do here
  256 colours    320 by 200, one byte for each dot, one after the other from a0000 on ("mode 13h"). The room writes straight into the card's memory, and nobody is stopped
  four layers    16 colours ("mode 12h", 640 by 480): each dot has one bit in each of four layers, which all lie at the same place, a0000. The switches say into which layers a byte goes, and what's mixed with it.
                 That isn't memory any more, so the wall has no page there, and Mantle does each order itself (mantle/chips/decode.c). Also for 256 colours, when a program takes the layers apart ("mode X")
  old ones       4 or 2 colours, from 1981: ordinary memory at b8000 again
  big ones       up to 1024 by 768, with 8, 16 or 32 bits for each dot ("VESA"): the whole picture lies in one piece at e0000000, and the room writes straight into it
```

THE CARD'S MEMORY is the first 4 MB of the room's extra memory (mantle/chips/extra.c). The four layers lie there side by side: byte 0 of layer 0, 1, 2, 3, then byte 1 of each. So four bytes that belong together are one number. Everything it must remember is in extra memory too, so a room that waits or comes from a save shows the same picture.

ON OUR SCREEN: 30 times a second each line is compared with what was shown last. A line that changed is turned into dots of our screen, stretched until the picture fills the whole screen (mantle/view/stretch.c), and given to the firmware.

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`get32`, `get64`, `put32`, `put64`); `mantle/chips/pci.c` (`pci_part`, `pci_place`, `pci_wants`); `mantle/chips/steps.c` (`decode`, `decode_got`, `decode_next`); `mantle/chips/extra.c` (`extra`, `wall_shows`); `mantle/keeping/notebook.c` (`wall_forget`); `mantle/making/uefi.c` (`is_uefi`); `mantle/walls/memory.c` (`wall_line`)
- **Used by:** `mantle/bios/screen.c` (`card`, `card_big`, `card_big_put`, `picture_big_at` and 2 more); `mantle/view/modes.c` (`card`, `card_big_put`, `picture_has`, `picture_wall`); `mantle/view/show.c` (`card`, `card_big`, `card_big_put`, `picture_wall`); `mantle/making/uefi.c` (`card_big`, `card_big_put`, `picture_wall`); `mantle/view/paint.c` (`card`, `card_big`, `picture_kind`); `mantle/chips/plugs.c` (`picture_has`, `picture_outside`); `mantle/making/golem.c` (`card_big`, `picture_kind`)
- **It keeps:** `picture_all` (1 = everything must be drawn again); `wall_kind` (what's there now: 0 its memory, 1 the card's, 2 nothing); `wall_bank` (which piece of the card's memory); `wall_open` (1 = for a moment there's an ordinary page, because of an order that decode doesn't know)

| Piece | Line | What it does |
|---|---|---|
| `picture_big_at` | 41 | where the room finds a big picture. Other systems may move it: it's one of the wishes in the list of parts (mantle/chips/pci.c). |
| `card` | 43 | the numbers of the pretend graphics card. |
| `card_big` | 45 | one of the bigger ones. |
| `card_big_put` | 47 | write it. |
| `picture_kind` | 51 | which kind of picture is it now? The switches say so, whoever set them. |
| `picture_wall` | 67 | put behind a0000 what belongs there now. |
| `card_four` | 84 | four bits become four bytes: a 1 becomes 255. |
| `card_mix` | 86 | put new dots over old ones: instead of them, or mixed in one of three ways. |
| `layers_write` | 95 | the room writes a byte. The card has four ways for that: 0 = the byte, or a fixed colour; 1 = what was read last; 2 = the byte is a colour; 3 = a fixed colour, and the byte says which dots. |
| `layers_read` | 111 | the room reads a byte. The card always takes all four, and keeps them; the room gets one, or the answer to "which dots have this colour?" |
| `picture_outside` | 119 | the room reached for a place without a page. 1 = that was mine, and it's answered. |
| `picture_has` | 153 | is this port one of the card's? |

## `mantle/view/letters.c`

letters inside pictures, as the BIOS draws them

With letters on the screen, the picture card itself knows their shapes. In a picture there are only dots, so somebody must draw them. Old programs leave that to the BIOS ("write an A here", also in a picture), or ask it where the shapes lie, and draw them themselves. So the room gets a list of shapes, in the BIOS's part of its memory: at f9000 each letter is 8 rows of dots, at f8000 it's 16 rows (each row twice). The shapes are our own: 5 dots wide and 7 high, for the 95 ordinary letters, from the space (32) to ~ (126). One byte is one row, and its highest bit is the dot at the left.

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`copy`, `fill`); `mantle/view/paint.c` (`picture_look`, `picture_place`); `mantle/bios/screen.c` (`dot_there`)
- **Used by:** `mantle/bios/screen.c` (`letter_draw`, `letters_step`, `letters_up`); `mantle/bios/bios.c` (`letters_rom`)
- **It keeps:** `rom_letters`; `letters_rows`

| Piece | Line | What it does |
|---|---|---|
| `letters_rom` | 51 | put the shapes into the room's memory. (What isn't an ordinary letter becomes a full block: 219; or stays empty.) |
| `letters_step` | 61 | how many lines a letter has in this picture: the BIOS's own notes say it (485). |
| `letter_draw` | 64 | letter l in column x of row y. Bit 128 of the colour: mixed with what is there, else on black. |
| `letters_up` | 78 | the whole picture up by n rows of letters; below it comes black. n = 0: all of it black. (letters_rows: how often that was done. Whoever writes a long text looks at it: mantle/bios/screen.c, call_screen) |

## `mantle/view/modes.c`

the room's picture card: its numbers, and which size it shows

*It belongs to mantle/view/card.c, which says what all of it is about.*

- **In:** Mantle, Danger
- **It uses:** `mantle/view/card.c` (`card`, `card_big_put`, `picture_has`, `picture_wall`); `golem/tools.c` (`copy`, `fill`); `mantle/chips/chips.c` (`room_ticks`); `mantle/chips/extra.c` (`extra`); `mantle/walls/may.c` (`may_not_draw`)
- **Used by:** `mantle/bios/screen.c` (`big_mode`, `paint`, `picture_big`, `picture_mode`); `mantle/chips/plugs.c` (`picture_in`, `picture_out`); `mantle/view/show.c` (`big_mode`, `picture_mode`); `mantle/walls/tricks.c` (`picture_mode`)
- **It keeps:** `modes_`; `mode_greys`; `mode_steps`; `big_numbers`; `big_wide`, `big_high`, `big_bits`

| Piece | Line | What it does |
|---|---|---|
| `card_says` | 5 | the room reads one of the card's doors. |
| `card_told` | 35 | the room writes to one. |
| `picture_in` | 71 | the same, for more bytes at once. |
| `picture_out` | 82 | for writing. |
| `paint` | 117 | give number i of the palette its colour. |
| `paint_box` | 120 | fill the paint box. 0 = 64 mixtures (each of red, green, blue has a strong bit and a weak one) 1 = the 16 old colours 2 = those, 16 greys, and then nine circles of 24 colours: from blue over red and green back to blue. |
| `picture_mode` | 150 | set all switches for this mode. 0 = there's no such mode. |
| `big_mode` | 192 | how wide, how high and how many colours big mode number so and so has. 0 = there's none. |
| `picture_big` | 207 | switch to one of the big pictures. |

## `mantle/view/page.c`

a room that shows letters, over the whole screen

A PC's text screen is 25 lines of 80 letters. The firmware can only write letters of one size, 8 dots wide and 19 high, so on the Dell such a room was a small box in the middle of the black. (His words, 27 Dec 2026: "make the screen bigger inside the mantle". Rooms with a picture fill the screen already, mantle/view/stretch.c.) So here the letters are painted, dot by dot, as big as the screen allows: on the Dell 17 dots wide and 27 high. "true shape yes" keeps the shape of an old screen, 4 to 3.

WHOSE SHAPES? The firmware's own: once, before the first letter, a line with all of them is written at the top, and read back from the screen. If that doesn't work, it's the coarse ones that rooms get from us (rom_letters, mantle/view/letters.c).

Everything is black or white, as before: a light ground turns a letter round. The lines and blocks that old programs draw their boxes with aren't letters, and the firmware has no answer for them here: they're drawn as what they are, lines and blocks.

Without a screen that can show pictures it stays as it was: the firmware writes the letters (screen_draw, mantle/view/screen.c).

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`ask`, `fill`, `get32`, `get64` and 2 more); `mantle/view/show.c` (`picture_draw`, `picture_hand`, `picture_open`); `golem/screen.c` (`color`, `cursor`); `mantle/chips/chips.c` (`ticks`); `mantle/view/paint.c` (`picture_look`); `mantle/walls/may.c` (`may_shape`)
- **Used by:** `mantle/view/screen.c` (`our_color`, `screen_from`, `screen_letters`, `whole_draw`); `mantle/begin.c` (`screen_letters`); `mantle/making/linux.c` (`screen_letters`)
- **It keeps:** `page_shapes` (94 letters from ! to ~, 19 rows each; the lowest bit is the dot at the left); `page_has` (1 = they are there); `letters_on` (1 = our screen shows letters painted here, 0 = something else); `cell_wide`, `cell_high`, `page_x`, `page_y` (how big one letter is, and where the first one begins); `page_blink` (where the cursor stands on our screen now (its place + 1; 0 = nowhere)); `shown_` (what we showed last); `page_arms`; `line_until`

| Piece | Line | What it does |
|---|---|---|
| `our_color` | 26 | its sixteen colours as our three looks. |
| `screen_from` | 28 | which place of the screen's memory is shown at the top left, counted in letters. |
| `screen_letters` | 30 | where its letters lie in its memory. |
| `page_learn` | 33 | get the shapes. The line is wiped afterwards, because the whole screen is painted next. |
| `page_sign` | 62 | is this dot of a cell lit, for a sign that is no letter? x, y: which dot of the cell. |
| `page_dot` | 81 | is this dot of letter l lit? |
| `page_row` | 89 | paint n letters of line y, from place x on. "at" is where the cursor is to be seen (its place + 1). |
| `page_fit` | 107 | how big can a letter be, and where does the page lie? All around it is black. |
| `page_draw` | 118 | show what changed (or everything). 0 = this screen can't show pictures. |
| `whole_draw` | 144 | what the room shows, over the whole screen: its picture, or its letters. 0 = this screen can only show letters of the firmware's. |

## `mantle/view/paint.c`

the room's picture card: drawing what it shows

*It belongs to mantle/view/card.c, which says what all of it is about.*

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`copy`, `get16`, `get32`); `mantle/view/card.c` (`card`, `card_big`, `picture_kind`); `mantle/chips/extra.c` (`extra`); `mantle/walls/may.c` (`may_not_draw`)
- **Used by:** `mantle/view/show.c` (`paints_ready`, `picture_look`, `picture_place`); `mantle/bios/screen.c` (`picture_look`, `picture_place`); `mantle/view/letters.c` (`picture_look`, `picture_place`); `mantle/view/page.c` (`picture_look`); `mantle/view/stretch.c` (`picture_paint`)
- **It keeps:** `picture_is`, `picture_wide`, `picture_high`, `picture_line`, `picture_from`, `picture_long`; `picture_split`; `to_screen`, `our_wide`, `our_high` (the firmware's list for pictures, and our screen in dots); `picture_was`, `picture_dots`, `picture_size`; `picture_paints` (the paint box, in our screen's colours); `paint_wide` (how many dots of a line fit on our screen); `dots_x`, `dots_y`, `dots_more_x` (where it lies on our screen, and how often each dot is put out); `dot_n`, `dot_to`

| Piece | Line | What it does |
|---|---|---|
| `picture_look` | 17 | which picture does the room show now? 0 = letters. |
| `picture_place` | 56 | where line y of the picture lies in our memory. 0 = nowhere (then it's black). |
| `dot` | 72 | put a dot of this colour out, as often as the picture is made bigger. |
| `picture_paint` | 81 | turn one line into dots of our screen. |
| `paints_ready` | 109 | our screen's colours for the paint box. With 16 colours or fewer there's a list in between: colour n is paint so-and-so. |

## `mantle/view/screen.c`

the room's screen on ours, and your keys into the room

THE SCREEN: a PC's text screen is 25 lines of 80 letters, and lies in its memory at b8000: two bytes for each, the letter and its colour. 30 times a second Mantle compares it with what it showed last, and shows only what changed. Colours become black and white: a dark ground stays black, a light one turns the letter round.

Linux moves the picture up by telling the screen "begin further down", instead of moving all letters. Where it begins is in the screen's numbers 12 and 13.

THE KEYS: the firmware gives us letters, but a room wants what a real keyboard says: the number of the key, first pressed (n), then let go (n + 128), and the Shift or Ctrl key around it. So each letter is turned into that. A few keys are Mantle's own; the line under the room says which. Esc is both: short it's the room's, held it calls Lantern (further down).

- **In:** Mantle, Danger
- **It uses:** `golem/screen.c` (`clear`, `color`, `cursor`, `key_now` and 5 more); `golem/tools.c` (`alarm_clock`, `ask`, `fill`, `get64` and 4 more); `mantle/view/page.c` (`our_color`, `screen_from`, `screen_letters`, `whole_draw`); `mantle/chips/mouse.c` (`mouse_look`, `mouse_moved`); `mantle/chips/parts.c` (`key_put`, `key_take`); `golem/play.c` (`play_over`); `mantle/chips/chips.c` (`ticks`)
- **Used by:** `mantle/view/typing.c` (`esc_over`, `plain_keys`, `screen_draw`, `screen_line` and 2 more); `mantle/keeping/swap.c` (`esc_ms`, `hurry_heard`, `hurry_on`); `mantle/bios/keys.c` (`plain_keys`, `shift_keys`); `mantle/making/run.c` (`screen_draw`, `screen_keys`); `mantle/start.c` (`keys_test`, `keys_test_note`); `mantle/begin.c` (`key_into`)
- **On the pendrive:** `mantle\keys-trying`
- **It keeps:** `desk` ((golem/open/program.c: what lies where on the desk)); `under_line` (what the line under the room says); `left_`, `top_` (where the room begins on our screen); `in_picture` (1 = our screen shows a picture of the room now, or its letters painted (whole_draw)); `esc_first`, `esc_last`, `esc_again` (when it went down (0 = nothing waits); when it came last; how often it came again); `esc_row` (when the last five came); `key_was`, `key_last`, `key_five`, `key_row`; `play_up`

| Piece | Line | What it does |
|---|---|---|
| `screen_place` | 23 | where on our screen the room's 80 by 25 letters stand. |
| `screen_line` | 32 | the line at the bottom of the screen that belongs to Mantle. |
| `screen_draw` | 47 | show what changed (or everything). Letters next to each other with the same colour go together: every question to the firmware takes time. |
| `plain_keys` | 87 | the letter of key i. |
| `shift_keys` | 89 | which letter a key gives together with Shift. |
| `key_fits` | 95 | is there room for so many bytes of keys? |
| `key_press` | 97 | press a key, and let it go. |
| `far_key` | 99 | the same for keys that came later (arrows and so on): they have 0xe0 in front. |
| `key_into` | 101 | a key of ours as the keys that a PC keyboard would send for it. |
| `esc_ms` | 190 | how long ago something about Esc happened, in thousandths of a second. |
| `esc_short` | 192 | it was short: into the room with it. |
| `esc_came` | 200 | the firmware says Esc. 1 = it's clear already: that's for Mantle. |
| `esc_held` | 216 | is it clear by now? 1 = held. |
| `key_counts` | 227 | was the same key pressed five times within two and a half seconds? Then key_five is 1. (Only "mantle keys" asks for it: |
| `esc_over` | 239 | Lantern is coming. Wait until the key is up, or its repeating would go into Lantern. (At most a second and a half; the steps are counted too, so it ends even if the count of ticks stood still.) |
| `hurry_heard` | 256 | was the pendrive pulled out just now? Golem writes a 1 on the desk then, and switches the PC off after 5 seconds if nobody answers (golem/keeps/pulled.c). So the answer, a 2, is written at once and not only when the saving is done: |
| `hurry_on` | 262 | is the pendrive out, and we have said that we know it? |
| `screen_keys_only` | 264 | the same without looking at the mouse first. |
| `screen_keys` | 283 | which key was pressed? The mouse is looked at too. |
| `keys_test_note` | 291 | where that note lies. |
| `keys_test` | 293 | does every letter arrive in a room as the same one? |

## `mantle/view/show.c`

the room's picture card: opening, closing, and each beat

*It belongs to mantle/view/card.c, which says what all of it is about.*

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`ask`, `copy`, `fill`, `get32` and 4 more); `mantle/view/stretch.c` (`stretch_end`, `stretch_fit`, `stretch_line`, `stretch_needs` and 1 more); `mantle/view/card.c` (`card`, `card_big`, `card_big_put`, `picture_wall`); `mantle/chips/pci.c` (`pci_part`, `pci_place`, `pci_wants`); `mantle/keeping/notebook.c` (`noted`, `wall_forget`, `wall_notes`); `mantle/view/paint.c` (`paints_ready`, `picture_look`, `picture_place`); `mantle/view/modes.c` (`big_mode`, `picture_mode`); `mantle/chips/extra.c` (`extra`); `mantle/making/uefi.c` (`is_uefi`); and 1 other scripts
- **Used by:** `mantle/chips/plugs.c` (`picture_beat`, `picture_start`, `picture_wake`); `mantle/view/page.c` (`picture_draw`, `picture_hand`, `picture_open`); `mantle/making/run.c` (`picture_close`)
- **It keeps:** `picture_wrote`, `picture_blind`; `pictures_shown` ((for tests: how many lines were handed over))

| Piece | Line | What it does |
|---|---|---|
| `picture_hand` | 6 | hand the firmware these lines of our dots. |
| `picture_close` | 13 | our own memory for showing it. It holds what the room showed, so it's wiped before it goes back. |
| `picture_open` | 24 | get the real screen ready for the room's picture. |
| `picture_pages` | 49 | which pages of the big picture did the room write on since the last time? The processor notes that in the wall (mantle/keeping/notebook.c, wall_notes), and here the notes are read and wiped. So a picture that stands still costs nothing: |
| `picture_draw` | 66 | show what changed. 0 = the room shows letters now (or our screen can't show pictures). |
| `picture_start` | 109 | a new room: the card is as after switching on. |
| `picture_careful` | 119 | what is remembered about a big picture may come from a save, and somebody could have written that by hand. Golem divides by these numbers, and reads where they say: so only a real mode, whole, is believed. |
| `picture_wake` | 133 | a room goes on: the wall is new, so show it again what it saw |
| `picture_beat` | 135 | an order that decode didn't know had its moment: put the wall for the picture up again. |

## `mantle/view/stretch.c`

the room's picture card: the picture over the whole screen

*It belongs to mantle/view/card.c, which says what all of it is about.*

A room's picture is mostly smaller than our screen: Windows XP shows 800 by 600 dots, the Dell has 1366 by 768. So it's stretched until it fills the whole screen, down to the empty lines at the bottom (the dent). With "true shape yes" in the room's settings it keeps its shape instead, and stays black at the sides.

HOW: each dot of our screen covers a small piece of the room's picture. Mostly that piece lies inside one of its dots, and takes its colour. Where it lies across the border of two, the colours are mixed, as much of each as is covered. So letters stay sharp, and all their lines are equally thick. Which dot, and how much of the next one, is worked out once for each column and each line of our screen (stretch_x, stretch_y: the lower half is the number of the dot, the upper half how much of the next one, 0 to 256). First a line is stretched to the side, then two such lines are mixed. Lines that are needed again are kept.

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`copy`, `fill`, `give`, `take`); `mantle/view/paint.c` (`picture_paint`); `mantle/walls/may.c` (`may_shape`)
- **Used by:** `mantle/view/show.c` (`stretch_end`, `stretch_fit`, `stretch_line`, `stretch_needs` and 1 more)
- **It keeps:** `stretch_x`, `stretch_y`, `stretch_new`, `stretch_raw`, `stretch_rows`; `stretch_has` (which lines of the room's picture lie ready in stretch_rows); `stretch_wide`, `stretch_high` (so big it is on our screen)

| Piece | Line | What it does |
|---|---|---|
| `stretch_end` | 19 | give the memory back, wiped: it held a bit of what the room showed. |
| `stretch_start` | 26 | the memory for it. 0 = there isn't enough. |
| `stretch_list` | 34 | n dots become m: for each of the m, which of the n, and how much of the next one. |
| `stretch_fit` | 43 | how big does it get, and where does it lie? Then the two lists. |
| `stretch_mix` | 56 | two colours, two dots at once: so much of the second (0 to 256). |
| `stretch_row` | 63 | line y of the room's picture, stretched to the side. Two of them are kept: line y and the next one always have different places. |
| `stretch_needs` | 80 | does it show something of a line that changed? |
| `stretch_line` | 85 | line y of our screen into "to". |

## `mantle/view/typing.c`

a room to type in: screen, keys, clock, Esc, saves

A little program runs in this room, and believes that it has a whole PC for itself: it writes letters into the screen's memory, asks the keyboard for keys, and shows the time from the clock. It's there to try all of that. Later a real system takes its place.

Esc held down for half a second: the room stands still, and Lantern comes up over its last picture. F12 does the same at once, whatever Esc does. (A short press of Esc is the room's own: mantle/view/screen.c.) GO ON in Lantern's menu (or: mantle room) goes on, exactly where it was.

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`add`, `alarm_clock`, `ask`, `copy` and 8 more); `mantle/making/run.c` (`how_it_ended`, `room_end`, `room_make`, `room_pause` and 2 more); `mantle/view/screen.c` (`esc_over`, `plain_keys`, `screen_draw`, `screen_line` and 2 more); `mantle/walls/may.c` (`may_again`, `may_minutes`, `may_name`, `may_same` and 1 more); `golem/screen.c` (`clear`, `show`, `show_line`); `mantle/keeping/saves.c` (`newest_save`, `save_pick`, `save_room`); `mantle/chips/chips.c` (`ticks`, `watch_start`); `mantle/keeping/load.c` (`load_last`, `load_room`); `mantle/keeping/note.c` (`note_find`, `note_wipe`); and 9 other scripts
- **Used by:** `mantle/making/go.c` (`room_end_waiting`, `room_session`); `mantle/start.c` (`room_session`, `typing_start`); `mantle/walls/proof.c` (`room_end_waiting`, `typing_start`); `mantle/making/danger.c` (`room_session`); `mantle/trials/link.c` (`room_end_waiting`)
- **On the pendrive:** `mantle\trying`
- **It keeps:** `typing_program`; `say_line`; `page_kept`

| Piece | Line | What it does |
|---|---|---|
| `greeting` | 33 | what the first room says to you. |
| `typing_start` | 39 | a new room, with the program, its two tables of letters and the greeting. |
| `keys_line` | 49 | the line under a room, with the keys that work there. |
| `say_two` | 56 | two texts on that line. |
| `room_end_waiting` | 59 | throw away a room that stands still: there's no engine to switch off. |
| `page_away` | 64 | put Mantle's page aside, before the room gets the screen. |
| `page_back` | 65 | and show it again. |
| `page_away_end` | 67 | a room's end: first the page goes, then the end: the report of a virus room is written on it. |
| `picture_forget` | 73 | the copy isn't needed any more. It's what the room showed, so it's wiped. |
| `picture_keep` | 82 | keep the room's last picture: Lantern shows it behind the sand while the room waits. |
| `room_over` | 94 | the room ended, or is thrown away: its last moment goes too, or it would come back from there. But if it fell over (crashed), or what it wrote couldn't be put into its disk, the last moment stays: then you can still go back. |
| `room_keeps` | 105 | Lantern comes, and the room stands still: its last moment is written down by itself. "hurry": the pendrive was pulled out: no key can stop it. The answer: 1 = it's safe on the pendrive (or there's nothing to save), 0 = no, 2 = you stopped it. |
| `room_session` | 115 | you're in the room, until Esc, or until it's thrown away. "waiting" is where the note of a waiting room is (0 = there is none). The answer is the same for next time. kind: |
