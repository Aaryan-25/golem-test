# The map: `lantern/avatar/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 31

Made by `builder/guides.py` out of the code. Don't change it here.
12 scripts, 134 pieces.

## `lantern/avatar/brush.c`

the brush that Matsya is painted with

(Who he is, and which scripts make him, stands in lantern/avatar/matsya.c.)

ONE IDEA FOR EVERYTHING. A tail, an arm, a finger, a crown, an eye: each is a line with a width. You put down a few places ("here so wide, there so thin"), the brush finds a soft curve through them, and walks along it. At every step it paints straight across. So it always knows two things about a dot: how far along the line it is, and how far from its middle. From these come the round shape, the light, and the patterns (scales, folds, engraved gold).

WHERE IT PAINTS. On a sheet of its own, one byte for a dot: 0 = nothing here, 1 = black, 255 = white. What is painted later lies over what is there. (2 = INK: whatever the paper isn't, so it's seen on black and on white.) Only at the very end, sheet_show makes pure black and pure white of it, with the same table as the light on the wall (grain_table, lantern/look/light.c), so he looks like fine sand too.

THE LIGHT comes from the lantern (light_from). When you go to another word, the light on him moves.

THE NUMBERS. Places are counted in 16ths of a dot, from the middle of the thing being painted. brush_at says where that middle is, how far it's turned, and how big it is.

- **In:** Lantern
- **It uses:** `lantern/look/sums.c` (`down`, `mix_up`, `part`, `root_of` and 2 more); `golem/tools.c` (`get64`, `take`); `lantern/look/ground.c` (`cosine`, `sine`); `lantern/avatar/koi.c` (`koi_skin`); `lantern/look/blow.c` (`blown`)
- **Used by:** `lantern/avatar/koi.c` (`ball_at`, `blot`, `brush_at`, `from_here` and 6 more); `lantern/avatar/horned.c` (`ball_at`, `brush_at`, `from_here`, `knot` and 5 more); `lantern/avatar/man.c` (`ball_at`, `brush_at`, `from_here`, `knot` and 5 more); `lantern/avatar/fish.c` (`ball_at`, `from_here`, `knot`, `knot_fine` and 4 more); `lantern/avatar/things.c` (`ball_at`, `from_here`, `knot`, `knot_fine` and 4 more); `lantern/avatar/matsya.c` (`brush_at`, `brush_start`, `out_x`, `out_y` and 1 more); `lantern/avatar/leaves.c` (`brush_at`, `from_here`, `knot_fine`, `thread`); `lantern/eye/gaze.c` (`light_from`, `sheet_show`); `lantern/avatar/pond.c` (`blot`)
- **It keeps:** `sheet_wide`, `sheet_high` (how big the sheet is, in dots. For the pond: as big as the picture); `pond_on` (1 = the sheet is the pond: it lies under your words (pond.c)); `harder` (from soft grey to an engraving: dark gets black, light gets white); `sheet` (the picture of him, before it becomes black and white); `sheet_x`, `sheet_y` (where its upper left corner lies on the screen); `at_x`, `at_y`, `at_turn`, `at_size` (the place, the turn (4096 = all round) and the size (256 = usual)); `at_cos`, `at_sin`; `knot_x`, `knot_y`, `knot_w`, `knots` (the places you put down, and how wide it is there (half of it)); `light_x`, `light_y` (which way the light comes from (256 long)); `round_`, `shape_` (how far a round thing stands out, for each distance from its middle); `tone` (how bright the thing itself is, 0 to 255); `iris_x`, `iris_y`, `iris_r` (the iris of the eye that is painted now (in 16ths, on the sheet)); `pattern_from` (the pattern moves along by this much (hair in the water, folds))

| Piece | Line | What it does |
|---|---|---|
| `brush_start` | 38 | the memory for the sheet, once. 0 = there isn't enough. |
| `sheet_clean` | 52 | nothing is on the sheet any more. |
| `brush_at` | 54 | from now on the middle is here (in 16ths of a dot on the sheet), turned so far, and so big. |
| `out_x` | 60 | where a place of the thing lies on the sheet. |
| `out_y` | 62 | the same from top to bottom. |
| `light_from` | 64 | the light comes from there (in dots on the sheet), seen from the middle of the sheet. |
| `from_here` | 72 | a new line begins. |
| `knot_fine` | 74 | one place of the line, in 16ths of a dot. |
| `knot` | 81 | the same, in whole dots. |
| `through` | 84 | a number on the soft curve through b and c; a comes before them, d behind. t: how far from b to c, of 256. |
| `heading` | 90 | which way the same curve goes there: how much the number grows. |
| `blot` | 95 | one dot of the sheet. |
| `pattern` | 104 | what the thing is made of, at this place. "along": how far along the line, counted in 256ths of its own half width, so a pattern gets smaller where the line gets thinner. "side": -256 to 256 across. "l": the light there. The answer: how bright. |
| `paint` | 149 | paint the line through all places. kind: what it's made of. edge: how thick its black outline is, in 16ths of a dot. |
| `ball_at` | 210 | a round thing. kind: SKIN is plain and round, LINE is flat. |
| `thread` | 225 | a thin line through the places, in one brightness. |
| `sheet_show` | 229 | put the sheet into the picture, in pure black and pure white. On white paper his light parts stay white, and he isn't turned into a negative: there every dot of the picture means the opposite (set_shades, lantern/look/pixels.c). |

## `lantern/avatar/fish.c`

Matsya as the little fish that Manu found in his hands

(Who he is, and which scripts make him, stands in lantern/avatar/matsya.c.)

He's nearly all head, with two big eyes that look at you, round cheeks, a bud where the horn will be once, and fins as small as a baby's hands. The middle (0, 0) is the middle of his head. One number is one dot. (The horned fish has a script of his own: horned.c.)

- **In:** Lantern
- **It uses:** `lantern/avatar/brush.c` (`ball_at`, `from_here`, `knot`, `knot_fine` and 4 more); `lantern/look/sums.c` (`down`, `part`, `root_of`, `size_`); `lantern/avatar/man.c` (`fan`); `lantern/look/ground.c` (`sine`)
- **Used by:** `lantern/avatar/matsya.c` (`little_fish`)
- **It keeps:** `horn_x`, `horn_y` (the tip of the horn, on the sheet: the rope is tied there); `nose_x`, `nose_y` (his nose, on the sheet: bubbles come out there)

| Piece | Line | What it does |
|---|---|---|
| `round_eye` | 12 | one of his eyes: nearly all pupil, with two lights in it, so it looks wet. Shut, it's a little bow. |
| `little_brow` | 35 | a short stroke over the eye. m: 1 = the right one. |
| `little_fish` | 42 | all of him. |

## `lantern/avatar/horned.c`

Matsya as the horned fish: long and calm, seen from the side

(Who he is, and which scripts make him, stands in lantern/avatar/matsya.c.)

He swims to the left. He is one line, his spine: ten places, each a bit turned against the one before. A wave runs through them, so he swims; and if they all turn the same way, he lies curled up around his tail and sleeps. (His words, 26 Dec, 15:26: "We need the old horned fish". The frightening giant that stood here for two hours lies in old/matsya-giant.)

- **In:** Lantern
- **It uses:** `lantern/avatar/brush.c` (`ball_at`, `brush_at`, `from_here`, `knot` and 5 more); `lantern/look/sums.c` (`down`, `part`, `root_of`, `size_`); `lantern/look/ground.c` (`cosine`, `sine`); `lantern/avatar/man.c` (`fan`)
- **Used by:** `lantern/avatar/matsya.c` (`horned_fish`)
- **It keeps:** `spine_x`, `spine_y`, `spine_turn`; `horned_wide`

| Piece | Line | What it does |
|---|---|---|
| `spine_way` | 13 | where his spine runs now. step_: from one place to the next. roll: how much he's curled up (0 = he swims straight). |
| `back_fin` | 27 | one of the fins on his back or under him: it stands on the spine at place i, on the side "m", and leans back. |
| `fish_eye` | 34 | big and round, with a lid that comes down from above. |
| `horned_fish` | 67 | all of him. roll: how much he's curled up. |

## `lantern/avatar/koi.c`

Matsya as a koi: a carp of ink, seen from above, as you see one in a pond

(Who he is, and which scripts make him, stands in lantern/avatar/matsya.c.)

His words, 1 Jan 2027: "For golem6, lets have from this nothuman.be, fish", and: "This is for matsya". On that page koi of ink swim under the words. This is only the idea of it: the fish, his way and his spots are our own.

HIS BODY is twelve places in a row. The first is his nose. Each of the others is pulled along by the one before it (fish_follows, lantern/avatar/pond.c), so he bends by himself when he turns, as a real fish does. On top of that a wave runs through him, small at the head and big at the tail.

HE IS INK IN WATER (his words: "Have that water ink feel"):

```
  the spots   aren't round stamps: near each other they run together, and their edges bleed into the white
  the fins    are veils: towards their ends more and more dots are missing, and ink gets into the water there
              (lantern/avatar/water.c)
```

His friends are painted by the same lines. Only their size and their spots are others.

- **In:** Lantern
- **It uses:** `lantern/avatar/brush.c` (`ball_at`, `blot`, `brush_at`, `from_here` and 6 more); `lantern/look/sums.c` (`down`, `part`, `root_of`, `size_` and 1 more); `lantern/look/ground.c` (`cosine`, `own_number`, `sine`); `lantern/avatar/water.c` (`water_drop`)
- **Used by:** `lantern/avatar/pond.c` (`koi`, `koi_takes`, `skin_make`); `lantern/avatar/matsya.c` (`koi`, `koi_takes`); `lantern/avatar/brush.c` (`koi_skin`)
- **It keeps:** `koi_wide`; `koi_x`, `koi_y` (his spine, in 16ths of a dot); `koi_u`, `koi_v` (which way he points there: 16384 long, towards the nose); `koi_beat` (the clock of the tail of the one that is painted now); `koi_has`, `koi_over`, `koi_more` (which of the eight spots he has, mirrored or not, and how much darker); `spot_along`; `spot_side` ((0 = his left edge, 256 = the middle, 512 = his right edge)); `spot_big`; `skins`, `skin_now` (all maps, one behind the other; and the one of this fish)

| Piece | Line | What it does |
|---|---|---|
| `koi_wet` | 31 | how much ink is in his skin here? 256 = all. In between it bleeds into the white. Every spot darkens what's near it, and all that adds up: so two that are close run together, as ink does. |
| `skin_make` | 51 | the map of fish f, with the spots that koi_has, koi_over and koi_more say. |
| `koi_skin` | 60 | how bright his skin is at this place: white, with a faint net of scales, and the spots. (The brush asks, for KOI.) |
| `koi_takes` | 76 | take this fish to be painted: his spine (256ths of a dot on the screen, x and y), his size, and the clock of his tail. |
| `koi_fin` | 92 | a veil. It grows at place i of his spine, "side" from the middle (in 16ths), turned by "turn_" from where he points. half: how far it opens to each side. bend: its end hangs behind by so much. ink: how much of it gets into the water. |
| `koi` | 123 | all of him, from the water up: the fins, the body, the fin on his back, the eyes. loses: how much ink he leaves. |

## `lantern/avatar/leaves.c`

the leaves of the pond: lotus leaves of ink at its edges

(What the pond is, stands in lantern/avatar/pond.c.)

Four leaves are painted once, at the start, each on a small sheet of its own: for every dot how much ink it has. All leaves of the pond are these four, turned over in different ways. They lie on the water, over the fish. Each hangs on its place as on a spring: a fish or a ring pushes it away, and it comes back.

- **In:** Lantern
- **It uses:** `lantern/avatar/brush.c` (`brush_at`, `from_here`, `knot_fine`, `thread`); `lantern/look/sums.c` (`down`, `part`, `root_of`, `size_`); `lantern/look/ground.c` (`cosine`, `sine`); `golem/tools.c` (`take`)
- **Used by:** `lantern/avatar/pond.c` (`leaf_at_x`, `leaf_at_y`, `leaves_move`, `leaves_push` and 1 more); `lantern/avatar/matsya.c` (`leaves`, `stems`)
- **It keeps:** `leaf_big` (half as wide as the leaf, in dots); `leaf_ink`, `leaf_from` (their sheets, one behind the other, and where each begins); `leaf_x`; `leaf_y`; `leaf_kind`; `leaf_many` (so many are there (a setting)); `leaf_dx`, `leaf_dy`, `leaf_vx`, `leaf_vy` (how far each is from its place now (256ths), and how quick (a second))

| Piece | Line | What it does |
|---|---|---|
| `leaf_paint` | 23 | one leaf: round, with a cut up to its middle, veins that run outwards, and blots where the ink stood longer. |
| `leaves_start` | 47 | paint the four, once. 0 = there isn't enough memory. |
| `leaf_at_x` | 56 | the middle of this leaf now, in dots: its place, how far it was pushed, and a slow sway. |
| `leaf_at_y` | 62 | the same from top to bottom. |
| `leaves_move` | 68 | each is pulled back to its place, and slows down. |
| `leaves_push` | 77 | what is near this dot gets a push: so much to the right and down (256ths of a dot in a second). |
| `stems` | 87 | under the water each small leaf has a stem, down to the edge of the pond that is nearest. |
| `leaves` | 102 | all of them, onto the sheet, over everything that swims there. Each line of a leaf sways a little by itself, as if the water under it moved. |

## `lantern/avatar/man.c`

Matsya as half a man and half a fish

(Who he is, and which scripts make him, stands in lantern/avatar/matsya.c.)

Everything here is painted from the back to the front: the arms behind him, the tail, the body, the garland, the arms in front, and the head last. The middle (0, 0) lies between his shoulders. One number is one dot, down is more. How he stands, looks and holds his hands isn't decided here: that's in "am" (lantern/avatar/moods.c).

- **In:** Lantern
- **It uses:** `lantern/avatar/brush.c` (`ball_at`, `brush_at`, `from_here`, `knot` and 5 more); `lantern/look/sums.c` (`down`, `less`, `part`, `root_of` and 1 more); `lantern/look/ground.c` (`cosine`, `sine`)
- **Used by:** `lantern/avatar/fish.c` (`fan`); `lantern/avatar/horned.c` (`fan`); `lantern/avatar/matsya.c` (`man`)
- **It keeps:** `elbow_x`, `elbow_y`; `tail_x`, `tail_y`; `tail_wide`

| Piece | Line | What it does |
|---|---|---|
| `limb` | 11 | from the shoulder to the hand, over an elbow that bends to its side. The two halves are always as long as they are, so an arm never stretches. Where the elbow came to lie: elbow_x, elbow_y. |
| `arm` | 20 | one whole arm, with the gold on it. wide: how strong it is, of 16. |
| `digit` | 34 | from the palm to its tip. |
| `palm` | 40 | the open hand that blesses, turned towards you. side: 1 = its thumb is at the right. |
| `fist` | 54 | a hand that holds something. |
| `point_up` | 60 | a hand with one finger raised: something hovers over it, or he teaches. |
| `wheel` | 67 | the discus. It turns; its rim has teeth of fire. |
| `conch` | 83 | the shell he blows. It stands upright, and is one and a half times as big as his hand. |
| `mace` | 96 | the gada. (tx, ty) is where its head is. |
| `tail_way` | 115 | the tail's curve from the hips down, with the wave that runs through it. The places go into tail_x, tail_y (in 16ths). |
| `turn_to` | 127 | which way is it to a place so far to the right and down? (4096 = all round, 0 = to the right, 1024 = down) |
| `fan` | 136 | a fin: it grows out of (x, y) in the direction "a", opens to "wide", bends by "bow", and is so long. Its rays run through it, and it ends in soft points. |
| `half_fish` | 149 | the tail with its fins. |
| `body` | 163 | neck, shoulders, chest and waist, and what he wears there. |
| `garland` | 189 | flowers, from his neck down over the knees and up again. |
| `one_eye` | 199 | an eye like the petal of a lotus. m: 1 = the right one, 0 - 1 = the left one. open_: 256 = open. |
| `face` | 227 | what tells you how he feels. |
| `hair` | 255 | it hangs behind him, and floats a little, as under water. |
| `crown` | 267 | three storeys of gold, a jewel, and a peacock's feather's eye on top. |
| `head` | 288 | with its ears, the rings in them that are shaped like fishes, the face and the crown. |
| `man` | 306 | all of him. |

## `lantern/avatar/matsya.c`

Matsya, the face of your AI: what he does, and when

Matsya is the first avatar of Vishnu: the fish that warned Manu of the flood, and pulled his boat through it. Here he swims beside SIMPLE TRICK and all behind it, free, without the eye's ring, and he can feel thirteen things. SETTINGS, LOOK, MATSYA says how he looks, and which feeling comes when. SETTINGS, LOOK, EYE, "Picture": there he can stand beside every word, or beside none.

FOR EVERYBODY ELSE THERE IS ONE CALL: matsya_feel(FEEL_HAPPY). Your AI uses the same one. From outside of Lantern the word "feel happy" does it, as anything you can type in the box, or write into lantern.txt behind a word: @feel happy.

HIS SCRIPTS, each uses only what stands before it:

```
  brush.c    the brush: a line with a width, its light, and what it's made of
  moods.c    the feelings: how he stands, looks and holds his hands then
  man.c      half a man, half a fish: the form he has when nothing happens
  fish.c     the little fish
  horned.c   the horned fish
  koi.c      the koi: a carp of ink, seen from above
  water.c    the water he swims in, and the ink in it
  leaves.c   the lotus leaves at its edges
  pond.c     the pond: where he and his friends swim, and the rings when you press a key
  things.c   water, bubbles, Manu's hands, the pot, the boat, the snake, the books
  matsya.c   this one: the scene for each feeling, going from one to the next, and showing him
```

WHAT IT COSTS: he's painted anew in every picture, only with whole numbers. A slow laptop can't do that thirty times a second. So he looks how long it took, and then takes a rest as long as that before he's painted again: the words and the sand stay quick.

- **In:** Lantern
- **It uses:** `lantern/avatar/things.c` (`after`, `boat`, `book`, `bubble` and 13 more); `lantern/avatar/pond.c` (`fish_size`, `pond_friends`, `pond_moves`, `pond_start` and 2 more); `lantern/avatar/brush.c` (`brush_at`, `brush_start`, `out_x`, `out_y` and 1 more); `lantern/look/sums.c` (`down`, `mix_up`, `part`, `size_` and 1 more); `lantern/avatar/moods.c` (`feel_go`, `feel_long`, `feel_wants`); `lantern/avatar/koi.c` (`koi`, `koi_takes`); `lantern/avatar/leaves.c` (`leaves`, `stems`); `lantern/avatar/fish.c` (`little_fish`); `lantern/avatar/horned.c` (`horned_fish`); and 3 other scripts
- **Used by:** `lantern/eye/gaze.c` (`matsya_away`, `matsya_start`, `matsya_time`, `scene`); `lantern/start/act.c` (`matsya_feel`, `matsya_when`); `lantern/box/answer.c` (`matsya_when`); `lantern/start/close.c` (`matsya_work`); `lantern/start/draw.c` (`matsya_sees`); `lantern/start/news.c` (`matsya_when`); `lantern/start/start.c` (`matsya_when`)
- **It keeps:** `next_feeling` (the one that comes when the sand has taken him apart (plus 1; 0 = none)); `apart` (how much of him is there: 256 = all, 0 = only sand); `paint_wait`, `paint_cost` (how long until he's painted again; and how long it took); `painted` (0 = not yet; else what the sheet shows, so "still" paints only once); `him_working` (how long Golem works already (0 = it doesn't)); `him_ms` (how much time passed since he was painted last); `him_waits` (1 = this feeling waits until you come to him); `him_mid` (the middle of his ring, on the sheet (in dots)); `him_home` (where he usually stands, in dots from the left of the pond); `him_online`, `him_alone` (how it was the last time (2 = he doesn't know yet))

| Piece | Line | What it does |
|---|---|---|
| `form_for` | 41 | which form fits this feeling, if SETTINGS doesn't say another one. |
| `matsya_feel` | 50 | from now on he feels this. If he needs another form for it, he falls into sand first, and comes together anew. |
| `matsya_when` | 61 | something happened. If SETTINGS has a feeling for it, he feels that. |
| `put_him` | 65 | the brush's middle: x and y in 16ths from the middle of the sheet, and how big (256 = usual). |
| `scene_man` | 71 | half man, half fish, and what stands around him. |
| `scene_little` | 97 | the small fish in Manu's hands. |
| `scene_growing` | 110 | small, in a pot that gets too small. The pot bursts, and he fills the whole place. |
| `scene_fish` | 129 | the horned fish. |
| `scene_koi` | 172 | the pond, from its ground up: rings and stems, his friends, he himself, the leaves, and the ink between all of it. |
| `scene` | 193 | paint him, with everything around him, onto a clean sheet. |
| `matsya_time` | 205 | his clocks go on. (to_x, to_y): what he looks at, seen from his head, in dots. |
| `matsya_work` | 234 | Golem works, or has finished. Only when it takes longer is that worth a feeling. |
| `matsya_sees` | 241 | is there internet, and is anybody here? What changed since the last time is something that happened. |
| `matsya_away` | 252 | another face stands there. His feelings pass by meanwhile, so he doesn't show you an old one when you come. Only one that was meant for you waits. |
| `matsya_start` | 263 | 1 = he can be shown. (mx, my): the middle of his ring on the screen. |

## `lantern/avatar/moods.c`

how he feels, and what his body does then

(Who he is, and which scripts make him, stands in lantern/avatar/matsya.c.)

"want" says how he should stand, look and hold his hands for a feeling. "am" is how he does it right now. In every picture, "am" goes a part of the way to "want". So no feeling ever jumps into another one, and nobody has to paint what lies between them.

TO MAKE A FEELING OF YOUR OWN: a number in the list below, its word in feel_name, how long it lasts in feel_long, and a few lines in feel_wants. Its word then belongs into the lists in lantern/sets/list.c too.

- **In:** Lantern
- **It uses:** `golem/tools.c` (`same`); `lantern/look/ground.c` (`sine`); `lantern/look/sums.c` (`down`)
- **Used by:** `lantern/avatar/matsya.c` (`feel_go`, `feel_long`, `feel_wants`); `lantern/start/act.c` (`feel_find`)
- **It keeps:** `am`, `want`; `him_clock` (his own clock, in thousandths of a second: breath, hair, bubbles); `swim_clock`, `spin_clock` (the tail's and the wheel's: they run faster or slower with his feelings); `feeling`, `feel_clock` (what he feels, and since when); `tail_curl`

| Piece | Line | What it does |
|---|---|---|
| `hand` | 30 | this hand should be there (in dots from the middle between his shoulders). |
| `feel_wants` | 32 | the whole body for a feeling. First as he is when nothing happens; then what is different. |
| `feel_long` | 101 | how long a feeling lasts, in thousandths of a second. 0 = until another one comes. |
| `feel_name` | 110 | its word, as in SETTINGS. |
| `feel_find` | 127 | which feeling has this word? |
| `feel_go` | 129 | "am" goes a part of the way to "want": quickly at first, then slower and slower. |

## `lantern/avatar/pig.c`

the dancing pig, the face of MANTLE OF LIES

He made it himself: 247 pictures of letters, 12 a second, 108 letters wide and 44 high (notes/plan-26dec/pig.txt). It dances for ever, in small letters of pure white (or pure black, on white paper), without a sound. His file had 294. The last 47, four seconds, only showed the logo of the app that the film came from: they're cut off (his words, 27 Dec 2026).

ITS FILE is lantern\pig.bin on the disk, not a part of lantern.efi: 154 KB, read the first time it's needed. pig.py beside this script makes it. The first 16 bytes: GOLEMPIG, how wide, how high, how many pictures a second, how many pictures (two bytes), and three spare ones. Then the pictures. Each only says what is different from the one before it, from the top left on:

```
  0            this picture is done
  1 to 126     a letter, some times over: (its number in the list below) * 7 + how often (1 to 7)
  127 + n      the next n letters (1 to 128) stay as they were
```

The first picture begins with an empty place, and so does the dance, each time it starts again.

- **In:** Lantern
- **It uses:** `golem/tools.c` (`fill`, `get16`, `give`, `same_bytes` and 1 more); `golem/files.c` (`read_file`); `lantern/look/blow.c` (`blown`); `lantern/look/sums.c` (`mix_up`)
- **Used by:** `lantern/eye/gaze.c` (`pig_dance`, `pig_half`, `pig_show`); `lantern/menu/face.c` (`pig_start`); `lantern/start/close.c` (`pig_end`); `lantern/start/start.c` (`pig_again`)
- **On the pendrive:** `lantern\pig.bin`
- **It keeps:** `pig_shapes`; `pig`, `pig_size` (the file, and how long it is); `pig_now`, `pig_cells` (the picture that is shown now: a number for each letter; how many); `pig_at`, `pig_ms` (where the next picture begins, and how long this one stands already); `pig_tried` (1 = the file was looked for already)

| Piece | Line | What it does |
|---|---|---|
| `pig_next` | 28 | the next picture. After the last one the dance begins again. |
| `pig_cut` | 41 | a PC that got the pig before 27 Dec 2026 still has the file with all 294 pictures, and a file that is there isn't fetched again. So the dance ends there after picture 247, before the logo. Each picture ends with a 0, and nothing else in the file is a 0: |
| `pig_start` | 48 | read the file, once. 0 = it isn't there, or it's broken. |
| `pig_again` | 61 | Golem has just looked on GitHub, and may have brought the file: so it's looked for once more. |
| `pig_end` | 63 | Lantern closes: give the memory back. |
| `pig_dance` | 65 | so much time has passed: is it time for the next picture? |
| `pig_half` | 72 | how far it reaches to each side, in dots. |
| `pig_show` | 75 | put it into the picture, its middle at x, y. Behind each letter it's black, so the lit wall doesn't shine through. "grown" (to 256): how much of it is there: it comes out of the sand, and goes back into it. |

## `lantern/avatar/pond.c`

the pond: the whole screen is the koi's water, and he isn't alone in it

(Who Matsya is, stands in lantern/avatar/matsya.c; how a koi is painted, in lantern/avatar/koi.c.)

His words, 1 Jan 2027, about the first koi, which went round and round in a corner: "Feels incomplete". And to this plan: "U have all my yeses". SETTINGS, LOOK, KOI says how much of it there is.

WHO SWIMS. Number 0 is Matsya: the biggest, and the only one who feels. The others are his friends: they come after him, scatter when a ring runs over them, and find him again.

HOW THEY FIND THEIR WAY. Each fish has a place where it wants to go. It can't turn on the spot: in every picture it turns a little towards that place, and swims on where its nose points. So all its ways are round. When it's there, it wants to go somewhere else. That is all: nobody has drawn their ways.

THE RINGS. Press a key, and a ring runs out from where you are. It pushes the ink and the leaves, frightens the friends, and Matsya turns round and comes to look.

IT GOES ON. Lantern closes for a moment now and then. So where everybody is lies in the memory that stays (at POND_AT, behind the ring of the eye), and the ink is put there too.

Numbers: places are in 256ths of a dot. A way is an angle: 4096 * 256 is once round.

- **In:** Lantern
- **It uses:** `lantern/avatar/water.c` (`water_calms`, `water_easier`, `water_moves`, `water_pull` and 3 more); `lantern/avatar/leaves.c` (`leaf_at_x`, `leaf_at_y`, `leaves_move`, `leaves_push` and 1 more); `lantern/look/sums.c` (`chance`, `down`, `part`, `root_of`); `golem/tools.c` (`fill`, `give`, `take`); `lantern/avatar/koi.c` (`koi`, `koi_takes`, `skin_make`); `lantern/look/ground.c` (`cosine`, `own_number`, `sine`); `lantern/avatar/brush.c` (`blot`)
- **Used by:** `lantern/avatar/matsya.c` (`fish_size`, `pond_friends`, `pond_moves`, `pond_start` and 2 more); `lantern/eye/gaze.c` (`pond_took`); `lantern/start/close.c` (`koi_end`)
- **It keeps:** `pond` (the memory that stays. At its start: the mark, and the pond's size); `fish_x`, `fish_y` (12 places for each fish); `fish_way`, `fish_goes` (which way its nose points; how quick it is (256ths in a second)); `fish_to_x`, `fish_to_y`, `fish_until` (where it wants to go (in dots), and when it thinks of something else); `fish_beat`, `fish_fear` (the clock of its tail; how long it's still frightened); `ripple_x`, `ripple_y`, `ripple_age`, `ripple_big`; `pond_clock` (when everything moved last, on his own clock); `pond_touched`, `pond_last` (1 = you pressed a key; and when the last ring for that began); `pond_x`, `pond_y` (where you are: the lantern, or the end of what you type (in dots)); `friend_size`; `friend_has` (which spots each friend has); `friend_dark` ((the third is nearly all ink)); `pond_slow`

| Piece | Line | What it does |
|---|---|---|
| `fish_size` | 39 | how big this one is (256 = Matsya as he came). |
| `fish_put` | 46 | a fish is here now, and points this way: its body lies straight behind it. |
| `fish_skin` | 56 | from now on the spots of this fish count. (Matsya has all eight.) |
| `skins_start` | 62 | the skin of every fish, painted once. 0 = there isn't enough memory. |
| `pond_start` | 70 | the water, the leaves and the fish, once. 0 = there isn't enough memory. (mx, my): where he usually stands. |
| `koi_end` | 104 | Lantern closes: keep the ink and his clock, and give the memory back. |
| `pond_took` | 117 | painting took so long (thousandths of a second). Is it too much, again and again? Then the ink gets coarser: that takes the most work, and there you see it least. Only if SETTINGS leaves it to us. |
| `ripple_new` | 124 | a ring begins here (in dots). big: how long it lives, in thousandths of a second. The oldest one makes room. |
| `ripple_wide` | 132 | how wide this ring is now, in dots. The one of a key is quick and goes far, the one of a nose is small. |
| `rings_move` | 138 | they grow, and the big ones push whatever they reach in this moment. |
| `rings_show` | 171 | each is made of single dots, and gets thinner the further it has come. Two lines: a strong one, a weak one inside. |
| `fish_round` | 188 | this fish wants to swim round a place: the next point on the circle, a bit ahead of where it is now. |
| `fish_wishes` | 195 | where does it want to go now? (mx, my): where he usually stands. |
| `fish_follows` | 225 | the body comes after the nose: every place is pulled along by the one before it, and keeps its distance. |
| `fish_swims` | 234 | one fish, "ms" further. |
| `pond_moves` | 263 | everything goes on, up to now. (mx, my): where he usually stands. |
| `pond_friends` | 274 | paint his friends, and how much ink they leave. |

## `lantern/avatar/things.c`

what belongs to his feelings: water, bubbles, hands, a pot, the boat, the books

(Who he is, and which scripts make him, stands in lantern/avatar/matsya.c.)

All these are painted with the same brush (lantern/avatar/brush.c). Here the middle (0, 0) is the middle of the sheet's width, and MIDDLE dots under its top. t: how long the feeling lasts already, in thousandths of a second.

- **In:** Lantern
- **It uses:** `lantern/avatar/brush.c` (`ball_at`, `from_here`, `knot`, `knot_fine` and 4 more); `lantern/look/sums.c` (`down`, `mix_up`, `part`, `size_` and 1 more); `lantern/look/ground.c` (`cosine`, `own_number`, `sine`)
- **Used by:** `lantern/avatar/matsya.c` (`after`, `boat`, `book`, `bubble` and 13 more)

| Piece | Line | What it does |
|---|---|---|
| `after` | 9 | how far something has come that begins at "from" and takes so long: 0 to 256, softly. |
| `soften` | 11 | both ends of the water thin out into single dots. (The ring used to end it. Now nothing does, and it looked cut off.) |
| `soften_foot` | 23 | whatever reaches the lower edge of the sheet thins out before it: Manu's arms. |
| `water` | 31 | the surface: rows of small waves from one side to the other, "y" dots under the middle. Under it more rows, thinner. |
| `under` | 49 | everything below this line is taken off the sheet again: what is under water isn't seen. (y: dots under the middle.) |
| `drops` | 54 | water that flies up from (x, y) and falls again. m: how far on it is, 0 to 256. |
| `bubble` | 64 | a thin ring with a spot of light. |
| `bubbles` | 75 | they rise from (x, y), one after another, and sway. |
| `rays` | 85 | light all around (x, y), from r on, "long_" long. |
| `two_hands` | 94 | Manu's hands, held together like a bowl. front: 0 = what lies behind the fish, 1 = what lies before it. |
| `pot` | 129 | a round pot of clay, "size" big (256 = usual). cracks: how broken it is, 0 to 3. front: the part that hides the fish. |
| `shards` | 152 | the pieces of the pot fly away. m: how far, 0 to 256. |
| `sounds` | 167 | rings of sound from the shell. |
| `boat` | 178 | Manu's boat, with the seven sages in it. (x, y): the middle of its deck. |
| `rope` | 195 | Vasuki, the king of snakes, from the horn to the boat. (From and to: on the sheet.) His head looks back at the end. |
| `book` | 213 | a book of palm leaves between two boards, bound with two strings. |
| `scripture` | 224 | an open book that hovers beside him, with its letters and its light. |
| `sleepy` | 241 | small bubbles that grow and rise, one after another, slowly. |

## `lantern/avatar/water.c`

the water of the pond: the ink in it, and how it flows

(What the pond is, stands in lantern/avatar/pond.c.)

THE INK. The screen is divided into small squares (4 dots wide, or 8 when this laptop needs it easier). Each holds a number: how much ink is in it. The fish leave ink, and then it does what ink does in real water: it's carried along, spreads, gets thinner, and is gone.

THE FLOW. Which way the water goes is kept in much bigger squares, 32 dots wide. Three things make it flow: slow whirls, which are always there; the fish, who pull it along; and the rings that run over it when you press a key.

- **In:** Lantern
- **It uses:** `golem/tools.c` (`give`, `take`); `lantern/look/sums.c` (`down`, `part`); `lantern/look/ground.c` (`sine`)
- **Used by:** `lantern/avatar/pond.c` (`water_calms`, `water_easier`, `water_moves`, `water_pull` and 3 more); `lantern/avatar/koi.c` (`water_drop`); `lantern/avatar/matsya.c` (`water_show`)
- **It keeps:** `water_ink`, `water_next` (the ink in each square (INK_FULL = black), now and next); `water_bits`, `water_wide`, `water_high` (a square is 4 dots wide: 2 bits. 8 dots: 3. And how many there are); `water_end` (below this dot is no water any more); `flow_x`, `flow_y`, `flow_wide`, `flow_high` (256ths of a dot in a second, and FLOW_MID = it stands still)

| Piece | Line | What it does |
|---|---|---|
| `water_squares` | 18 | how many squares are there, if each has so many bits? |
| `water_start` | 20 | the memory for all of it, once. 0 = there isn't enough. |
| `water_stop` | 32 | give the memory back. (The two halves change places: the one in front is what was taken.) |
| `water_easier` | 39 | from now on with squares twice as wide: a quarter of the work. Each takes the ink of the four it covers. |
| `water_drop` | 49 | a drop of ink falls into the water, here (in 16ths of a dot). It's soft: three by three squares. |
| `water_pull` | 60 | at this dot the water is pulled along: so quickly to the right and down (256ths of a dot in a second). |
| `water_calms` | 69 | what was pulled slows down, and is still after about two seconds. |
| `whirl_x` | 77 | the slow whirls at this big square: how it flows to the side changes from above to below, and round again. |
| `whirl_y` | 79 | the same for up and down. |
| `water_moves` | 82 | the ink goes "ms" further. Each square asks: where was the water a moment ago that is here now? It takes the ink from there, a little mixed with its neighbours' (so it spreads), and a little less of it (so it's gone after some seconds). |
| `water_show` | 113 | the ink in the water, onto the sheet, wherever nothing is painted yet. It's made of single dots, like everything. |
