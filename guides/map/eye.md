# The map: `eye/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 31

Made by `builder/guides.py` out of the code. Don't change it here.
3 scripts, 53 pieces.

## `eye/draw.c`

dots, lines, curves, words and boxes on the screen

The picture is made in ordinary memory: one byte for each dot, 0 is black and 255 is white, and there is nothing in between. "Less bright" is made with fewer dots: that is what "light" means (0 to 256: how many of 256 dots are there), so it looks like dust. When the picture is finished, only what is different from the last one is handed to the firmware, which puts it on the screen.

- **In:** Eye, Spider
- **It uses:** `golem/tools.c` (`add`, `add_number`, `ask`, `copy` and 6 more); `golem/screen.c` (`pause`)
- **Used by:** `eye/pages/live.c` (`box`, `box_empty`, `copy_page`, `empty_page` and 13 more); `spider/start.c` (`box_empty`, `dot`, `draw_end`, `draw_start` and 8 more); `eye/pages/strings.c` (`box`, `box_empty`, `edge`, `empty_page` and 6 more); `eye/pages/ring.c` (`arc`, `box_empty`, `curve`, `own_number` and 5 more); `eye/start.c` (`copy_page`, `draw_end`, `draw_start`, `empty_page` and 5 more); `eye/look/gaze.c` (`bend`, `cosine`, `dot`, `down` and 4 more); `eye/pages/files.c` (`box`, `edge`, `empty_page`, `line` and 4 more); `eye/pages/health.c` (`box`, `edge`, `empty_page`, `line` and 4 more); `eye/rename/page.c` (`box`, `box_empty`, `empty_page`, `line` and 3 more); and 9 other scripts
- **It keeps:** `name_picture`; `picture` (the firmware's list for the picture); `wide_`, `high`; `across`; `page`, `shown`, `under`; `to_pixels` (the same in the firmware's own way, 4 bytes for each dot); `order_ticks`; `watch`, `ticks_ms`; `ink` (255 = we draw white, 0 = we draw black); `hide_x`, `hide_y`, `hide_w`, `hide_h`; `quarter`; `mid_x`, `mid_y` (the middle of the ring)

| Piece | Line | What it does |
|---|---|---|
| `draw_start` | 19 | find the screen, and take the memory. 0 = this PC has no picture we can draw. |
| `draw_end` | 34 | give the pictures back. |
| `copy_page` | 37 | a whole picture, 8 dots at a time. |
| `empty_page` | 42 | a black page. |
| `show_page` | 45 | put it on the screen. For every strip of 16 lines, the part between the first and the last dot that changed. |
| `ticks` | 72 | how many ticks the processor has counted since it was switched on. |
| `watch_start` | 74 | get the stopwatch ready, and measure how many ticks a thousandth of a second has. |
| `dot` | 87 | one dot in the colour that "ink" says. Outside the screen, or in the box where nothing is drawn, nothing happens. |
| `own_number` | 92 | every dot has a number of its own from 0 to 255, always the same one. |
| `dust` | 97 | a dot, but only by chance: "light" says how likely. |
| `down` | 99 | divide by 2 to the power n, also below zero. |
| `part` | 101 | a : b, also when a is below 0. |
| `size_` | 103 | how big it is, without the minus. |
| `line` | 106 | from one place to another. It counts in 65536ths of a dot. |
| `bend` | 115 | a place on a curve that starts at a, leans towards b, and ends at c. t goes from 0 to 256. |
| `curve` | 117 | the whole curve, or the piece between t = from and t = to. |
| `thread` | 126 | a string from one side to the other, like an S: flat at both ends. |
| `box` | 134 | a full one. |
| `box_dust` | 136 | a soft grey box, made of single dots. |
| `box_empty` | 141 | wipe a box. |
| `edge` | 143 | the four sides of a box. |
| `letter_` | 151 | one letter. big = how many dots for each dot of its shape. |
| `words` | 162 | at most "most" letters of a text; if it's longer, the last two are dots. |
| `words_big` | 168 | a text in letters of double size. |
| `words_right` | 170 | a text that ends at x. |
| `words_turned` | 172 | black letters on a white bar of w dots. |
| `row` | 177 | one row of a list; the one you are on is turned round. |
| `short_size` | 183 | 512, 4.2K, 17M: a number of bytes in few letters. |
| `spaces` | 192 | fill a text up to n letters (or cut it there), so what comes next stands in a column. |
| `turn_start` | 199 | work out a quarter of a turn, once. |
| `quarter_at` | 208 | look up the quarter circle, and between two entries take what lies between. |
| `sine` | 213 | how high a point is that has gone the angle a around a circle. 4096 is once around. |
| `cosine` | 221 | the same for how far to the right. |
| `round_x` | 225 | where the point at angle a, r dots from the middle of the ring, lies from left to right. (round_y: from top to bottom.) |
| `round_y` | 227 | how high a point lies at angle a, r steps from the middle. |
| `arc` | 229 | a piece of a circle. |
| `ray` | 235 | a line from the middle outwards. |

## `eye/letters.c`

small letters, 8 dots wide and 16 high

The firmware's own letters are grey, and can't be mixed with a picture. These are ours to draw, pure white or pure black. The shapes are the font Spleen 8x16, Copyright (c) 2018-2026 Frederic Cambus, under the BSD 2-clause licence (free to use, change and pass on, as long as this notice stays; it comes without any warranty: https://github.com/fcambus/spleen/blob/master/LICENSE). Two numbers for each letter, from the space to ~. The first is its upper 8 rows, the second its lower 8. A row is one byte, its lowest bit is the dot at the left.

- **In:** Lantern, Eye, Spider
- **It keeps:** `small_letters`

## `eye/start.c`

the start of Eye, and the keys

While something moves it draws about 30 pictures a second. When nothing moves it only waits for a key, so the processor rests.

EYE STAYS OPEN. Golem has to look on GitHub now and then, and one program can't work while another one does. So Eye calls Golem, at the place where Golem begins (eye_asks, golem/open/others.c), and the firmware's timer interrupts Golem again and again: then Eye draws one picture (busy_draw). It's the way Lantern does it (lantern/start/close.c). Eye closes only for something that needs the whole screen, and afterwards it comes back.

- **In:** Eye
- **It uses:** `golem/tools.c` (`add`, `add_number`, `alarm_clock`, `ask` and 12 more); `eye/draw.c` (`copy_page`, `draw_end`, `draw_start`, `empty_page` and 5 more); `golem/screen.c` (`call_other`, `color`, `key`, `key_now` and 4 more); `eye/pages/strings.c` (`choose_def`, `find_names`, `strings_draw`, `strings_key` and 2 more); `eye/pages/borrowed.c` (`borrowed_draw`, `borrowed_end`, `borrowed_key`, `borrowed_script` and 1 more); `eye/known/owners.c` (`file_at`, `judge_files`, `owner_name`, `read_files`); `eye/look/gaze.c` (`gaze_at`, `gaze_draw`, `gaze_start`, `gaze_time`); `eye/pages/files.c` (`files_draw`, `files_key`, `files_start_`, `owner_files_`); `eye/pages/health.c` (`health_draw`, `health_key`, `health_part`, `health_start`); and 16 other scripts
- **On the pendrive:** `eye\trying`
- **It keeps:** `desk`; `busy_timer`, `busy_now`, `busy_next`, `busy_in` (see busy_draw); `stale` (1 = what stands still on the page must be drawn again); `last_picture`

| Piece | Line | What it does |
|---|---|---|
| `eye_remember` | 19 | write down where you are, before Eye closes. |
| `eye_recall` | 28 | go on where you were when Eye closed. |
| `eye_says` | 46 | write on the desk what we want from Golem, and tidy up. The room stays. |
| `eye_lists` | 60 | memory for the lists that Eye needs only while it's open. 0 = there isn't enough. |
| `page_start` | 68 | another page was opened: work out what stands on it. |
| `one_picture` | 85 | draw the page as it is now. What stands still is drawn once, into "under", and copied; what moves is drawn over it. 0 = nothing moves any more: the eye sleeps. |
| `busy_draw` | 116 | the timer rang while Golem works for us: one more picture. Drawing never gets more than half of the time. |
| `golem_look` | 124 | nobody typed for a while: let Golem look on GitHub, while we stay open. 1 = Eye has to close for it: Golem is an older one that can't do this, or there's something that needs the whole screen. (A key ends the look, and then we get that key.) |
| `needle_line` | 134 | the line Needle has to do: open this script at this line, or this file. |
| `owner_from_live` | 147 | Enter on LIVE: the page FILES, with the one you're on chosen, if it owns files. |
| `spot_click` | 159 | a click. It says which key would have done the same, after going to that line. 0 = done, nothing more to do. |
| `tell_def` | 191 | the line for a page about this piece of the code. |
| `spot_tell` | 199 | the left button: the guide opens with a page about the thing under the pointer. Its line for Needle goes onto the desk. 0 = there's nothing under it. |
| `point_key` | 224 | what the pointer did, as a key. 1000 = something happened, but it's no key. 0 = nothing. |
| `quiet_key` | 235 | nothing moves: wait for a key or the pointer, at most so long (0 = for ever). 1001 = there's news for LIVE. |
| `efi_main` | 253 | here Eye begins, each time it is opened. First: is there really a desk, and are there ears? Then: read what isn't in the room yet, and go round: a picture, a key. |
