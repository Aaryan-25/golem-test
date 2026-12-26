# The map: `eye/look/`

True for: Golem 77, Lantern 64, Needle 48, Eye 29, Spider 22, Mantle 30

Made by `builder/guides.py` out of the code. Don't change it here.
3 scripts, 17 pieces.

## `eye/look/gaze.c`

the eye itself, made of sand. It is on every page, and it's alive

The idea and the shape come from Lantern's eye (lantern/eye/strings.c), where it was drawn first. It looks at what matters: on LIVE at whoever is talking, on STRINGS and FILES at the row you're on. It blinks now and then. When you go to another page its sand flies over there. Past its right corner the wind takes grains away, as everywhere in Lantern. When nobody has pressed a key for a while it falls asleep, and then nothing moves any more, so the processor rests.

Every grain has a home: a place in an eye that is 1024 wide to each side. From that, and from where the eye is and how big, comes its place on the screen. A place is counted in 16ths of a dot.

- **In:** Eye
- **It uses:** `eye/draw.c` (`bend`, `cosine`, `dot`, `down` and 4 more); `golem/tools.c` (`take`)
- **Used by:** `eye/pages/strings.c` (`gaze_at`, `gaze_place`, `pupil_x`, `pupil_y` and 1 more); `eye/start.c` (`gaze_at`, `gaze_draw`, `gaze_start`, `gaze_time`); `eye/pages/ring.c` (`gaze_hole`, `pupil_x`, `pupil_y`); `eye/pages/borrowed.c` (`gaze_at`, `gaze_place`); `eye/pages/files.c` (`gaze_at`, `gaze_place`); `eye/pages/health.c` (`gaze_at`, `gaze_place`); `eye/pages/live.c` (`gaze_at`, `gaze_place`); `eye/rename/page.c` (`gaze_at`, `gaze_place`)
- **It keeps:** `home_x`, `home_y`, `home_part` (the homes; and which part it belongs to: 1 the lids, 2 the iris); `eye_x`, `eye_y`, `eye_w` (where the eye is, and how far it reaches to each side, in dots); `was_x`, `was_y`, `was_w`; `moved` (thousandths of a second since it went to another place); `eye_clock`, `eye_ms` (its clock, and how long the last picture took); `eye_open_` (how open it is: 256 = open, 0 = shut); `look_x`, `look_y`, `look_at_x`, `look_at_y`; `rest_ms` (how long nobody pressed a key)

| Piece | Line | What it does |
|---|---|---|
| `grain_number` | 24 | every grain has a number of its own that looks like chance, always the same one. |
| `gaze_start` | 32 | give every grain its home. The lids are thin at the corners and thick in the middle; the iris is rays, some close together and some far apart, with a sharp rim inside and outside. 0 = not enough memory. |
| `gaze_place` | 52 | from now on the eye is there. If it wasn't there already, its sand flies over. |
| `gaze_at` | 58 | the eye should look there. |
| `most_` | 61 | a number that may be below zero, but not further from it than "most". |
| `gaze_time` | 63 | one picture further: how open is it, and where is the iris? 0 = it's asleep. |
| `pupil_x` | 80 | where the middle of the pupil is now, in dots: all strings go through there. |
| `pupil_y` | 82 | how high the pupil stands. |
| `lid` | 85 | how far the lids stand from the middle at x (in 16ths of a dot), when the eye is so open. 0 = outside the eye. |
| `gaze_hole` | 90 | make the inside of the eye black, so nothing that stands behind it shines through. |
| `gaze_draw` | 100 | every grain once. |
| `bead` | 135 | one bead: a small round dot. |
| `thread_beads` | 141 | on a string made by thread() (eye/draw.c), from its beginning to its end. |

## `eye/look/heads.c`

the big words on top of Eye and Health, in the letters of Lantern

(Spider draws with eye/draw.c too, but has no big words. So this is a script of its own.)

- **In:** Eye
- **It uses:** `lantern/look/letters.c` (`glyph_half`, `letter_names`, `letter_of`); `eye/draw.c` (`dot`)
- **Used by:** `eye/pages/health.c` (`head`); `eye/pages/top.c` (`head`)

| Piece | Line | What it does |
|---|---|---|
| `head` | 6 | a word in the big letters of Lantern (lantern/look/letters.c), "big" dots high. The page you're on is full, and the others are only outlines, as the words of the menu are that stand in the dark. The answer: how wide it is. |

## `eye/look/point.c`

the pointer in Eye: the touchpad or a mouse

Whoever draws a line you could point at also says so: spot(). So a click only has to look in that list, and no page has to work out its own places a second time. One click goes to a line, a second click on the same line does what Enter does. A click on LIVE, STRINGS, FILES opens that page. Right: back, like Esc. The wheel goes up and down. And while you point, the eye looks at your pointer. (What a click does: spot_click, in eye/start.c.) S_LIST: 3, 4, 5 are the three lists of STRINGS

- **In:** Eye
- **It uses:** `drivers/pointer/arrow.c` (`p_hot_x`, `p_hot_y`, `p_make`); `drivers/pointer/moves.c` (`pointer_here`); `eye/draw.c` (`dot`)
- **Used by:** `eye/start.c` (`pointer_page`, `spot_under`); `eye/pages/borrowed.c` (`spot`); `eye/pages/files.c` (`spot`); `eye/pages/health.c` (`spot`); `eye/pages/ring.c` (`spot`); `eye/pages/strings.c` (`spot`); `eye/pages/top.c` (`spot`)
- **It keeps:** `spots`, `spot_count` (six numbers for each: what, which one, x, y, how wide, how high)

| Piece | Line | What it does |
|---|---|---|
| `spot` | 12 | here's something you can point at: which kind, which number, and its box. |
| `spot_under` | 18 | on which one is the pointer? 0 = on none. (The last one drawn lies on top.) |
| `pointer_page` | 28 | draw it into the picture, as the last thing. (Not over it, as in Lantern: here every picture is made anew anyway, so nothing has to be put back.) |
