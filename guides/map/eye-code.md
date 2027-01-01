# The map: `eye/code/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 31

Made by `builder/guides.py` out of the code. Don't change it here.
6 scripts, 50 pieces.

## `eye/code/ask.c`

asking: what is this, who uses it, and what is written above it?

*It belongs to eye/code/words.c, which says what all of it is about.*

- **In:** Needle, Eye
- **It uses:** `eye/code/words.c` (`def_at`, `hash_of`, `name_letter`, `script_at`); `golem/tools.c` (`fill`, `get64`, `same`, `same_bytes`); `eye/code/scripts.c` (`list_name`); `eye/code/strings.c` (`is_copy_`); `golem/code/programs.c` (`list_of`)
- **Used by:** `eye/pages/strings.c` (`comment_of`, `def_name`, `falls`, `has_twin` and 2 more); `needle/guide/about.c` (`comment_of`, `def_name`, `kind_name`, `strings_of`); `needle/files/hangs.c` (`def_name`, `strings_of`); `eye/known/owners.c` (`def_name`); `eye/pages/borrowed.c` (`def_name`); `eye/pages/files.c` (`def_name`); `eye/rename/do.c` (`def_name`); `eye/rename/find.c` (`def_name`); `eye/rename/guides.c` (`kind_name`); and 2 other scripts
- **It keeps:** `told_is`

| Piece | Line | What it does |
|---|---|---|
| `def_name` | 6 | its name (in a file's name, \\ becomes \). |
| `has_twin` | 16 | is there another one with this name, in another program? Then its script has to be said too. (All names with the same hash hang behind each other, so only those few have to be looked at.) |
| `kind_name` | 28 | the kinds of names in the code, in words. |
| `strings_of` | 39 | everything that hangs on it (way 0: who uses it), or that it hangs on (way 1). For a script: the other scripts. Fills "to", at most "most"; gives how many. |
| `falls` | 67 | if this one goes, how many go with it in the end? Who uses it, who uses those, and so on. "marks" is a byte for each def. |
| `told_name` | 87 | does this line of a note begin with names and a ":"? Then their place, else 0. "is" = is this name one of them? |
| `told_other` | 100 | is the first name at this place the name of another piece of the code? |
| `comment_of` | 113 | the words about it: the lines with // right above it, or behind it on the same line. "to" has room for "most" letters. |

## `eye/code/names.c`

reading them the first time: everything that gets a name

*It belongs to eye/code/words.c, which says what all of it is about.*

- **In:** Needle, Eye
- **It uses:** `eye/code/words.c` (`def_at`, `new_def`, `r_is`, `r_type` and 2 more); `golem/tools.c` (`get64`)
- **Used by:** `eye/code/strings.c` (`read_names`)

| Piece | Line | What it does |
|---|---|---|
| `skip_over` | 9 | we're at an opening sign; go on to behind the closing one. "deep" counts how many are open: another { inside makes it one more, a } one less. At 0 it's the one we began with. |
| `read_names` | 19 | go through one script from word to word. We only stop at the four things that give a name out here: enum, typedef, and a type (u64, u8, void), behind which stands a function (then a "(" follows) or a shared variable (then an "=", a "[", a "," or a ";" does). |

## `eye/code/room.c`

the memory where everything it knows lies

Eye closes for a moment whenever Golem looks on GitHub. Reading all the code again each time would be slow, so all of it lies in memory that stays, "the room", and the ears remember where it is. The room itself is small: a few numbers, and the lists. Each list has its own memory, and takes more when it gets full (golem/tools.c), so there's no number here that Golem's code could outgrow. If the PC has no memory left, something is missing in the map. Then code_missing isn't 0, and Eye says so everywhere.

- **In:** Needle, Eye
- **It uses:** `golem/tools.c` (`get64`, `list_fit`, `list_start`, `put64` and 1 more); `golem/ears.c` (`ear_at`, `ear_changes`, `ears_forget`)
- **Used by:** `eye/code/strings.c` (`grow`, `room_list`, `room_places`); `eye/start.c` (`ears_changed`, `room_keep`, `room_start`); `needle/files/hangs.c` (`ears_changed`, `room_keep`, `room_start`); `eye/code/scripts.c` (`grow`); `eye/code/words.c` (`grow`); `eye/known/heard.c` (`grow`); `eye/known/owners.c` (`grow`)
- **It keeps:** `room`; `scripts_`, `script_count`, `script_long` (every script: its name, and a few numbers; how many bytes each takes); `code`, `code_used` (the text of all of them, one behind the other); `defs`, `def_count` (everything that has a name, nine numbers each); `ties`, `tie_count` (every string: from, to, how often); `hashes` (to find a name quickly); `heard`, `heard_count`, `heard_sure`, `heard_from`; `heard_who`, `heard_with` (for each: which two on the ring); `files_`, `file_count`, `file_hashes`; `code_number`, `files_number` (what the ears had counted when the code and the files were last read); `code_missing`; `seen_number` (... and when you last saw LIVE); `heard_read` (1 = the record on the pendrive was read)

| Piece | Line | What it does |
|---|---|---|
| `room_list` | 36 | the four numbers of list i. |
| `list_place` | 38 | where list i lies now. |
| `room_places` | 40 | where everything is now. After a list grew, it lies somewhere else. |
| `grow` | 49 | there has to be room for n things in list i. 0 = there is no memory left. |
| `room_start` | 55 | find the room, or make a new one. 0 = not enough memory. |
| `room_keep` | 74 | remember how full the lists are, so that Eye needn't read all code again the next time it opens. |
| `ears_changed` | 84 | since that count, was a file written, renamed or deleted? only_code: only scripts count. |

## `eye/code/scripts.c`

getting the scripts from the pendrive

*It belongs to eye/code/words.c, which says what all of it is about.*

- **In:** Needle, Eye
- **It uses:** `golem/tools.c` (`copy`, `fill`, `get64`, `give` and 4 more); `eye/code/words.c` (`def_at`, `ext_words`, `in_extension`, `new_def` and 1 more); `golem/code/scripts.c` (`script_line`, `uses_line`, `uses_next`); `golem/files.c` (`exists`, `read_file`); `eye/code/room.c` (`grow`); `golem/code/programs.c` (`program`); `golem/ears.c` (`ear_text`)
- **Used by:** `eye/code/strings.c` (`add_extension`, `add_program`, `add_script`, `is_extension` and 3 more); `eye/pages/strings.c` (`belongs`, `list_name`); `eye/rename/find.c` (`belongs`, `is_extension`); `eye/code/ask.c` (`list_name`); `eye/pages/files.c` (`list_name`); `eye/rename/do.c` (`list_name`); `needle/files/hangs.c` (`list_name`)
- **It keeps:** `ext_number` (how many extensions there are so far); `there`, `there_count` (every script on the pendrive: 100 letters each)

| Piece | Line | What it does |
|---|---|---|
| `list_name` | 13 | what list i is called. |
| `add_script` | 16 | read this one, unless we have it. "bit": the program that uses it. |
| `add_for` | 34 | this script belongs to the extension that is being added, and so do those that it uses. |
| `add_extension` | 47 | an extension. It's a program of its own, made of needle/extend.c, its own script, and what both of them name. |
| `add_program` | 55 | a list (golem.c), and every script it names. must: 0 = one that isn't there is left out: the laptop gets danger mode's own scripts only from the first image. |
| `there_at` | 74 | the name of number i of them. |
| `not_here` | 76 | folders where no living script lies: what is kept, thrown away, fetched, or belongs to a room. |
| `scripts_there` | 85 | write down every script in this folder, and in the folders inside it. |
| `is_extension` | 102 | does it lie where extensions lie? 1 = one of yours, 2 = a copy: Needle's own, or one that it gave you. |
| `belongs` | 110 | does a program or an extension have this script? |

## `eye/code/strings.c`

reading them the second time: what uses what

*It belongs to eye/code/words.c, which says what all of it is about.*

- **In:** Needle, Eye
- **It uses:** `eye/code/words.c` (`def_at`, `find_def`, `find_more`, `name_letter` and 6 more); `eye/code/scripts.c` (`add_extension`, `add_program`, `add_script`, `is_extension` and 3 more); `golem/tools.c` (`fill`, `get64`, `list_end`, `list_start` and 2 more); `eye/code/room.c` (`grow`, `room_list`, `room_places`); `eye/code/names.c` (`read_names`); `golem/code/programs.c` (`list_of`); `golem/ears.c` (`ear`)
- **Used by:** `eye/rename/find.c` (`is_copy_`, `is_list`); `needle/files/hangs.c` (`is_list`, `read_code`); `eye/code/ask.c` (`is_copy_`); `eye/pages/strings.c` (`is_copy_`); `eye/rename/guides.c` (`is_copy_`); `eye/start.c` (`read_code`); `needle/guide/about.c` (`is_copy_`)
- **It keeps:** `own_at`, `own_long`, `own_count`; `hunt_set`, `hunt`, `hunt_new`, `hunt_clash`; `hunt_map`; `hunt_hit`

| Piece | Line | What it does |
|---|---|---|
| `own_add` | 17 | this name belongs to the function that is being read now, so it isn't the shared one. (more than 64 don't fit. Then the map isn't sure any more, and has to say so.) |
| `is_own` | 23 | does the word we're at mean one of the function's own variables? |
| `names_a_file` | 31 | is this text the name of a file? No spaces, and either a \\ in it or a known ending. |
| `used` | 46 | the name that was just read is used by i. Write it down, or mark it when we're on a hunt. (firmware_function is a word of the compiler's own. Like every other kind of thing it has a place where it gets its name.) |
| `read_ties` | 60 | go through the inside of number i, word by word. Three things can happen to a name in there: 1. it stands behind a type (u64 a): then the function gives it out itself, and from here to the closing } it means that one ("own_add") 2. it's one of those: |
| `is_copy_` | 100 | does this one stand in a script that is only a copy? |
| `is_list` | 102 | is this script one of the lists, like golem.c? |
| `read_code` | 106 | all of it. First every script that lies on the pendrive is written down; then they are read, program by program, extension by extension, and the rest; then the names in them; and then what uses what. |

## `eye/code/words.c`

reading the code: its words, and the lists of names and strings

*It goes on in eye/code/scripts.c, eye/code/names.c, eye/code/strings.c, eye/code/ask.c.*

Reading the code: every name, and who uses it

It reads all scripts on the pendrive twice. The first time it writes down everything that gets a name: functions, shared variables, numbers (enum), the scripts themselves. The second time it looks inside each of them: every name in there is a string from the one to the other. File names between quotes ("golem\\done.txt") count too, so you see which code touches which file.

- **In:** Needle, Eye
- **It uses:** `golem/tools.c` (`get64`, `is_number`, `lower`, `same_bytes`); `eye/code/room.c` (`grow`)
- **Used by:** `eye/code/strings.c` (`def_at`, `find_def`, `find_more`, `name_letter` and 6 more); `eye/rename/find.c` (`def_at`, `find_def`, `find_more`, `name_letter` and 3 more); `eye/code/names.c` (`def_at`, `new_def`, `r_is`, `r_type` and 2 more); `eye/code/scripts.c` (`def_at`, `ext_words`, `in_extension`, `new_def` and 1 more); `eye/code/ask.c` (`def_at`, `hash_of`, `name_letter`, `script_at`); `eye/pages/strings.c` (`def_at`, `in_extension`, `script_at`); `eye/rename/guides.c` (`def_at`, `name_letter`, `script_at`); `eye/rename/page.c` (`def_at`, `name_letter`, `script_at`); `needle/guide/about.c` (`def_at`, `name_letter`, `script_at`); and 6 other scripts
- **It keeps:** `r_at`, `r_end`, `r_line` (where we are in the code, where to stop, and on which line); `r_word`, `r_from`, `r_long`, `r_on` (the word: which kind, where, how long, on which line)

| Piece | Line | What it does |
|---|---|---|
| `ext_words` | 19 | how many numbers of 64 bits there are for the extensions. |
| `script_at` | 21 | where the notes about script i lie. |
| `same_program` | 24 | is there a program (or an extension) that both scripts are in? A script is always together with itself, also one that belongs to nothing. |
| `in_extension` | 32 | does this script belong to any extension? |
| `def_at` | 38 | where the nine numbers of def i lie. |
| `name_letter` | 45 | may this letter stand in a name? |
| `read_word` | 47 | the next word of the code: a name, a number, a text or a sign. Notes are stepped over. |
| `r_is` | 71 | is it this word? |
| `r_type` | 73 | does it name a type? |
| `hash_of` | 77 | a number made out of the letters of a name: where to look for it in the list. |
| `new_def` | 84 | write down that something gets a name here: what kind, where the name stands, how long it is, which script, which line. |
| `find_from` | 93 | which def does this name mean, when it stands in that script? Two programs may both have a "desk": it's the one that is in the same program as the script. i: where to go on (counted from 1): the row of names with this hash, or the rest of it. |
| `find_def` | 104 | the first one that it can mean. |
| `find_more` | 107 | a script can be in several programs, and each of them may have its own "desk". Then it means all of these: the next one after f. |
| `tie` | 109 | one more string. The ones of the same user come one after the other, so a double one is close by. |
