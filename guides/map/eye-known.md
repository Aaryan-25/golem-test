# The map: `eye/known/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 32

Made by `builder/guides.py` out of the code. Don't change it here.
3 scripts, 31 pieces.

## `eye/known/borrowed.c`

every piece of Golem that somebody else made

Golem's own code can be read on the page STRINGS. These pieces can't: they came finished, or their code is closed. So here stands what is known about each: who made it, which version, whether its source is open, and where that is. Whether it lies on the disk, and which of our functions name it, isn't written here: Eye looks for itself (eye/pages/borrowed.c).

NONE MAY BE MISSING. The guard (test/eye.py) goes through all files that come along with Golem. If one of them isn't text, and isn't in this list, or if this list names one that isn't there, nothing is published.

- **In:** Eye
- **It uses:** `eye/known/owners.c` (`same_file`)
- **Used by:** `eye/pages/borrowed.c` (`borrowed_file`, `borrowed_piece`, `borrowed_row`); `eye/known/owners.c` (`is_borrowed`)

| Piece | Line | What it does |
|---|---|---|
| `borrowed_row` | 13 | piece number i. 0 = there are no more. Its columns, with / between them: |
| `borrowed_piece` | 31 | column number n of a row. |
| `borrowed_file` | 38 | file number n of a row. 0 = it has no more. |
| `is_borrowed` | 47 | is this file one of them? |

## `eye/known/heard.c`

what was heard, and between whom

It comes from two places: the file eye\record.txt (golem/keeps/diary.c), read once, and the ears themselves, for what isn't in the file yet.

- **In:** Eye
- **It uses:** `golem/tools.c` (`add`, `copy`, `fill`, `get64` and 6 more); `golem/ears.c` (`ear_now`, `ear_old`, `ear_outside`, `ear_take` and 2 more); `golem/files.c` (`close`, `next_in`, `open`, `read_file`); `eye/code/room.c` (`grow`)
- **Used by:** `eye/pages/live.c` (`hear`, `heard_at`, `ring_mid`, `ring_name` and 2 more); `eye/known/owners.c` (`heard_at`, `is_calling`, `is_outside`); `eye/pages/ring.c` (`ring_mid`, `ring_name`, `root_of`); `eye/pages/files.c` (`heard_at`, `root_of`); `eye/start.c` (`hear`, `ring_name`); `eye/pages/top.c` (`heard_at`)
- **On the pendrive:** `eye\`, `eye\record-before.txt`, `eye\record.txt`
- **It keeps:** `ring_names`, `ring_kind`, `ring_times`, `ring_count`, `ring_angle`, `ring_old`; `ring_full` (from how many on this kind's new ones are "others")

| Piece | Line | What it does |
|---|---|---|
| `heard_at` | 5 | entry number i of what was heard. |
| `heard_fits` | 9 | is there room for one more? What was heard has three lists: the entries, and for each one which two on the ring. (It can't grow for ever: the record files are kept small, golem/keeps/diary.c, and a restart begins anew.) |
| `number_at` | 13 | the number at this place of a line, after spaces. |
| `cut_text` | 15 | copy a text without the spaces at its end. |
| `read_diary` | 17 | read one of the diaries: who did what, and when. Lines that don't look right are left out. |
| `read_diaries` | 39 | all files of the record, the oldest first. With a time limit there can be many (golem/keeps/diary.c): then only the newest DIARIES of those with a date. The others are texts you can still open. |
| `heard_forget` | 58 | what is older than the time limit goes from Eye's own list too. The oldest stand first. |
| `hear` | 67 | bring the list up to date. |
| `ring_name` | 87 | the name of number i on the ring. |
| `ring_find` | 92 | the place of this one in the ring. A new one gets a new place, as long as there is room. The ring is a picture, and more than 44 names can't be read on it. So each kind has one place called "others", for all who come when it's full: |
| `is_outside` | 100 | did this go out to the internet? |
| `is_calling` | 102 | did one of our programs call another one? |
| `with_whom` | 104 | what stands at the other end: a program, the folder a file is in, or a place on the internet. |
| `root_of` | 116 | the root of a number, without what's behind the point. |
| `ring_start` | 118 | who stands in the ring: the callers first, then those who are called, then the outside, so that lines cross less. |
| `ring_mid` | 138 | the middle of its piece. (ring_angle is where the piece starts. ring_old is used again here: where it ends.) |

## `eye/known/owners.c`

every file on the pendrive, and whose it is

WHOSE IS IT? In this order: it's one of the pieces that others made (eye/known/borrowed.c). The folder says it (golem\, needle\ ...). Or the code names it. Or it was heard who wrote it. If none of those knows, it belongs to nobody, and it gets a list of its own, so nothing hides.

- **In:** Eye
- **It uses:** `golem/tools.c` (`add`, `fill`, `get64`, `give` and 5 more); `eye/known/heard.c` (`heard_at`, `is_calling`, `is_outside`); `golem/files.c` (`close`, `next_in`, `open`); `golem/ears.c` (`ear`, `ear_text`); `eye/code/ask.c` (`def_name`); `eye/code/room.c` (`grow`); `eye/code/words.c` (`def_at`); `eye/known/borrowed.c` (`is_borrowed`); `golem/code/programs.c` (`program`)
- **Used by:** `eye/pages/files.c` (`file_at`, `file_of`, `judge_files`, `owner_name` and 1 more); `eye/pages/borrowed.c` (`file_at`, `find_file`, `read_files`, `same_file`); `eye/start.c` (`file_at`, `judge_files`, `owner_name`, `read_files`); `eye/known/borrowed.c` (`same_file`)
- **On the pendrive:** `token.txt`
- **It keeps:** `owner_names`, `owner_count`, `owner_size`, `owner_files`; `walk_full` (1 = there are more files than fit); `file_writer`

| Piece | Line | What it does |
|---|---|---|
| `file_at` | 11 | where the notes about file i lie. |
| `owner_name` | 15 | the name of owner number i. |
| `owner_find` | 17 | its number. A new name is added. |
| `file_hash` | 26 | a number made of a file's name, to find it fast. |
| `same_file` | 32 | the same file? Capitals and the kind of slash don't matter. |
| `find_file` | 38 | its number, or NONE. |
| `walk` | 46 | go through a folder, and all folders in it. |
| `file_of` | 62 | the file a heard thing is about (behind the > if it was renamed). NONE = it isn't about a file that is there now. |
| `whose` | 69 | the rules from the top of this script. "wrote" = who was heard writing it (0 = nobody). |
| `read_files` | 98 | walk over the whole pendrive, look who touched what, and say whose each file is. |
| `judge_files` | 104 | whose is each file? By who wrote it last, and else by where it lies. |
