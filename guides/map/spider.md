# The map: `spider/`

True for: Golem 77, Lantern 64, Needle 48, Eye 29, Spider 22, Mantle 30

Made by `builder/guides.py` out of the code. Don't change it here.
7 scripts, 69 pieces.

## `spider/body.c`

what the spider is, and how it walks

EVERYTHING ABOUT IT is in one row of numbers, "it", so it can be put aside in one go when the program closes for a moment, and taken up again. It walks by itself: nobody drew its steps. The body goes to where it wants to be. Each foot stays where it is, until the body has moved so far that the foot stands wrong. Then it steps, to where it will be needed in a moment. The legs are in two teams of four: while one team steps, the other stands. The knees are worked out afterwards, from where the hip and the foot are (spider/shape.c).

- **In:** Lantern, Spider
- **It uses:** `spider/maths.c` (`angle_of`, `cos_`, `far_`, `keep` and 9 more); `eye/draw.c` (`down`); `lantern/look/sums.c` (`down`); `spider/marks.c` (`scratch`)
- **Used by:** `lantern/pages/spider.c` (`next_to`, `on_side`, `spider_live`, `spider_new`); `spider/shape.c` (`next_to`, `on_side`); `spider/hunt.c` (`spider_live`); `spider/picture.c` (`on_side`); `spider/start.c` (`spider_new`)
- **It keeps:** `it`; `hip_ahead`, `hip_side`; `rest_ahead`, `rest_side`; `upper_long`, `lower_long`; `leg_thick`; `near_x`, `near_y`

| Piece | Line | What it does |
|---|---|---|
| `on_side` | 36 | this number, but below zero on the left. |
| `team` | 38 | the legs walk in two teams. While one team stands, the other one steps. |
| `next_to` | 42 | the place that is so far ahead of the body and so far to its side. The answer is in near_x and near_y. |
| `spider_new` | 49 | a new spider, here, with all feet where they like to stand. |
| `spider_live` | 61 | it lives on for "time" seconds. It wants to be at to_x, to_y, at most this fast, and be so crouched, angry and grabbing. |

## `spider/hunt.c`

what it wants: stalk, crouch, pounce, grab

Far from the pointer it runs, the nearer the angrier. Coming close and slow, it crouches. At the pointer it stops just behind it and takes hold with its front legs. HIJACK (key h, off at first): then it also drags the pointer away, for at most 1.8 seconds, and lets go for 5. Pull twice, and the pointer escapes.

WILDER THAN THE ORIGINAL (his wish, 23 Dec): it's 1.6 times as fast (the original can do that too: --speed), hijack is on at first, and it POUNCES: near enough, it ducks for a third of a second, and then it leaps. And the pointer is PREY: if you don't move it, it runs by itself, so there's always a hunt.

- **In:** Spider
- **It uses:** `spider/maths.c` (`angle_of`, `below`, `between_`, `cos_` and 9 more); `golem/tools.c` (`add`); `spider/body.c` (`spider_live`); `spider/marks.c` (`scars_fade`)
- **Used by:** `spider/start.c` (`hunt`, `pointer_pull`, `spider_tell`)
- **It keeps:** `message`, `message_time` (a line at the top, and how long it still stays)

| Piece | Line | What it does |
|---|---|---|
| `spider_tell` | 14 | show these words for so long. |
| `pointer_pull` | 18 | a key sends the pointer this way (in dots). |
| `chance_of` | 27 | does it happen just now? About four times a second. |
| `prey` | 30 | nobody moves the pointer? Then after a second it darts about by itself: away from the spider, a bit to the side, sooner when the spider is close. |
| `hunt` | 47 | "time" passes. It decides, and lives on. |

## `spider/marks.c`

scratches and sparks: what the claws leave behind

Where a claw comes down hard, it leaves a scratch with a broken sign next to it, and sometimes a flat sliver. They fade in 2.4 seconds. The original fades the colour; here there are only black and white, so they lose their dots one by one instead ("light" in eye/draw.c).

- **In:** Lantern, Spider
- **It uses:** `spider/maths.c` (`between_`, `cos_`, `dot_of`, `far_` and 5 more); `eye/draw.c` (`box_dust`, `dust`, `line`, `size_`); `lantern/look/ground.c` (`box_dust`, `dust`, `line`); `lantern/look/sums.c` (`size_`)
- **Used by:** `lantern/pages/spider.c` (`scars_draw`, `scars_fade`); `spider/picture.c` (`spark_`, `stroke`); `spider/body.c` (`scratch`); `spider/hunt.c` (`scars_fade`); `spider/start.c` (`scars_draw`)
- **It keeps:** `scars`, `scar_next` (they go round: number 76 is written over the oldest); `slivers`, `sliver_next`

| Piece | Line | What it does |
|---|---|---|
| `broken_signs` | 14 | the signs a scratch is made of. |
| `scratch` | 17 | a claw came down at x, y. "hard": how hard, up to ONE. |
| `scars_fade` | 33 | "time" has passed. |
| `stroke` | 46 | a line between two places (in 65536ths of a dot), 1 or 2 dots thick. |
| `spark_` | 52 | a crooked line that is another one in every picture: in the middle it strays furthest, up to "stray". |
| `scars_draw` | 65 | all scratches and slivers. How much life is left says how many of its dots are still there. |

## `spider/maths.c`

numbers with a piece behind the point, angles, luck

Golem's C only has whole numbers. So everything here is counted in 65536ths: 65536 means 1, 32768 means a half. That is written ONE. Below zero: a number a little under 0 is a very big one, because counting down from 0 goes round to the top. Adding and taking away just work then. Only "times", "divided by" and "which is smaller" have to look at the sign first, and that's what the functions here are for. Angles are the ones of the original: a whole turn is 6.283 (two times pi).

- **In:** Lantern, Spider
- **It uses:** `eye/draw.c` (`down`, `part`); `lantern/look/sums.c` (`down`, `part`)
- **Used by:** `spider/body.c` (`angle_of`, `cos_`, `far_`, `keep` and 9 more); `spider/hunt.c` (`angle_of`, `below`, `between_`, `cos_` and 9 more); `spider/picture.c` (`angle_of`, `below`, `cos_`, `dot_of` and 9 more); `spider/shape.c` (`angle_of`, `cos_`, `far_`, `keep` and 7 more); `spider/marks.c` (`between_`, `cos_`, `dot_of`, `far_` and 5 more); `lantern/pages/spider.c` (`dot_of`, `far_`, `num`, `toward`); `spider/start.c` (`dot_of`, `keep`, `num`, `times`)
- **It keeps:** `steps_`; `dice`

| Piece | Line | What it does |
|---|---|---|
| `num` | 13 | a number written in thousandths: num(620) is 0.62. |
| `times` | 15 | multiply two numbers that have 16 bits behind the point. |
| `over` | 17 | divide two of them. |
| `below` | 19 | is a smaller than b, also below zero? Turning the topmost bit round puts the numbers under 0 before the others. |
| `least` | 21 | the smaller one, also when one is below 0. |
| `most_` | 23 | the bigger one. |
| `keep` | 25 | the number, but not below "from" and not above "to". |
| `toward` | 27 | the way from a to b: t = 0 is a, ONE is b. |
| `soft` | 29 | the same way as a line would go, but it starts and stops gently. |
| `dot_of` | 31 | which dot of the screen is that? The piece behind the point falls away. |
| `root_` | 34 | the square root, bit by bit from the top: if the answer with this bit, times itself, still fits, the bit stays. |
| `far_` | 41 | how far is it, a to the side and b down? (Pythagoras.) |
| `sin_` | 45 | the height and the width on a circle at this angle. The table "quarter" (eye/draw.c) has 256 steps for a quarter of a turn; what lies between two steps is worked out. |
| `cos_` | 54 | the cosine: a sine, a quarter turn later. |
| `angle_of` | 59 | which way is it to a place that lies "x" to the right and "y" down? It turns the arrow in smaller and smaller known steps until it points to the right, and adds up how far it was turned. |
| `turned` | 71 | the same angle, between minus half a turn and half a turn: so the way round is always the short one. |
| `luck` | 75 | a number nobody can guess, from 0 up to (not including) ONE. |
| `between_` | 77 | somewhere by chance between a and b. |

## `spider/picture.c`

from the joints to a picture made of letters

HOW IT WORKS, in two steps:

```
  1. The spider is painted, very small, into a grid of brightness: one cell of the grid is a third of a letter wide. Nobody sees this picture.
  2. For every letter's place on the screen, the four cells under it are added up. The brighter, the fuller the letter: from . to @
```

So the shades come from the letters alone, and every dot on the screen is pure black or pure white. The letters stand on fixed places, so they don't tremble when the spider moves. How bright each part is, is the brightness its colour has in the original.

- **In:** Lantern, Spider
- **It uses:** `spider/maths.c` (`angle_of`, `below`, `cos_`, `dot_of` and 9 more); `eye/draw.c` (`dot`, `down`, `part`, `size_`); `lantern/look/sums.c` (`down`, `part`, `size_`); `golem/tools.c` (`fill`, `take`); `spider/marks.c` (`spark_`, `stroke`); `lantern/look/pixels.c` (`dot`); `spider/body.c` (`on_side`)
- **Used by:** `lantern/pages/spider.c` (`ball`, `grid_place`, `leg_piece`, `letters_draw` and 3 more); `spider/start.c` (`grid_place`, `letters_draw`, `letters_start`, `spider_paint` and 1 more)
- **It keeps:** `cell_letters`; `bright_from`; `ground_wide`, `ground_high` (how big the place is where it walks, in dots); `grid`, `grid_wide`, `grid_high`, `grid_most` (the small picture, 0 (black) to 255 for each cell); `grid_x`, `grid_y` (where on the screen its top left corner is); `row_left`, `row_right` (for painting: how far a shape goes in each row); `row_first`, `row_last`

| Piece | Line | What it does |
|---|---|---|
| `letters_start` | 22 | memory for it. 0 = there isn't enough. |
| `on_grid_x` | 31 | a place on the screen, as a place on the grid. (Two cells for the 6 dots of a letter, two for its 9 dots in height.) |
| `on_grid_y` | 33 | how high this place lies in the grid of the big spider. |
| `grid_dot` | 35 | a dot in that grid. |
| `shape_start` | 41 | begin a new shape. |
| `row_empty` | 44 | this row of the shape has nothing in it yet. |
| `shape_row` | 46 | this row of the shape reaches at least to x. |
| `lower_part` | 56 | a / b, rounded down, also below zero (the original rounds so). |
| `shape_edge` | 58 | from one corner to the next (whole cells). |
| `shape_fill` | 66 | fill the shape, row by row, from its left edge to its right one. |
| `leg_piece` | 78 | a piece of a leg: it goes from place p to place q, and is "thick" at the start and "thin" at the end (half of it, in cells). |
| `ball` | 91 | a round spot, "r" cells from its middle to its edge. |
| `egg` | 101 | a part of the body: an oval around a place, so long and so wide, turned this way, with this many corners. "rim": only its edge, this many cells thick (0 = the whole of it). |
| `hourglass_half` | 131 | the mark on the back: a triangle from the middle of it to one end. |
| `grid_place` | 144 | how big must the small picture be, and where? Around all joints, with some room. 0 = nothing of the spider is on the screen. |
| `spider_paint` | 162 | the whole spider into the grid, from the back to the front: what comes later covers what was there. |
| `letter_for` | 206 | which letter this place on the screen gets: 0 = none, 1 to 12. |
| `letters_draw` | 213 | step 2: the letters, onto the page. |
| `disc` | 223 | a round spot on the page itself. |
| `between_places` | 229 | a thread of small sparks from one place to another. |
| `threads_draw` | 236 | the fine lines over the letters: along the legs, a spine on each, sparks when a claw comes down or when it's angry. "holding": it has the pointer, and sparks go from the jaws and the front claws to it. |

## `spider/shape.c`

where every joint is at this moment

The body knows where the feet are and which way it looks. From that, this works out all other places: the knees, the jaws, the eyes. They are written into two rows, one with how far to the right and one with how far down, each place at its own number:

- **In:** Lantern, Spider
- **It uses:** `spider/maths.c` (`angle_of`, `cos_`, `far_`, `keep` and 7 more); `spider/body.c` (`next_to`, `on_side`); `eye/draw.c` (`size_`); `lantern/look/sums.c` (`size_`)
- **Used by:** `lantern/pages/spider.c` (`shape_all`); `spider/start.c` (`shape_all`)
- **It keeps:** `place_x`, `place_y`; `breath` (the whole body goes up and down a little); `eye_ahead`, `eye_side`; `eye_high_`, `eye_big`

| Piece | Line | What it does |
|---|---|---|
| `joint_at` | 20 | this place is so far ahead of the body's middle, so far to the side, and so high above the ground (in dots, before its size). |
| `put_behind` | 26 | the same for the back part, which hangs on the waist and has a direction of its own. |
| `leg_bend` | 38 | THE KNEE. Known are where the leg begins, where the claw is, and how long the two parts are. That makes a triangle with three known sides, and a triangle with three known sides has only one shape. The angle at the hip comes from the rule of cosines: |
| `shape_all` | 80 | all places, for this moment. |

## `spider/start.c`

the start, the keys and the messages

Round and round: a key, a bit of life, a picture. As many pictures in a second as the PC can make, at most 60.

- **In:** Spider
- **It uses:** `golem/tools.c` (`add`, `add_number`, `alarm_clock`, `ask` and 9 more); `eye/draw.c` (`box_empty`, `dot`, `draw_end`, `draw_start` and 8 more); `golem/screen.c` (`color`, `key`, `key_now`, `key_within` and 3 more); `golem/files.c` (`delete`, `exists`, `files_end`, `files_start` and 1 more); `spider/picture.c` (`grid_place`, `letters_draw`, `letters_start`, `spider_paint` and 1 more); `spider/maths.c` (`dot_of`, `keep`, `num`, `times`); `drivers/pointer/moves.c` (`pointer_end`, `pointer_here`, `pointer_look`); `spider/hunt.c` (`hunt`, `pointer_pull`, `spider_tell`); `golem/play.c` (`play_over`); and 3 other scripts
- **On the pendrive:** `spider\speed.txt`, `spider\trying`
- **It keeps:** `desk`; `arrow_rows`; `pulled_x`, `pulled_y`; `pictures`, `pictures_from`

| Piece | Line | What it does |
|---|---|---|
| `pointer_draw` | 14 | draw the arrow, which the spider hunts. |
| `message_draw` | 29 | the line at the top, in a box. (The original has it at the bottom, but there is the dent.) |
| `turn_page` | 37 | black and white change places: Lantern is black on white, so this is too. |
| `picture_draw` | 43 | everything, from the back to the front. |
| `spider_size` | 53 | bigger or smaller, while it walks. (Everything about its legs is worked out from its size, so nothing else has to change.) |
| `spider_key` | 61 | what a key does. 1 = leave. |
| `mouse_pull` | 88 | the pointer it hunts is your real one, when you have a touchpad or a mouse. While it holds the pointer you have to |
| `speed_note` | 109 | how fast it is on this PC, for the report Golem sends when a new Spider has opened. Written once. |
| `spider_says` | 119 | write on the desk what we want from Golem, and tidy up. |
| `efi_main` | 132 | here Spider begins, each time it is opened. Is there really a desk? Was there a spider already? Then go round. |
