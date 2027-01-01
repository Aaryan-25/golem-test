# The map: `lantern/eye/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 31

Made by `builder/guides.py` out of the code. Don't change it here.
5 scripts, 50 pieces.

## `lantern/eye/dial.c`

the eye beside the menu: who talks to whom, and the lights

*It goes on in lantern/eye/ring.c, lantern/eye/gaze.c.*

The living circle beside the menu, where the moon used to be: the one from the program Eye (eye/pages/ring.c), page LIVE

In the middle is the eye, made of sand. Around it is a double ring, and on the ring stands everyone who talks: programs and commands, then the folders of the pendrive, then the internet. Who talks more gets a bigger piece. The dotted web in the dark behind the eye is everything that was ever heard. When something really happens, a light flies from one to another, through the eye, and bursts out on the other side. Under the eye, inside the ring, stands the last of it in words: LIVE.

The eye looks at the lantern, so it follows you. When you type, it looks at your letters, and when a light flies, at where it goes. The one that belongs to the word you're on (HEALTH: health, ROOM: mantle ...) is lit on the ring. When you leave the laptop alone, the words blow away, and only the lantern and this stay.

(The look comes from pretty-events by MoulikRT, github.com/MoulikRT/pretty-events, MIT; see eye/pages/ring.c.)

WHAT IT COSTS: everything that stands still is drawn once, onto a sheet of its own ("dial_sheet"), and copied into each picture. Only the lights and the eye are drawn anew.

TO CHANGE IT: the numbers right here. Or choose another picture: SETTINGS, "Picture" (nothing, the moon, your own, the eye).

- **In:** Lantern
- **It uses:** `golem/ears.c` (`ear_at`, `ear_now`, `ear_old`, `ear_outside` and 4 more); `golem/tools.c` (`copy`, `fill`, `get64`, `give` and 2 more); `golem/files.c` (`read_file`); `lantern/look/sums.c` (`root_of`)
- **Used by:** `lantern/eye/gaze.c` (`dial_listen`, `dial_mid`, `dial_name`, `dial_places` and 1 more); `lantern/eye/ring.c` (`dial_mid`, `dial_name`)
- **On the pendrive:** `eye\record.txt`
- **It keeps:** `dial`; `dial_names`, `dial_pairs` (the names; and how often each two talked (at most 255)); `dial_from`, `dial_to` (where the piece of each one begins and ends: a full turn is 4096); `dial_a`, `dial_b` (the two that talked last); `fly_a`, `fly_b`, `fly_age` (from whom, to whom, and how far (0 = this place is free)); `dial_dirty` (1 = the sheet has to be drawn again); `busy_in` (1 = a timer is drawing just now (lantern/start/close.c)); `dial_next` (not before this second)

| Piece | Line | What it does |
|---|---|---|
| `dial_name` | 36 | the name of number i on the ring. |
| `dial_find` | 38 | the number of this name on the ring. A new one gets a place. kind: 0 a program or a command, 1 a folder, 2 outside. |
| `dial_hear` | 48 | one line of the record: "who" did this with "what". (The same rules as in eye/known/heard.c.) |
| `dial_cut` | 66 | a column of such a line, without the spaces at its end. |
| `dial_record` | 68 | read Eye's list of who really talked to whom, so the lines in the ring are true ones. |
| `dial_places` | 86 | who stands where. The three kinds are kept together, with a little room between them. |
| `dial_mid` | 96 | the middle of a program's piece of the ring, as an angle. |
| `dial_send` | 102 | a light sets off from one name on the ring to another. If six are flying already, this one isn't shown. |
| `dial_anew` | 115 | with a time limit things are forgotten, and whoever is on the ring only because of them has to go. So count again from the beginning: the record, and what isn't in it yet. That reads a file, so not while a timer draws, and at most once a minute. |
| `dial_listen` | 124 | has something been heard since the last time? Each new thing sends a light. |

## `lantern/eye/gaze.c`

the eye beside the menu, the pig or Matsya: what the rest of Lantern asks for

*It belongs to lantern/eye/dial.c, which says what all of it is about.*

- **In:** Lantern
- **It uses:** `lantern/eye/ring.c` (`dial_draw`, `flight_line`, `piece_full`, `ray` and 2 more); `lantern/eye/dial.c` (`dial_listen`, `dial_mid`, `dial_name`, `dial_places` and 1 more); `lantern/avatar/matsya.c` (`matsya_away`, `matsya_start`, `matsya_time`, `scene`); `golem/tools.c` (`fill`, `same`, `take`); `lantern/avatar/pig.c` (`pig_dance`, `pig_half`, `pig_show`); `lantern/avatar/brush.c` (`light_from`, `sheet_show`); `lantern/eye/look.c` (`eye_dots`, `eye_moves`); `lantern/avatar/pond.c` (`pond_took`); `lantern/box/box.c` (`bar_left`); and 7 other scripts
- **Used by:** `lantern/look/picture.c` (`gaze_dots`); `lantern/menu/place.c` (`gaze_place`); `lantern/start/draw.c` (`gaze_draw`); `lantern/start/pages.c` (`face_leaves`); `lantern/start/wake.c` (`face_leaves`)
- **It keeps:** `spider` (what the spider does now, 0 = it isn't there (lantern/pages/spider.c)); `face_went`, `face_fades`, `face_x` (who is going, how much of it is still there (of 256), and where it was); `pig_there` (how much of the pig is there); `dial_where` (the word that dial_on was worked out for); `dial_step` (thousandths of a second that the lights haven't used yet)

| Piece | Line | What it does |
|---|---|---|
| `gaze_place` | 9 | is there room for it at the right? Then this is its place. (menu_place asks, in lantern/menu/place.c.) |
| `gaze_dots` | 33 | the homes of the eye's sand. What the words don't need, but not all of it. |
| `dial_mine` | 41 | who on the ring belongs to the word you're on? (plus 1; 0 = nobody) |
| `between` | 53 | this number, but not further from 0 than "most". |
| `him_draw` | 63 | Matsya, one picture further: he looks at x, y. (lantern/avatar/matsya.c) |
| `face_leaves` | 95 | the menu changes: remember who stood there. (Called before menu_place, which works out who comes.) |
| `face_fade` | 104 | the one that goes, one picture further. The same one comes back at once: then there's nothing to do. |
| `face_draw` | 112 | the one that is painted, one picture further. It looks at x, y (the pig doesn't care: it dances). |
| `gaze_draw` | 124 | one picture further. |

## `lantern/eye/look.c`

the page EYE: how it looks

*It belongs to lantern/eye/strings.c, which says what all of it is about.*

- **In:** Lantern
- **It uses:** `golem/tools.c` (`add`, `add_number`, `length`); `lantern/look/sums.c` (`chance`, `less`, `wave`); `lantern/pages/words.c` (`put_at`, `say`); `lantern/eye/strings.c` (`eye_name`); `lantern/look/fly.c` (`form_grain`); `lantern/look/pixels.c` (`dot`)
- **Used by:** `lantern/eye/gaze.c` (`eye_dots`, `eye_moves`); `lantern/start/pages.c` (`eye_dots`, `eye_place`); `lantern/start/start.c` (`eye_place`, `eye_words`); `lantern/look/drift.c` (`eye_sees`); `lantern/start/draw.c` (`eye_draw`); `lantern/start/words.c` (`eye_words`)

| Piece | Line | What it does |
|---|---|---|
| `eye_place` | 7 | where the eye stands on this page, and how big it is. |
| `point_x` | 16 | where script i stands on the wide ring around the eye, from left to right. |
| `point_y` | 18 | how high the point of script number i stands on the ring. |
| `eye_dots` | 20 | the homes of the grains: the two lids, the iris with its rays, and the rim of the pupil. "many": so much sand. |
| `eye_sees` | 42 | is this grain of the iris between the lids now? (x, y in dots) |
| `tie_draw` | 50 | a string from script a, through the pupil, to script b: a curve. "beads": which way they run (1 = from a to b). |
| `square` | 65 | a small diamond of dots with its middle at x, y. |
| `eye_moves` | 76 | one picture further: it blinks, and looks slowly towards "to_x, to_y" (how far from its middle, in 16ths of a dot). |
| `eye_strings` | 91 | the points, and the strings of the script "eye_on". |
| `eye_draw` | 103 | the page: it looks at the script you're on. |
| `eye_words` | 109 | the list, and the two lines under it. |

## `lantern/eye/ring.c`

the eye beside the menu: its ring, its names, and the words inside

*It belongs to lantern/eye/dial.c, which says what all of it is about.*

- **In:** Lantern
- **It uses:** `golem/tools.c` (`add`, `add_number`, `fill`, `get64` and 1 more); `lantern/look/ground.c` (`cosine`, `dust`, `line`, `own_number` and 1 more); `lantern/look/sums.c` (`down`, `root_of`, `size_`); `lantern/eye/dial.c` (`dial_mid`, `dial_name`); `lantern/look/pixels.c` (`dot`, `fill_grid`); `golem/ears.c` (`ear_at`); `lantern/sets/file.c` (`put_text`)
- **Used by:** `lantern/eye/gaze.c` (`dial_draw`, `flight_line`, `piece_full`, `ray` and 2 more)
- **It keeps:** `label_x`, `label_y`, `label_w`, `label_count`; `dial_sheet` (everything that stands still); `dial_on`, `dial_seen_on` (the one that belongs to the word you're on (plus 1; 0 = none), now and when the sheet was drawn)

| Piece | Line | What it does |
|---|---|---|
| `round_x` | 7 | where the point at angle a, r dots from the middle of the ring, lies from left to right. (round_y: from top to bottom.) |
| `round_y` | 9 | how high a point lies that is at angle a and r steps from the middle. |
| `arc` | 11 | a piece of a circle, made of single dots. |
| `ray` | 13 | a straight line from the middle outwards, from one distance to another. |
| `bend` | 15 | a point on a curve from a to c that is pulled towards b. t goes from 0 to 256. |
| `flight_line` | 17 | the curve from a to b, pulled towards the pupil. Only the piece between "from" and "to" (of 256). |
| `piece_full` | 31 | fill one program's whole piece of the ring: that is the one you have chosen. |
| `small_word` | 36 | a name in the small letters. turned: black on a white bar. |
| `label` | 53 | a name outside of the ring, beside its piece. "must": also when it lies over another one. |
| `live_line` | 73 | one of these lines, in the middle under the eye. "k" is its number: the ring gets narrower further down, so there is less room. |
| `live_draw` | 82 | the last thing on the ears (golem/ears.c), as those lines. Without a size there is one line less. |
| `dial_draw` | 98 | draw what stands still on the ring onto a sheet of its own: the web, the ring, the names. Each picture then only copies it. |

## `lantern/eye/strings.c`

the page EYE: which script uses which

*It goes on in lantern/eye/look.c.*

Where is my eye: every script of the system, and the strings between them

At the left: all scripts. At the right: an eye made of sand, with the scripts as points around it. It looks at the one you're on, and strings run from there, through the pupil, to every script that it uses, and that uses it. Beads run along them: away from it to what it uses, and towards it from what uses it. So before you change a script, you see what hangs on it. Enter opens it in the editor.

This page is the face. The program Eye (eye.c) goes deeper: what happens live, every name, and whose file is whose. Tab opens it.

HOW IT KNOWS: it reads the code itself. Round 1: which functions does each script make? (A line that begins with a letter, and has a name with a "(" behind it.) Round 2: which names with a "(" behind them stand in each script, and who made those?

- **In:** Lantern
- **It uses:** `golem/tools.c` (`copy`, `give`, `is_number`, `length` and 4 more); `golem/files.c` (`read_file`)
- **Used by:** `lantern/start/start.c` (`eye_name`, `eye_room`); `lantern/eye/look.c` (`eye_name`); `lantern/start/pages.c` (`eye_look`)
- **It keeps:** `eye_names`, `eye_ties`, `eye_count` (the names; ties[a * EYES + b]: how often a uses something of b); `made_hash`, `made_by` (round 1: a number for each function's name, and which script made it); `eye_on`, `eye_top` (the script you're on, and the first one on the screen); `eye_clock` (its clock. (How open it is, 256 = open, and where it looks, in 16ths of a dot, stand in lantern/look/sand.c))

| Piece | Line | What it does |
|---|---|---|
| `eye_name` | 23 | the name of script i. |
| `is_word` | 25 | can this letter be part of a name in the code? |
| `eye_add` | 27 | a script for the list, once. |
| `folder_same` | 34 | are two scripts in the same folder? |
| `maker` | 45 | who made this function, seen from script "from"? First its own folder, then Golem's (all programs have those), then Carapace's. 255 = nobody. |
| `eye_read` | 59 | go through one script. Round 0: note the functions it makes. Round 1: note what it uses. |
| `eye_room` | 105 | the list and the strings lie behind the sand in the memory that stays, so they are read only when you open the eye. |
| `eye_look` | 111 | read all scripts of the pendrive. 0 = not enough memory. |
