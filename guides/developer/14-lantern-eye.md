# 14. Lantern: how the eye is made

There are three eyes. Beside the menu (`lantern/eye/dial.c`, `ring.c`, `gaze.c`), on Lantern's old page of strings (`strings.c`, `look.c`), and in the program Eye (`eye/look/gaze.c`). The one beside the menu is the one that never rests (MUST-STAY A2, A11).

**From the middle outwards:**
1. **The eye** is made of the same sand as the words. `gaze_dots` gives grains homes on the lids and in the iris, and marks them as `EYE_LID` or `EYE_IRIS`. `sand_step` asks `eye_sees` for each: a grain of the iris under a lid isn't drawn. `eye_moves` changes `eye_open_` (how open it is, 256 is open) and `look_x`, `look_y` (where it looks). So it blinks and looks around without a single grain flying.
2. **The words inside** (`live_draw`, `ring.c`): who did what, to what, how big, when. They stay inside the ring.
3. **The web** is everything that was ever heard: `dial_record` reads `eye\record.txt` once, into the memory that stays while Lantern is closed.
4. **The ring** gets a piece for everyone who talks, bigger for who talks more (`dial_places`). It's drawn once onto a sheet (`dial_draw`), and each picture only copies that.
5. **The lights.** `dial_listen` looks into the ears before each picture. What is new becomes a light: `dial_send` starts it, `gaze_draw` moves it along its curve. Every light is something that really happened just now. Never add one for show.

The word you're on is lit on the ring too (`dial_mine`), so you see who NEEDLE or HEALTH talks to.

## Script by script

How each one works, what it uses and who uses it, stands in the map: `../map/`.

| Script | What breaks if you change it | How to try it |
|---|---|---|
| `lantern/eye/dial.c` | Who stands on the ring. More than it has room for, and names lie over each other | `eye` commands for a minute, then look |
| `lantern/eye/ring.c` | Drawing it. It runs in each picture, so keep it quick | `lantern\speed.txt`; the words must stay inside the ring |
| `lantern/eye/gaze.c` | Whether the eye is there at all, and awake | Two photos five seconds apart after two minutes without a key |
| `lantern/eye/strings.c, look.c` | The page @eye in `lantern.txt` | a word with `@eye` behind it |
| `lantern/look/drift.c` | Lids and iris are drawn there | as above |

## Matsya and the pig

The eye belongs to WHERE IS MY EYE, the pig to MANTLE OF LIES, Matsya to SIMPLE TRICK (`lantern/menu/face.c`, chapter 13). `look_picture` says who stands there now: `FACE_EYE`, `FACE_PIG`, `FACE_MATSYA`. The circle belongs to the eye alone (his words, 26 December: "Free", "Remove the rings from the pig too"); `face_ring` asks the settings of the other two. Without the ring nothing of it is drawn, and its lights are thrown away.
The eye is sand. The other two are painted: `face_draw` (`gaze.c`) shows the one that's there, `face_fade` the one that goes, as falling dots.

**The pig** (`lantern/avatar/pig.c`) is his own picture, 247 frames of letters. (His text has 294; the last 47 were only the logo of the app the film came from. `pig.py` leaves them out, and `pig_cut` ends the dance there on a PC that still has the older file.) Its file `lantern\pig.bin` lies on the disk and not in `lantern.efi`; `lantern/avatar/pig.py` makes it out of `notes/plan-26dec/pig.txt`. If it's missing, `pig_missing` is 1 and the eye stands in for it.

**The drift** takes both along: `blown` (`lantern/look/blow.c`), dots of Matsya and whole letters of the pig.

**For the AI there's one call:** `matsya_feel(FEEL_TEACHING)`, from anywhere below `matsya.c` in the list. From a menu word: `@feel teaching`. Typed: `feel teaching`. The AI in golem-18 isn't connected yet: it needs only this call.
**For things that happen:** `matsya_when(WHEN_FAILED)`. It asks SETTINGS which feeling that is.

**How he's painted.** There's one brush for everything (`paint`, `brush.c`): a line through a few places, each with a width. It knows how far along and how far from the middle each dot is, and from that come roundness, light, scales, folds. It paints brightness onto a sheet of its own. `sheet_show` makes pure black and white of it, with the blue noise of the wall. On white paper his light stays light: he isn't a negative. INK is whatever the paper isn't.
**How he moves.** `feel_wants` says how he should stand (`want`), and `feel_go` moves `am` a part of the way there in every picture. So no feeling jumps. Another form goes through sand (`apart`).
**While another face stands there** his feelings pass by (`matsya_away`). `him_waits` keeps one until he's seen: the greeting at the start, and one from the word `feel`.
**What it costs.** About 8 thousandths of a second for a picture on the building computer. On the Dell it hasn't been measured. `him_draw` measures it, and then waits as long as it took, so he never takes more than half of the time.

**The koi has a whole pond.** Then the sheet is as big as the picture (`sheet_wide`, `pond_on`), and `sheet_show` leaves out every dot of a word (`solid`): so he swims under them. Nobody has drawn the ways of the fish: each turns a little towards the place where it wants to go (`fish_swims`), and its body follows its nose (`fish_follows`). Matsya's place to go comes from his feeling (`fish_wishes`). What takes the time: painting the fish, about a thousandth of a second for each on the building computer; the ink takes less.

**Traps.** Dividing a number that may be below zero needs `part` (a brow with `/ 2` made an endless line). At most 24 places for a line (KNOTS). What the timer draws while Golem works may take no memory: `brush_start` takes the sheet before.

| Script | What breaks if you change it | How to try it |
|---|---|---|
| `lantern/avatar/brush.c` | Everything of him. Cracks at the outer side of a bend: too few steps (`paint`) | `feel sleep` on white and on black |
| `lantern/avatar/moods.c` | How he stands for each feeling, and how long. A new feeling also needs its word in `sets_him` (`lantern/sets/list.c`) | `feel` and each word |
| `lantern/avatar/man.c` | The half man. The order is from the back to the front | `feel greeting` |
| `lantern/avatar/fish.c` | The little fish. Bubbles come out at `nose_x` | `feel plea` |
| `lantern/avatar/horned.c` | The horned fish. The rope hangs on `horn_x`, bubbles come out at `nose_x` | `feel determined`, `feel sleep` |
| `lantern/avatar/koi.c` | How a koi is painted. Each skin is painted once into a map (`skin_make`): after a change to the spots, `skins_start` has to run again | "Form": koi; `feel happy`, on white and on black |
| `lantern/avatar/water.c` | The ink and the flow. `water_moves` runs over every square in each picture: keep it quick | swim for a minute: the ink must thin out, and never stand still |
| `lantern/avatar/leaves.c` | The leaves: where they lie is a table (`leaf_x`, `leaf_y`, `leaf_kind`) | SETTINGS, LOOK, KOI, "Leaves": many |
| `lantern/avatar/pond.c` | Who swims where, and the rings. What lies at `POND_AT` in the memory that stays: another order there needs another `POND_MARK` | Leave Lantern and come back: everybody is where he was |
| `lantern/avatar/things.c` | Water, pot, boat, books | `feel growing`, `feel victory` |
| `lantern/avatar/pig.c` | The pig, and how its file is read. A new way of packing needs `pig.py` changed too | MANTLE OF LIES for a minute: it begins again after 25 seconds |
| `lantern/avatar/matsya.c` | The scenes, and what comes when | SETTINGS, LOOK, MATSYA |
