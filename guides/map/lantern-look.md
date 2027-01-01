# The map: `lantern/look/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 31

Made by `builder/guides.py` out of the code. Don't change it here.
13 scripts, 87 pieces.

## `lantern/look/blow.c`

the drift for what is painted: the wind takes dots of Matsya, and letters of the pig

His words, 26 Dec 2026: "Put the drift on matya or pig also". It's the same wind as in lantern/look/drift.c, with the same line and the same numbers: what lies past the line is blown away to the right and a little up, thins out, and comes back softly. Only, sand has grains that know their home. A painted dot has none, so here its place on the screen decides: always the same places blow away at the same moments, whatever is painted there just now. SETTINGS, LOOK, SAND, "Drift" says how far, or not at all. The clock is its own: it goes on while the sand rests (MUST-STAY A11).

- **In:** Lantern
- **It uses:** `lantern/look/sums.c` (`less`, `root_of`, `smooth`, `wave`)
- **Used by:** `lantern/avatar/brush.c` (`blown`); `lantern/avatar/pig.c` (`blown`); `lantern/eye/gaze.c` (`blow_on`)
- **It keeps:** `blow_time` (thousandths of a second); `blow_step` (from dots to steps of the wave, in 256ths (drift.c: step_)); `blow_from` (left of here nothing ever blows, in dots); `blow_x`, `blow_y`, `blow_light` (the answer of blown: how far away it is, and how much of it is still seen)

| Piece | Line | What it does |
|---|---|---|
| `blow_on` | 15 | another picture: the clock goes on. |
| `blown` | 21 | is the wind taking what stands at x, y? r: a number of its own. 0 = it's at home. |

## `lantern/look/drift.c`

one picture of the sand: how it drifts, and is drawn together

*It belongs to lantern/look/sand.c, which says what all of it is about.*

- **In:** Lantern
- **It uses:** `lantern/look/sums.c` (`less`, `mix_up`, `root_of`, `smooth` and 1 more); `lantern/look/shadow.c` (`light_here`, `wall_copy`); `lantern/eye/look.c` (`eye_sees`); `lantern/look/light.c` (`is_edge`); `lantern/look/pixels.c` (`dot`); `lantern/look/sand.c` (`in_ring`)
- **Used by:** `lantern/start/draw.c` (`dust_draw`, `flight_part`, `sand_step`)
- **It keeps:** `unit`, `line_x`, `line_y` (in dots); `hole_on`, `hole_x`, `hole_y`, `hole_wide` (an alert is there: the sand leaves this place free); `eye_part` (the eye is there: its lids and its iris move by themselves (lantern/eye/strings.c)); `eye_x`, `eye_y`, `eye_wide`, `eye_high`, `eye_open_`, `look_x`, `look_y`; `eye_away` (1 = nobody sees it now: the spider is there); `lit_too` (one more word in full light: the tab you're on, in SETTINGS); `dust_many` (how many (a setting))

| Piece | Line | What it does |
|---|---|---|
| `flight_part` | 11 | how far the flight is, of 1024. |
| `sand_step` | 31 | the sand's clock goes "ms" thousandths of a second further, and all grains are drawn into "cells". "on" is the word you are on: it's brighter. "floor_": nothing is drawn below this dot. The answer: does something move? |
| `dust_draw` | 158 | one picture of the dust: each grain moves on by its own small step. |

## `lantern/look/fly.c`

another screen: the grains fly to new places

*It belongs to lantern/look/sand.c, which says what all of it is about.*

- **In:** Lantern
- **It uses:** `lantern/look/sums.c` (`chance`, `less`, `root_of`); `golem/tools.c` (`take`); `lantern/look/sand.c` (`even`)
- **Used by:** `lantern/menu/place.c` (`fly_start`, `form_dot`, `form_grain`, `form_start` and 1 more); `lantern/start/start.c` (`form`, `form_start`, `let_words_go`); `lantern/start/wake.c` (`form`, `form_start`, `let_words_go`); `lantern/start/pages.c` (`form`, `form_start`); `lantern/eye/look.c` (`form_grain`); `lantern/look/glyph.c` (`form_grain`); `lantern/look/picture.c` (`form_grain`); `lantern/pages/spider.c` (`form_start`); `lantern/start/close.c` (`let_words_go`)
- **It keeps:** `flight_soft` (1 = the next flight is short, and without a hit); `new_x`, `new_y`, `new_word`, `new_deep`, `new_count`

| Piece | Line | What it does |
|---|---|---|
| `form_start` | 9 | begin a new screen: an empty list of homes. 0 = there's no memory for it. |
| `form_grain` | 19 | the next picture gets a grain here. What would lie outside the screen is left out. |
| `form_dot` | 26 | a cell of 2 by 2 dots: four grains. |
| `throw_` | 33 | how far, and which way, will the hit throw this grain? Away from the middle, each a bit different. Most go a little way, a few go far. |
| `send` | 44 | this grain begins its flight, from where it is now. |
| `fly_start` | 54 | one part of the sand begins to move now, and gets so many thousandths of a second for it. |
| `form` | 57 | a new screen: every grain flies to any one of its places. The ones that are left over are spare: they fly along and fade. |
| `let_words_go` | 71 | the hit throws the words, the wind takes them, and they don't come back. The picture stays if "but_picture". |

## `lantern/look/glyph.c`

a big letter made of sand

The letters themselves are in lantern/look/letters.c, which Needle has too.

- **In:** Lantern
- **It uses:** `lantern/look/fly.c` (`form_grain`); `lantern/look/letters.c` (`glyph_has`); `lantern/look/sums.c` (`chance`)
- **Used by:** `lantern/menu/place.c` (`glyph`)

| Piece | Line | What it does |
|---|---|---|
| `glyph` | 9 | put a letter into the list for "form", at x, y (in cells). Each dot of the letter becomes 2 by 2 grains, and where a stair is, its corner is cut or filled, so the letter has twice as fine an edge. (A known trick for small pictures: "scale2x".) "part": |

## `lantern/look/ground.c`

what the spider walks on

The spider's scripts (spider/) are the same ones as in the program Spider. There, these few things come from eye/draw.c. Lantern has a way of drawing of its own, so here they are for Lantern: the same names, the same meaning, drawn into the sand's picture ("dot", lantern/look/pixels.c).

- **In:** Lantern
- **It uses:** `lantern/look/sums.c` (`part`, `size_`); `lantern/look/pixels.c` (`dot`)
- **Used by:** `lantern/eye/ring.c` (`cosine`, `dust`, `line`, `own_number` and 1 more); `lantern/avatar/koi.c` (`cosine`, `own_number`, `sine`); `lantern/avatar/pond.c` (`cosine`, `own_number`, `sine`); `lantern/avatar/things.c` (`cosine`, `own_number`, `sine`); `spider/marks.c` (`box_dust`, `dust`, `line`); `lantern/avatar/brush.c` (`cosine`, `sine`); `lantern/avatar/horned.c` (`cosine`, `sine`); `lantern/avatar/leaves.c` (`cosine`, `sine`); `lantern/avatar/man.c` (`cosine`, `sine`); and 7 other scripts
- **It keeps:** `quarter`

| Piece | Line | What it does |
|---|---|---|
| `own_number` | 8 | every dot has a number of its own from 0 to 255. |
| `dust` | 15 | a dot, but only by chance: "light" says how likely. The same place always decides the same, so it doesn't flicker. |
| `line` | 17 | from one place to another. It counts in 65536ths of a dot. |
| `box_dust` | 26 | the same for a whole box: a soft grey made of black and white only. |
| `turn_start` | 33 | work that quarter out, once. |
| `quarter_at` | 43 | look up the quarter, and between two entries take what lies between. |
| `sine` | 51 | how high a point is that has gone the angle a around a circle. 4096 is once around, the answer goes to 65536. One quarter is enough, the others are its mirror. |
| `cosine` | 59 | the same for how far to the right. |

## `lantern/look/letters.c`

the big letters, as dots

The shapes are those of the font Caladea (by Huerta Tipografica, free under the Apache licence), the one from your old Lantern, turned into dots once. Each letter is 32 rows; in a row every bit is a dot, the lowest bit is the one at the left.

- **In:** Lantern, Needle, Eye
- **It uses:** `golem/tools.c` (`length`)
- **Used by:** `lantern/menu/place.c` (`glyph_half`, `letter_dot`, `letter_names`, `letter_of` and 1 more); `needle/files/paint.c` (`letter_dot`, `letter_names`, `letter_of`, `word_wide`); `eye/look/heads.c` (`glyph_half`, `letter_names`, `letter_of`); `lantern/sets/board.c` (`letter_dot`, `letter_names`, `letter_of`); `needle/menu/lamp.c` (`glyph_half`, `letter_names`, `letter_of`); `lantern/look/glyph.c` (`glyph_has`); `lantern/pages/spider.c` (`word_wide`)
- **It keeps:** `letter_wide`; `letter_dots`

| Piece | Line | What it does |
|---|---|---|
| `letter_names` | 7 | which big letters exist, in the order of their pictures. |
| `letter_of` | 148 | which letter of the list is this? The number of letters = none of them (a space). |
| `letter_dot` | 150 | is there a dot at x, y of this letter? |
| `word_wide` | 152 | how wide a word is, in dots. Between two letters there are 4 dots of room, and a space is 14 wide. |
| `glyph_has` | 162 | is there a dot at x, y, also when that lies outside of its picture (then not)? |
| `glyph_half` | 169 | the same letter twice as fine: is there something at x, y (in half dots of its picture)? With the corners cut and filled, as in glyph. |

## `lantern/look/light.c`

the light of the lantern

*It goes on in lantern/look/shadow.c.*

The light of the lantern, and every shadow it throws

Think of a dark wall. The words stand a little out of it, and the lantern (the diamond) hangs in front of it, beside the word you're on. The lantern is the only light there is. So:

```
  - near the lantern the wall is lit, and further away it falls into the dark
  - every word throws a shadow on the wall, away from the lantern. The further the word is from the lantern, the longer its shadow
  - when the lantern moves to another word, all shadows swing
  - a word you aren't on is itself a dark shape. Only its edge on the lantern's side catches light
```

HOW A SHADOW IS MADE. From the lantern, a line goes through each dot at the back of a letter, and a bit further: that bit of the line is dark. ("The back" is the side away from the lantern. The dots in front of it would only make the same line darker.)

HOW LIGHT IS MADE from only black and only white: every dot of the wall has a number of its own, from 0 to 254. It's white when there is more light than its number. The numbers are in a table of 64 by 64, laid out so that the white dots never clump: it looks like fine sand lying evenly ("blue noise").

THE FLOOR. Below the line floor_line the wall ends, and flat sand comes towards you. (The idea is from bitlight, by berkboz: things on a floor, one lamp, only black and white dots. The code is our own.) A line of dots further down is nearer to you. So the light there comes from the lantern through the air, not along the wall; a shadow that comes down the wall bends at the line and lies down on the floor; and the wind has left ripples in the sand, wider apart the nearer they are.

WHAT IT COSTS. The wall is kept, and only made anew while the lantern moves; and then not all lines at once, but as many as there's time for, spread over the whole height. While all is quiet a few lines are made anew in each picture, because the light flickers a little.

- **In:** Lantern, Needle
- **It uses:** `golem/tools.c` (`take`); `lantern/look/pixels.c` (`fill_grid`)
- **Used by:** `needle/menu/board.c` (`is_edge`, `shadow_start`, `shadow_words`); `lantern/start/start.c` (`shadow_none`, `shadow_start`); `lantern/look/drift.c` (`is_edge`); `lantern/menu/place.c` (`shadow_words`); `lantern/sets/use.c` (`light_reaches`); `lantern/start/pages.c` (`shadow_words`); `lantern/start/wake.c` (`shadow_none`)
- **It keeps:** `grain_table`; `light_far`, `look_shadows`, `shadow_part`, `look_floor`; `wall` (the lit wall: a byte for each dot, 255 = white); `solid` (1 = here is a dot of a word); `darkness` (for each cell: how dark the shadow on it is, 0 to 255); `word_cell`, `word_cells` (the cells that the words cover: x, and y * 65536); `light_at` (how bright the light is, for each distance (its square / 64)); `wall_phase`, `wall_left`, `wall_x`, `wall_y`, `wall_grown`

| Piece | Line | What it does |
|---|---|---|
| `light_reaches` | 173 | work out once how the light fades with the distance, if it goes so many cells far. |
| `shadow_start` | 188 | take the memory for wall, words and darkness. |
| `shadow_words` | 196 | the words have new places (the list new_x, new_y): these throw the shadows now. |
| `shadow_none` | 212 | the words have gone, so their shadows go too. |
| `is_edge` | 215 | does this dot of a word catch the light: is there nothing in front of it, on the lantern's side? At the far side there is a thin edge, so the shape of each letter is closed, and you can read a word without being on it. |

## `lantern/look/marks.c`

the fine lines over the picture, after Gather: small brackets that lock onto places in the picture and say where they are, hairlines

between them, and a ruler around the frame

Five brackets sit on fixed places. Three ride on the wind: each picks a place past the line, goes with the grains that leave there, and starts again. When the picture is new they first jump about, searching, and then lock.

- **In:** Lantern
- **It uses:** `lantern/look/sums.c` (`less`, `mix_up`, `root_of`, `wave`); `lantern/look/pixels.c` (`dot`)
- **Used by:** `lantern/start/draw.c` (`marks_draw`)
- **It keeps:** `tiny`; `mark_x`, `mark_y` (where each one is, in 16ths of a dot); `fixed_x`, `fixed_y`; `marks_clock` (since when this picture is there)

| Piece | Line | What it does |
|---|---|---|
| `tiny_at` | 11 | one of these tiny signs, at x, y. |
| `tiny_part` | 16 | a number like +0.34: "v" is in 256ths and can be below 0. (Nobody uses it now.) |
| `hairline` | 26 | every third dot of a straight line. |
| `bracket` | 36 | four corners and a small cross. |
| `gone_far` | 46 | did it jump to a new place? Then don't glide there. |
| `marks_draw` | 53 | x, y: the middle of the picture, and "r": half its size, in dots. |

## `lantern/look/picture.c`

the picture at the right: the moon, or your own, made of sand

A picture is a brightness for every dot, and how near that place is to you (so it can turn a little). Bright places get many grains and dark places few, so from a little distance the sand looks like the picture.

- **In:** Lantern
- **It uses:** `golem/tools.c` (`get16`, `get32`, `give`, `take`); `lantern/look/sums.c` (`less`, `mix_up`, `root_of`); `golem/files.c` (`read_file`); `lantern/eye/gaze.c` (`gaze_dots`); `lantern/look/fly.c` (`form_grain`)
- **Used by:** `lantern/start/pages.c` (`picture_dots`); `lantern/start/start.c` (`picture_dots`); `lantern/start/wake.c` (`picture_dots`)
- **On the pendrive:** `lantern\picture.bmp`
- **It keeps:** `moon_near` (how far this place of the moon stands out towards you: 128 = not, 255 = most); `bmp`, `bmp_wide`, `bmp_high`, `bmp_dots`, `bmp_each`, `bmp_line`, `bmp_down`; `picture_missing` (you want your own, but it isn't there (or not a plain BMP))

| Piece | Line | What it does |
|---|---|---|
| `moon_patch` | 9 | does this place lie in the round patch at x, y that is r big? |
| `moon_light` | 11 | how bright is the moon at a, b from its middle, if it's r big? 0 = beside it. The light comes from the upper left; each place is as bright as it's turned towards the light. Some round, darker patches are its seas and craters. |
| `own_picture` | 30 | lantern\picture.bmp, if it's a plain one (24 or 32 bits for each dot, not packed). A BMP begins with "BM", and says where its dots start, how wide and high it is; its lines stand upside down, unless the height is below 0. |
| `own_light` | 45 | how bright your own picture is at this place, from 0 to 255. Green counts double, because the eye sees it best. |
| `spot` | 55 | a chance number from 0 to 255 for this square of the grid, always the same one. |
| `cloud_one` | 57 | such a grid at one place, with soft steps. x and y are in 256ths of the grid. |
| `cloud` | 65 | the dark and light patches of the moon: soft noise, laid over itself in five sizes and bent a little. |
| `picture_dots` | 78 | the homes of the picture. Each dot has a brightness, and it's handed on: a dot takes a grain when enough has come together, and passes what is left to its neighbours (3 parts of 8 to the right, 3 down, 2 down to the right; the next line goes the other way). |

## `lantern/look/pixels.c`

drawing on the screen

The picture is made in ordinary memory, and the firmware puts it on the screen. (Writing into the screen's own memory ourselves is quicker, but on the Dell it never reached the glass: the processor kept it in its fast memory.) Only what is different from the last picture is handed over: for every strip of 16 lines of dots, the part between the first and the last dot that changed.

The picture is a grid of dots. A dot is one grain of sand: one pixel (on a very big screen 2 by 2). It is one byte: 0 is black, 255 is white. Words and pictures are laid out in cells: a cell is 2 by 2 dots. The lines of text at the bottom, and the empty lines under them, are not a part of the grid.

- **In:** Lantern, Needle
- **It uses:** `golem/tools.c` (`ask`, `copy`, `fill`, `get32` and 3 more); `golem/screen.c` (`clear`, `color`)
- **Used by:** `lantern/start/start.c` (`behind_look`, `hand_over_`, `ink_plain`, `lamp_start` and 4 more); `needle/menu/board.c` (`dot`, `pixels_start`, `set_shades`, `show_cells`); `lantern/start/act.c` (`ink_plain`, `set_face`, `wipe`); `lantern/start/close.c` (`edges_clear`, `ink_plain`, `set_face`); `lantern/eye/ring.c` (`dot`, `fill_grid`); `lantern/pages/air.c` (`ink_plain`, `wipe`); `lantern/pages/blue.c` (`ink_plain`, `wipe`); `lantern/pages/words.c` (`pure_text`, `text_over`); `lantern/sets/board.c` (`dot`, `ink_plain`); and 15 other scripts
- **It keeps:** `name_picture`; `picture` (the firmware's list for the picture); `screen_wide`, `screen_high`, `line_size` (in pixels; line_size is in bytes); `to_pixels` (our copy of the picture, in pixels); `pair` (how many pixels a dot is wide (1, or 2 on a very big screen)); `wide_`, `high` (the grid: how many cells); `fine_wide`, `fine_high` (the same in dots); `bar_row`, `bar_top`, `bar_base`; `floor_line` (where the wall ends and the floor begins (in dots)); `sand_left` (the sand stays to the right of this dot (0 = everywhere)); `left_` (the few pixels left over at the side, so the grid is in the middle); `cells`, `shown` (the picture being made, and the one on the screen (a byte for each dot)); `shade` (the colour of each brightness, twice (two pixels at once)); `paper` (1 = the paper face); and more

| Piece | Line | What it does |
|---|---|---|
| `hand_over_` | 28 | op 2 = put this part of our copy on the screen; op 1 = the other way round. (x, y, wide and high in pixels.) |
| `pixels_start` | 35 | find the screen, and work out the grid. 0 = this PC has no picture we can draw. |
| `ink_plain` | 64 | the colour for ordinary text. |
| `ink_bright` | 66 | the colour of a text that is to be noticed. |
| `set_shades` | 68 | the 256 steps from black to white, ready for the screen. On white paper they are the other way round. |
| `behind_look` | 81 | there's such a picture: take it, and draw it under the sand from now on. |
| `behind_dot` | 87 | the dot of the picture that lies behind the sand (the last one of a room that waits). |
| `behind_eight` | 89 | eight dots of the grid over the picture behind, at x and y; "a" says which of them are black. |
| `wipe` | 98 | the whole screen in the colour of the face. (The firmware's own "clear" can only do grey for the paper.) |
| `edge_clear` | 110 | one such strip, in one colour. |
| `edges_clear` | 118 | wipe the strips round the text, where the firmware never writes. plain: 1 = the black screen where you type comes next, so they get black too (a white frame stayed around it, when the face was white). |
| `set_face` | 127 | black or white: change the paper, and wipe. |
| `text_over` | 132 | how many dots lie above the first line of the firmware's text. |
| `pure_text` | 135 | make a line of text purely black and white: the firmware writes its letters in grey. The colours are swapped here if the line is turned round. |
| `dot` | 152 | one dot, if x, y is on the grid. ink: 255 = we draw sand, 0 = we take it away. |
| `lamp_start` | 161 | work out how strongly a grain glows, for each distance from the diamond. |
| `nearer` | 171 | a step from a to b, a sixth of the way. |
| `fill_grid` | 173 | make a whole grid black, 8 dots at a time. |
| `show_cells` | 180 | put the picture on the screen. Eight dots are compared at once; where they're the same as before, nothing is done. |

## `lantern/look/sand.c`

the sand: what a grain is, and where all of them are kept

*It goes on in lantern/look/drift.c, lantern/look/fly.c.*

The sand, moving the way it does in Gather (gather.be-of-dao.com; its ideas, in our own code)

Nothing falls, and nothing piles up. Every grain has a HOME: a place in a word, or in the picture. Three things can happen to it:

```
  THE STIR    at home it is never quite still: the air moves it by about a dot.
  THE DRIFT   a line crosses the picture. On one side of it the grains stay. Past it each grain lives a short life of 3.5 to 9 seconds,
              at its own time: it forms at home, waits, lets go, thins out on the wind, and forms at home again. The further past the
              line, the sooner it goes and the further it flies. The line wavers slowly, and each grain feels it a bit early or late,
              so there's no seam.
  THE FLIGHT  another screen: a hit throws all sand outwards, it hangs there and slows down, and then each grain is drawn in to its
              new home, each at its own moment.
```

A grain is one dot, and it is white or it isn't there: nothing is grey. Every grain has a number of its own, its "limit". It shows only while its light is above that. So a word with less light has fewer grains, and what blows away thins out.

THE NUMBERS. Our C has only whole numbers that are never below 0, so:

```
  - a place is counted in 16ths of a dot
  - a part of something is "so many of 256" (or of 1024, or 4096)
  - below 0 still works for adding, taking away and multiplying (it goes round, like a clock, and comes out right). Only dividing
    doesn't, so for that there is "less" here below.
```

- **In:** Lantern
- **It uses:** `golem/tools.c` (`ask`, `fill`, `get64`, `put64`); `lantern/look/sums.c` (`chance`, `sums_start`)
- **Used by:** `lantern/look/drift.c` (`in_ring`); `lantern/look/fly.c` (`even`); `lantern/menu/place.c` (`even`); `lantern/start/act.c` (`ring_start`); `lantern/start/close.c` (`sand_keep`); `lantern/start/news.c` (`ring_start`); `lantern/start/start.c` (`sand_start`)
- **It keeps:** `grains` (how many there are (a setting)); `from_x`, `from_y`, `home_x`, `home_y` (where its flight started, and its home); `kick_x`, `kick_y` (how far the hit throws it, and which way); `grain_x`, `grain_y` (where it is now); `grain_word`, `grain_tone`, `from_tone`; `grain_limit` (its limit: it shows while its light is above this); `grain_deep`, `grain_far` (how near it is to you (128 = in the middle); how long its flight is); `room` (the memory that stays while Lantern is closed for a moment. At its start a few numbers:); `now_` (pictures drawn so far); `time_` (the sand's own clock, in thousandths of a second. It stands still when the sand rests); `ring`, `ring_x`, `ring_y` (how far it is (0 = there is none), and where it began); `fly_began`, `fly_long`, `fly_seed`; `flight_time`; `words_fly`; and more

| Piece | Line | What it does |
|---|---|---|
| `even` | 43 | a limit for a place, chosen so that neighbours have very different ones. Then sand with half its light is a fine, even pattern, and not a noisy one. (A known trick for pictures: "interleaved gradient noise".) |
| `ring_start` | 49 | a new ring sets off from this cell. |
| `in_ring` | 51 | does the circle touch this cell now? |
| `sand_start` | 68 | hand out the room to the lists above. 1 = the sand from last time is still there, 0 = it's new. |
| `sand_keep` | 95 | before Lantern closes: remember where the sand is. |

## `lantern/look/shadow.c`

the shadows, and the wall they fall on

*It belongs to lantern/look/light.c, which says what all of it is about.*

- **In:** Lantern, Needle
- **It uses:** `lantern/look/sums.c` (`less`, `part`, `size_`, `wave`); `lantern/look/pixels.c` (`nearer`); `lantern/start/clock.c` (`ticks`); `needle/menu/lamp.c` (`ticks`)
- **Used by:** `lantern/look/drift.c` (`light_here`, `wall_copy`); `needle/menu/board.c` (`wall_copy`, `wall_draw`); `lantern/start/draw.c` (`wall_draw`)
- **It keeps:** `look_rim` (is there a diamond?); `wall_slot` (where the bar was when the wall was made); `light_end`, `light_soft`; `slot_x`, `slot_end`, `slot_y`

| Piece | Line | What it does |
|---|---|---|
| `shadows_cast` | 6 | make "darkness" anew. "long_": how long the shadows are now, of 256 (they grow while the words come together). |
| `light_here` | 50 | how much light falls on this cell now, 0 to 255. |
| `floor_light` | 63 | the light on one cell of the floor. k: how many dots below the line; a: how far to the side of the lantern, squared; b: the same for height and depth together. |
| `wall_lines` | 72 | make every eighth line anew, from line "from" on. "beat": how bright the lantern is just now, of 16. |
| `wall_draw` | 110 | the lantern glides to its place, and the wall follows. "grown": how far the words have come together, of 256. 1 = it isn't finished yet. |
| `wall_copy` | 129 | begin a picture with the wall as it was drawn last. Only what moves is drawn on it. |

## `lantern/look/sums.c`

the small sums behind the sand and the light

Needle has them too: its menu lies in the same light (needle/menu/lamp.c).

- **In:** Lantern, Needle
- **Used by:** `lantern/avatar/brush.c` (`down`, `mix_up`, `part`, `root_of` and 2 more); `lantern/avatar/koi.c` (`down`, `part`, `root_of`, `size_` and 1 more); `lantern/avatar/man.c` (`down`, `less`, `part`, `root_of` and 1 more); `lantern/avatar/matsya.c` (`down`, `mix_up`, `part`, `size_` and 1 more); `lantern/avatar/things.c` (`down`, `mix_up`, `part`, `size_` and 1 more); `lantern/look/drift.c` (`less`, `mix_up`, `root_of`, `smooth` and 1 more); `lantern/avatar/fish.c` (`down`, `part`, `root_of`, `size_`); `lantern/avatar/horned.c` (`down`, `part`, `root_of`, `size_`); `lantern/avatar/leaves.c` (`down`, `part`, `root_of`, `size_`); and 24 other scripts
- **It keeps:** `waves` ((kept 256 too high, so it's never below 0)); `eases`; `seed`

| Piece | Line | What it does |
|---|---|---|
| `less` | 5 | divide by 2, n times, also when it's below 0. (Add a very big number first, and take its share away again at the end.) |
| `wave` | 9 | up and down, from -256 to 256, like a swing. 1024 steps are once there and back. One second of Gather's "sin" is 163 steps. |
| `smooth` | 13 | 0 up to "a", 256 from "b" on, and softly from the one to the other in between. |
| `sums_start` | 22 | work out the wave and the soft start and end of a movement once, at the beginning. After that they're only looked up. |
| `chance` | 36 | a number below n that nobody can foresee (good enough for sand). |
| `mix_up` | 38 | a number that looks like chance, but is always the same for the same n. So each grain keeps its own ways. |
| `root_of` | 46 | the root of a number, without what's behind the point. |
| `down` | 58 | divide by 2 to the power n, also below zero. |
| `part` | 60 | a : b, also when a is below 0. |
| `size_` | 62 | how big a number is, whether below 0 or not. |
