# The map: `eye/pages/`

True for: Golem 77, Lantern 64, Needle 48, Eye 29, Spider 22, Mantle 30

Made by `builder/guides.py` out of the code. Don't change it here.
7 scripts, 54 pieces.

## `eye/pages/borrowed.c`

the page BORROWED: the pieces that somebody else made

At the left all of them (eye/known/borrowed.c): what it is, whether its source is open, and whether it's on this disk. At the right everything about the one you're on, and which of our functions name its files: that comes from the same strings as on the page STRINGS, so it's always as the code is now.

- **In:** Eye
- **It uses:** `golem/tools.c` (`add`, `get16`, `get64`, `length` and 2 more); `eye/draw.c` (`empty_page`, `row`, `short_size`, `spaces` and 1 more); `eye/known/owners.c` (`file_at`, `find_file`, `read_files`, `same_file`); `eye/known/borrowed.c` (`borrowed_file`, `borrowed_piece`, `borrowed_row`); `eye/look/gaze.c` (`gaze_at`, `gaze_place`); `eye/pages/top.c` (`bottom_line`, `top_line`); `eye/code/ask.c` (`def_name`); `eye/code/words.c` (`def_at`); `eye/look/point.c` (`spot`); and 2 other scripts
- **Used by:** `eye/start.c` (`borrowed_draw`, `borrowed_end`, `borrowed_key`, `borrowed_script` and 1 more)
- **It keeps:** `borrowed_on`, `borrowed_many`; `borrowed_t`

| Piece | Line | What it does |
|---|---|---|
| `borrowed_start` | 9 | the page opens. |
| `borrowed_end` | 20 | Eye closes. (There's no memory of its own to give back.) |
| `borrowed_script` | 23 | our script that has to do with it: F2 opens it. |
| `borrowed_size` | 25 | how much room its files take on this disk. 0 = none of them is here. |
| `borrowed_firmware` | 33 | the name that this PC's firmware gives itself. (It writes two bytes for each letter.) |
| `borrowed_told` | 40 | is this name in the text already? |
| `borrowed_users` | 48 | which of our functions name one of its files? As one text. |
| `borrowed_draw` | 66 | the whole page. |
| `borrowed_key` | 108 | 0 = it was for us. 1 = leave. 3 = open our script in Needle. |

## `eye/pages/files.c`

the page FILES: which files are where, and whose

At the left the owners, with how much room their files take. In the middle the files of the one you're on: how big, and who touched each one last. Below: everything that was heard about the file you're on, and the code that names it.

- **In:** Eye
- **It uses:** `eye/draw.c` (`box`, `edge`, `empty_page`, `line` and 4 more); `eye/known/owners.c` (`file_at`, `file_of`, `judge_files`, `owner_name` and 1 more); `golem/tools.c` (`add`, `add_number`, `get64`, `length` and 1 more); `eye/code/words.c` (`def_at`, `script_at`); `eye/known/heard.c` (`heard_at`, `root_of`); `eye/look/gaze.c` (`gaze_at`, `gaze_place`); `eye/pages/live.c` (`one_heard`, `panel_title`); `eye/pages/top.c` (`bottom_line`, `top_line`); `eye/code/ask.c` (`def_name`); and 3 other scripts
- **Used by:** `eye/start.c` (`files_draw`, `files_key`, `files_start_`, `owner_files_`)
- **It keeps:** `some_list`, `some_files`, `some_count`, `file_on`, `file_top` (the files of this owner); `owner_on`, `files_side` (which owner; and where you are: 0 the owners, 1 the files)

| Piece | Line | What it does |
|---|---|---|
| `owner_files_` | 8 | collect the files of the owner you're on. |
| `files_start_` | 18 | the page opens: whose is which file? You stay on the file where you were. |
| `files_draw` | 25 | draw the page: the owners at the left with how much they have, and the files of the chosen one. |
| `files_key` | 94 | 0 = it was for us. 1 = leave. 3 = open this file in Needle. |

## `eye/pages/health.c`

the pages HEALTH and DRIVERS

Golem tests the PC (carapace/health/found.c) and writes what it found to eye\health.txt. Here it is only drawn. The first page shows how healthy each part is, the second who runs it: Golem, the PC's firmware, or nobody yet.

- **In:** Eye
- **It uses:** `eye/draw.c` (`box`, `edge`, `empty_page`, `line` and 4 more); `golem/tools.c` (`add`, `add_number`, `length`, `lower` and 1 more); `eye/look/gaze.c` (`gaze_at`, `gaze_place`); `eye/look/heads.c` (`head`); `eye/look/point.c` (`spot`); `eye/pages/strings.c` (`wrapped`); `eye/pages/top.c` (`bottom_line`); `golem/files.c` (`read_file`)
- **Used by:** `eye/start.c` (`health_draw`, `health_key`, `health_part`, `health_start`)
- **On the pendrive:** `eye\health.txt`
- **It keeps:** `health_text`, `health_rows`, `health_count` (the file, and where each line of it that we show begins); `health_on`, `health_top`; `health_when`, `health_fine`, `health_look`, `health_unknown`

| Piece | Line | What it does |
|---|---|---|
| `piece_at` | 12 | the n-th piece of a line (they are apart by /), at most "most" letters of it. |
| `health_pick` | 20 | choose the lines for this page. On DRIVERS they come in this order: Golem, the firmware, nobody, and what needs none. |
| `health_start` | 40 | read what the last test found, and choose the first part that needs a look. |
| `health_tabs` | 46 | the two pages, THIS PC and DRIVERS. |
| `health_page` | 57 | the first page: a big row for each part: the verdict, its name, and the words. |
| `who_words` | 82 | who runs a part, in words. |
| `drivers_page` | 88 | every chip, and who looks after it. |
| `health_draw` | 111 | the page that is open. |
| `health_key` | 119 | 0 = it was for us. 1 = leave. 4 = test again. |
| `health_part` | 130 | the name of this part, for a page of the guide about it. |

## `eye/pages/live.c`

the page LIVE: the lists at the right, and its keys

*It belongs to eye/pages/top.c, which says what all of it is about.*

- **In:** Eye
- **It uses:** `eye/draw.c` (`box`, `box_empty`, `copy_page`, `empty_page` and 13 more); `golem/tools.c` (`add`, `add_number`, `copy`, `fill` and 4 more); `eye/known/heard.c` (`hear`, `heard_at`, `ring_mid`, `ring_name` and 2 more); `eye/pages/ring.c` (`flight_line`, `label`, `piece_full`, `ring_draw`); `eye/pages/top.c` (`bottom_line`, `sums`, `top_line`); `eye/look/gaze.c` (`gaze_at`, `gaze_place`); `golem/ears.c` (`ear_text`)
- **Used by:** `eye/start.c` (`live_key`, `live_start`, `live_step`, `live_under`); `eye/pages/files.c` (`one_heard`, `panel_title`); `eye/pages/borrowed.c` (`panel_title`); `eye/pages/strings.c` (`panel_title`); `eye/rename/page.c` (`panel_title`)
- **It keeps:** `live_words`, `live_gone`, `live_next` (16 lights and the last one, 96 letters each)

| Piece | Line | What it does |
|---|---|---|
| `is_shown` | 6 | does this line belong to the one you chose on the ring? With nobody chosen, all do. |
| `panel_title` | 8 | a title with a line under it. |
| `one_heard` | 13 | one line of the list, such as: 16:31:04 needle read lantern\lantern.txt 1.2K x3 |
| `lists_draw` | 26 | the lists at the right: who talked to whom, and which files. |
| `live_lists` | 66 | draw only these lists again. |
| `live_under` | 72 | draw all that doesn't move. The lights fly above it. |
| `live_count` | 81 | who stands on the ring, how often each two of them talked, and the sums. |
| `live_news` | 92 | did something happen since the last picture, or was something forgotten? Then bring the page up to date, while the lights go on flying. In the list, and on the ring, everything may have another place afterwards: |
| `live_start` | 120 | where everything stands on the page LIVE: how big the ring is, and where the lists begin. |
| `live_step` | 136 | one picture further. 0 = nothing moves any more. |
| `live_key` | 198 | 0 = it was for us. 2 = show the files of the one you're on. |

## `eye/pages/ring.c`

the page LIVE: the ring

*It belongs to eye/pages/top.c, which says what all of it is about.*

- **In:** Eye
- **It uses:** `eye/draw.c` (`arc`, `box_empty`, `curve`, `own_number` and 5 more); `eye/known/heard.c` (`ring_mid`, `ring_name`, `root_of`); `eye/look/gaze.c` (`gaze_hole`, `pupil_x`, `pupil_y`); `golem/tools.c` (`fill`, `length`); `eye/look/point.c` (`spot`)
- **Used by:** `eye/pages/live.c` (`flight_line`, `label`, `piece_full`, `ring_draw`)
- **It keeps:** `label_x`, `label_y`, `label_w`, `label_count`

| Piece | Line | What it does |
|---|---|---|
| `flight_line` | 6 | the curve from a to b. Every one of them is pulled towards the pupil of the eye in the middle. |
| `piece_full` | 13 | fill one piece of the ring. |
| `label` | 19 | a name outside of the ring, next to its piece. must: also when it would lie over another one. |
| `ring_draw` | 34 | everything that stands still: the web of all that was heard, the ring, the rays, the names. |

## `eye/pages/strings.c`

the page STRINGS: what is attached to what

At the left everything that has a name, script by script; type, and only what has those letters stays. The one you are on stands in the middle: what it is, where it is, and the words written about it. At its left hangs everything that uses it, at its right everything it uses.

- **In:** Eye
- **It uses:** `eye/draw.c` (`box`, `box_empty`, `edge`, `empty_page` and 6 more); `golem/tools.c` (`add`, `add_number`, `copy`, `get64` and 5 more); `eye/code/ask.c` (`comment_of`, `def_name`, `falls`, `has_twin` and 2 more); `eye/look/gaze.c` (`gaze_at`, `gaze_place`, `pupil_x`, `pupil_y` and 1 more); `eye/code/words.c` (`def_at`, `in_extension`, `script_at`); `eye/code/scripts.c` (`belongs`, `list_name`); `eye/pages/top.c` (`bottom_line`, `top_line`); `eye/code/strings.c` (`is_copy_`); `eye/look/point.c` (`spot`); and 2 other scripts
- **Used by:** `eye/start.c` (`choose_def`, `find_names`, `strings_draw`, `strings_key` and 2 more); `eye/pages/borrowed.c` (`wrapped`); `eye/pages/health.c` (`wrapped`); `eye/rename/page.c` (`wrapped`)
- **It keeps:** `names_list`, `marks_list`, `names_`, `row_count`, `name_on`, `name_top`; `users`, `users_count`, `uses`, `uses_count` (the two lists of strings); `side`, `side_on`, `side_top` (where you are: 0 the list, 1 who uses it, 2 what it uses); `chosen_falls` (how many fall with the one in the middle ("chosen": eye/rename/find.c)); `search` (the letters you typed); `way_back`, `way_count` (the ones you came from); `about`, `marks`, `strings_age`; `s_x`, `s_most`, `s_x2` (where the two lists are)

| Piece | Line | What it does |
|---|---|---|
| `choose_def` | 17 | put this one in the middle. |
| `fits_search` | 28 | how well does this name fit what you typed? 1 = the same, 2 = it starts like that, 3 = the letters are in it, 0 = not. |
| `find_names` | 38 | the names that fit what you typed: first those that are the same, then those that begin like it, then those that have it inside. |
| `strings_start` | 63 | the page opens. |
| `wrapped` | 70 | a text in lines of "most" letters, cut between words. Gives how many lines it took. |
| `string_list` | 87 | one of the two lists beside the middle. "strings": draw its strings to the pupil of the eye, and the beads on them, instead of the rows. The beads run the way it goes: from what uses it to it, and from it to what it uses. |
| `what_falls` | 116 | the line that matters most: what breaks without it? |
| `middle` | 140 | the box about the chosen one, under the eye. |
| `strings_move` | 168 | the part of the page that moves: the strings, their beads, and the eye. |
| `strings_draw` | 175 | draw it: the names at the left, and for the chosen one who uses it and what it uses. |
| `strings_key` | 216 | 0 = it was for us. 1 = leave. 3 = open the chosen one in Needle. |

## `eye/pages/top.c`

the line on top of every page, and the sums of what was heard

*It goes on in eye/pages/ring.c, eye/pages/live.c.*

The page LIVE: who talks to whom

The look is taken from pretty-events by MoulikRT (github.com/MoulikRT/pretty-events, MIT), redrawn here in dots of pure black and white, in our own code. Around the ring stands everyone: programs and commands, then the folders of the pendrive, then the internet. When one talks to another, a light flies through the eye in the middle and bursts out on the other side. In the dark behind it: everything that was ever heard. When you open the page it first plays what happened last. After that it's live: it moves only when something happens. Eye stays open while Golem works underneath, and what Golem does then flies at that moment (live_news, eye/pages/live.c).

- **In:** Eye
- **It uses:** `golem/tools.c` (`add_number`, `get64`, `same`, `same_bytes`); `eye/draw.c` (`line`, `short_size`, `words`); `golem/ears.c` (`ear_now`, `second_of`); `eye/known/heard.c` (`heard_at`); `eye/look/heads.c` (`head`); `eye/look/point.c` (`spot`)
- **Used by:** `eye/pages/live.c` (`bottom_line`, `sums`, `top_line`); `eye/pages/borrowed.c` (`bottom_line`, `top_line`); `eye/pages/files.c` (`bottom_line`, `top_line`); `eye/pages/strings.c` (`bottom_line`, `top_line`); `eye/rename/page.c` (`bottom_line`, `top_line`); `eye/pages/health.c` (`bottom_line`); `eye/start.c` (`sums`)
- **It keeps:** `fly_event`, `fly_age` (which one of the heard, and how far it is (0 = this place is free)); `live_at`, `live_wait` (which one flies next, and how many pictures until then); `live_on`, `live_back`; `live_last` (the last one that flew (plus 1)); `ring_in`, `ring_out`, `panel_x` (how big the ring is, and where the lists at the right start); `sum_times`, `sum_hour`, `sum_in`, `sum_out` (for the numbers at the top); `pairs` (how often each two on the ring talked); `hour`, `net_row`, `net_size`, `net_count`; `eye_page`

| Piece | Line | What it does |
|---|---|---|
| `top_number` | 25 | one of the numbers at the top, with its name above it. |
| `top_line` | 29 | the name, the pages, and at the right four numbers. Every page has it. 0 LIVE 1 STRINGS 2 FILES 3 and 4 are about the PC (eye/pages/health.c) 5 BORROWED |
| `bottom_line` | 49 | the line with the keys. |
| `minute_of` | 52 | the minute, counted from long ago (second_of, golem/ears.c). |
| `sums` | 54 | count once through everything that was heard. |
