# The map: `carapace/disk/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 31

Made by `builder/guides.py` out of the code. Don't change it here.
11 scripts, 71 pieces.

## `carapace/disk/backup.c`

backup: your own files onto a second pendrive

*It belongs to carapace/disk/inside.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_date`, `alarm_clock`, `ask` and 4 more); `golem/files.c` (`close`, `open_in`, `part_top`, `way_ends` and 2 more); `golem/screen.c` (`page_drop`, `show`, `show_line`, `show_number`); `carapace/disk/files.c` (`in_all`, `in_memory`); `carapace/disk/install.c` (`in_yes`); `golem/online/usb.c` (`usb_look`)
- **Used by:** `golem/commands/run.c` (`backup`)

| Piece | Line | What it does |
|---|---|---|
| `backup` | 8 | the command: copy what is yours onto another pendrive, after a yes. Never from a task. |

## `carapace/disk/fat.c`

an empty FAT32, the way files are kept

*It belongs to carapace/disk/sectors.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`ask`, `copy`, `fill`, `get16` and 4 more); `carapace/disk/sectors.c` (`part_settled`, `part_write`)
- **Used by:** `carapace/disk/inside.c` (`fat_plan`, `fat_row`); `carapace/disk/part.c` (`fat_make`)
- **It keeps:** `fat_each`, `fat_long`, `fat_data`, `fat_pieces`

| Piece | Line | What it does |
|---|---|---|
| `fat_plan` | 12 | how a part of this many blocks is divided: how big the pieces are, how long the FAT, and where the files begin. |
| `fat_row` | 24 | a row of a folder. |
| `fat_make` | 33 | write one into the new part. It has the folders mantle\disks and mantle\saves from the beginning. The first block comes last: without it, it's no file system at all. |

## `carapace/disk/files.c`

files, from one top folder to another

*It belongs to carapace/disk/inside.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`alarm_clock`, `ask`, `copy`, `get16` and 10 more); `golem/files.c` (`close`, `get_info`, `next_in`, `open_in` and 4 more); `golem/filing/copy.c` (`filing_yours`, `last_part`); `golem/screen.c` (`show`, `show_line`); `carapace/disk/stick.c` (`stick_goes`); `golem/filing/paths.c` (`path_join`)
- **Used by:** `carapace/disk/install.c` (`in_all`, `in_file`, `in_memory`, `in_part`); `carapace/disk/stick.c` (`in_all`, `in_file`, `in_memory`, `in_part`); `carapace/disk/backup.c` (`in_all`, `in_memory`)
- **On the pendrive:** `golem\failed`, `golem\old-disk`, `golem\parts-`, `golem\trying`, `lantern\lantern.txt`, `mine\`
- **It keeps:** `in_files`, `in_bytes`, `in_bad` (so many went over; so many didn't); `in_a`, `in_b`; `in_secrets`, `in_only_yours`; `in_stick` (1 = it's a pendrive of Golem's own that is being filled)

| Piece | Line | What it does |
|---|---|---|
| `in_file` | 8 | one file, piece by piece, however big. Then both are read once more and compared. 1 = it's the same. |
| `in_skip` | 44 | what doesn't come along. "secrets": your token and the kept keys. Notes about something that was being tried belong to this moment, not to a fresh start. |
| `in_all` | 59 | a folder and everything below it. "under": where it goes (empty = the same place). |
| `in_memory` | 106 | take the two big places through which files are copied and compared, once. |
| `in_part` | 110 | the firmware's name for part "which" (1 or 2) of the disk, now that it's divided. "at" gets the place of the step that says which part. |

## `carapace/disk/firmware.c`

the firmware's list of what can be started

*It belongs to carapace/disk/inside.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `ask`, `copy`, `fill` and 8 more)
- **Used by:** `carapace/disk/install.c` (`in_entry`)
- **It keeps:** `name_global`; `in_wide`

| Piece | Line | What it does |
|---|---|---|
| `in_word` | 8 | a word the way the firmware's list wants it: two bytes for each letter. It lies in in_wide until the next call. |
| `in_entry` | 19 | a line "Golem" that leads to our file on part 1, and it comes first. The other lines stay as they are, behind it. An older line of ours is used again. |

## `carapace/disk/inside.c`

the disk inside: finding it, and making it new

*It goes on in carapace/disk/files.c, carapace/disk/firmware.c, carapace/disk/install.c, carapace/disk/stick.c, carapace/disk/backup.c.*

Putting Golem on the disk inside the PC, and a backup onto a second pendrive

```
  install          only looks: which disk, what is on it, how it would be divided, and what would go with it
  install start    THE WHOLE DISK FOR GOLEM (his decision, 24 Dec 2026, 14:42). Windows and everything else on it is gone afterwards. Only by hand, and only after a whole sentence is typed
  install copy     if it stopped after the disk was divided: the files again, and the rest
  install pendrive a pendrive that has only Golem on it: carapace/disk/stick.c
  backup           your files onto a second pendrive (a FAT one), into golem-backup\DATE. It asks what to take
```

HOW THE DISK IS DIVIDED: a list of the new kind (GPT; carapace/disk/sectors.c explains it), and two parts:

```
  1  GOLEM6        16 GB, FAT32. Golem, your texts, everything that is on the pendrive now. Its kind is "start-up", so the firmware looks into it for something to start: \EFI\BOOT\BOOTX64.EFI
  2  GOLEM ROOMS   all the rest, FAT32: big disks and saves of the rooms. It's what 2:\ means (golem/files.c)
```

THE ORDER, and what a power cut does:

```
  1. The first MB of the disk and its last 33 blocks go into two files on the pendrive (golem\old-disk-front.bin and -end.bin): the old list of parts. Until step 2 nothing on the disk has changed.
  2. Both new file systems, then the new list at the end, then the one at the front, and the first block last. From here on Windows can't start any more. If it stops: "install start" again.
  3. The files, one by one. Each is read back from the disk and compared. If it stops: "install copy".
  4. A line in the firmware's own list of what can be started, if you say y. (Without it most PCs find the file of step 3 by themselves.)
```

The pendrive isn't changed, but for the two files. It stays as it is and goes on starting: that's the way back if the disk doesn't start.

WHICH DISK? Exactly one may fit: it can't be pulled out, it can be written, it has blocks of 512 bytes and at least 24 GB, and Golem didn't come from it. If two fit, nothing is done.

- **In:** Golem
- **It uses:** `golem/tools.c` (`ask`, `copy`, `fill`, `get16` and 8 more); `golem/files.c` (`way_ends`, `way_last`, `way_of`); `carapace/disk/fat.c` (`fat_plan`, `fat_row`); `carapace/disk/parts.c` (`part_name`); `carapace/disk/sectors.c` (`check32`); `carapace/health/check.c` (`ticks`); `golem/online/usb.c` (`usb_look`); `golem/screen.c` (`show`); `golem/seal/prints.c` (`sha256`)
- **Used by:** `carapace/disk/install.c` (`in_fat`, `in_find`, `in_lists`, `in_read` and 1 more); `carapace/disk/stick.c` (`in_fat`, `in_lists`, `in_places`, `in_read` and 1 more)
- **It keeps:** `in_disk`, `in_handle`, `in_media`, `in_last` (the disk: its offers, the firmware's name for it, its number, its last block); `in_armed` (1 = the sentence was typed. in_write does nothing without it); `in_room`, `in_back` (room for writing and for reading back); `in_two`, `in_two_end` (part 2); `in_why`; `kind_start`; `in_number` (the long number of part 1)

| Piece | Line | What it does |
|---|---|---|
| `in_places` | 36 | the two places in memory for writing and reading back, taken once. 0 = there isn't enough memory. |
| `in_find` | 43 | which disk? 0 = none, or not exactly one, and in_why says it. |
| `in_read` | 79 | read blocks from the inside disk, through a place in memory that the firmware accepts. It refuses anything beyond the last block. |
| `in_write` | 86 | the only place that writes on the disk block by block. Each piece is read back at once. |
| `in_settled` | 93 | tell the disk to really write what it still holds in its own memory. Until then a power cut could lose it. |
| `in_fat` | 97 | write an empty FAT32 between these two blocks, with this name. 1 = all of it is written. |
| `in_dice` | 156 | 16 bytes that nobody else has, for the name of the disk and of its part. |
| `in_line` | 165 | one row of the list of parts: what kind, a number of its own, from which block to which, and its name (two bytes for each letter). |
| `in_head` | 172 | the head of such a list: where it lies, where its copy lies, and a checksum over the list and over itself, so the firmware can see that it's whole. |
| `in_lists` | 182 | write the list of parts twice, at the end and at the front, as the rules for such disks want it. The copy goes first: if the power fails between the two, one good list is there. |

## `carapace/disk/install.c`

install: Golem onto the disk inside

*It belongs to carapace/disk/inside.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/files.c` (`close`, `exists`, `make_folder`, `on_disk` and 5 more); `golem/tools.c` (`alarm_clock`, `ask`, `get16`, `get32` and 5 more); `golem/screen.c` (`key`, `page_drop`, `read_line`, `show` and 2 more); `carapace/disk/inside.c` (`in_fat`, `in_find`, `in_lists`, `in_read` and 1 more); `carapace/disk/files.c` (`in_all`, `in_file`, `in_memory`, `in_part`); `drivers/power/battery.c` (`battery_look`, `battery_seen`); `golem/code/programs.c` (`running_file`, `whole`); `carapace/disk/firmware.c` (`in_entry`); `carapace/disk/parts.c` (`part_name`); and 6 other scripts
- **Used by:** `carapace/disk/stick.c` (`in_golem`, `in_yes`); `carapace/disk/backup.c` (`in_yes`); `golem/commands/run.c` (`install`)
- **On the pendrive:** `EFI\BOOT`, `EFI\BOOT\BOOTX64.EFI`, `golem\newest.efi`, `golem\old-disk-end.bin`, `golem\old-disk-front.bin`
- **It keeps:** `in_task` (1 = a task does it: the questions are answered with yes, as he was told); `in_two_root` (the pendrive's second part, if there is one)

| Piece | Line | What it does |
|---|---|---|
| `in_today` | 13 | is it still the day for which he allowed a task to install? |
| `in_is_that_disk` | 21 | is this really the disk of his Dell, with the six Windows parts that he saw and agreed to erase? Only then could a task have started the install. (It has been done since 24 Dec 2026.) |
| `in_power` | 41 | the charger. This battery is worn out, so without the charger the PC may go off in the middle. 1 = it's in, or there's no way to know. |
| `in_yes` | 45 | ask a question with y or n. In a task nobody can answer, so there it counts as asked and answered already. |
| `in_golem` | 67 | can the Golem that runs now be put there? The newest one if it's whole, or else the one that was started. |
| `in_look` | 76 | look at the disk and say what the install would do to it. Nothing is written. |
| `in_fill` | 94 | steps 3 and 4: the files, and the line in the firmware's list. |
| `in_start` | 136 | the install itself. First every reason to refuse (a task, no power, the wrong disk), then the question, then: lists, the empty part, all files, each one compared, and only then it's called good. |
| `install` | 195 | the command: look (also with no word), start, pendrive, and copy, which brings only the files again. |

## `carapace/disk/look.c`

what part look says

*It belongs to carapace/disk/sectors.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`copy`, `get16`, `get32`, `get64` and 4 more); `golem/screen.c` (`show`, `show_hex`, `show_line`, `show_n` and 1 more); `carapace/disk/parts.c` (`part_place`, `part_read_front`, `part_ready`); `carapace/disk/sectors.c` (`check32`, `part_read`, `part_size`); `golem/files.c` (`two_find`)
- **Used by:** `carapace/disk/part.c` (`part_look`, `part_show`)

| Piece | Line | What it does |
|---|---|---|
| `part_show` | 6 | how big the pendrive is, which parts it has, and how much is free behind them. |
| `part_fact` | 40 | one such number, with its name in front. |
| `part_fact_head` | 42 | the numbers of one head of the list: is it there, where does it point, and could its list be read? |
| `part_facts` | 56 | when it can't be done: every number that was found, so that Claude can see from a report why not. |
| `part_look` | 88 | look at the pendrive and say whether a second part could be made. Nothing is written. |

## `carapace/disk/part.c`

part make: a second part on the pendrive

*It belongs to carapace/disk/sectors.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_date`, `ask`, `copy` and 10 more); `carapace/disk/sectors.c` (`check32`, `check32_on`, `part_read`, `part_settled` and 3 more); `golem/screen.c` (`page_drop`, `show`, `show_line`, `yes`); `carapace/disk/parts.c` (`part_name`, `part_read_front`, `part_ready`); `carapace/disk/look.c` (`part_look`, `part_show`); `golem/files.c` (`read_file`, `write_file`); `carapace/disk/fat.c` (`fat_make`); `carapace/health/check.c` (`ticks`)
- **Used by:** `golem/commands/run.c` (`part_command`)
- **On the pendrive:** `golem\parts-`
- **It keeps:** `part_sum`

| Piece | Line | What it does |
|---|---|---|
| `part_keep` | 6 | some blocks into a file on Golem's part, and compare the file with them. |
| `part_mark` | 20 | a checksum of all of Golem's part, to prove at the end that nothing in it changed. |
| `part_head_make` | 33 | a head for this place. |
| `part_random` | 41 | 16 bytes that nobody else has, for the new part's long number. The firmware's dice if it has some, or else the clock, the ticks and the pendrive's own number, stirred. |
| `part_stopped` | 53 | say why it stopped. It always answers 0, so a check can end with it in one line. |
| `part_same` | 57 | are Golem's part and the front still as they should be? (A bad pendrive that has less room than it says would have written the new part over its own beginning. So look before the front is touched.) |
| `part_front` | 65 | steps 4 and 5, with the list that's in "list_". |
| `part_aside` | 85 | step 2b: the list and a second head behind Golem's part, and block 1 leads to both. Then the end is free to be written. |
| `part_do` | 106 | make the second part, step by step. Copies of the old lists come first, the new part is filled before any list names it, and Golem's own part is compared after every step that writes. |
| `part_make` | 159 | the command: check, explain, ask, and then do it. Never from inside a task. |
| `part_command` | 192 | part look, part make, or how to write it. |

## `carapace/disk/parts.c`

the list of parts on the pendrive

*It belongs to carapace/disk/sectors.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`ask`, `copy`, `get16`, `get32` and 6 more); `golem/files.c` (`way_ends`, `way_is_part`, `way_last`, `way_of`); `carapace/disk/sectors.c` (`check32`, `part_read`)
- **Used by:** `carapace/disk/look.c` (`part_place`, `part_read_front`, `part_ready`); `carapace/disk/part.c` (`part_name`, `part_read_front`, `part_ready`); `carapace/disk/inside.c` (`part_name`); `carapace/disk/install.c` (`part_name`)
- **It keeps:** `kind_data`

| Piece | Line | What it does |
|---|---|---|
| `part_find` | 5 | find the pendrive. The answer is 0 when all is well, or else what isn't. |
| `part_head` | 44 | is this block a good head, for this place, with this list? |
| `part_name` | 53 | what the second part is called. The big disks and saves of the rooms live there. |
| `part_called` | 55 | does this row of the list carry that name? (The names there have two bytes for each letter.) |
| `part_place` | 69 | may the list of parts begin at this block? Only before Golem's part, or right behind it. (Not known where Golem's part is, or no room before it: then nowhere there. pt_first - PART_LIST would be a huge number, and every place would seem right.) |
| `part_read_front` | 74 | read the front of the pendrive: the first blocks, and the list of parts, wherever the head says that it lies. |
| `part_usual` | 83 | the first list is behind Golem's part at the moment. Where does it belong? Where Golem's row still stands, in the old list or in the half new one (that row is the same in both). 0 = nowhere. If there are more such places, the last one: |
| `part_lists` | 95 | read both lists, and compare them with what they should be. 0 = all is well. pt_state says what can be done. |
| `part_ready` | 156 | both. It takes the memory for them first. |

## `carapace/disk/sectors.c`

reading and writing a disk by its numbers, and the checks on it

*It goes on in carapace/disk/parts.c, carapace/disk/look.c, carapace/disk/fat.c, carapace/disk/part.c.*

A second part on the pendrive, for big disks and saves

Golem's part is only 64 MB, but the pendrive has 64 GB. This makes a second part out of the empty rest. Mantle keeps big disks and saves there: 2:\mantle\disks and 2:\mantle\saves.

```
  part look      only reads: what is on the pendrive, and could a second part be made?
  part make      makes it, after you typed yes. Not from inside a task.
```

WHY FAT32, and not something of our own: the firmware can read and write it by itself, so Golem and Mantle need no new code to use it, and every other PC can put a disk onto it. One file can have up to 4 GB; for a bigger disk something else would be needed one day.

HOW A PENDRIVE IS DIVIDED (the kind is called GPT; a block is 512 bytes):

```
  block 0              a note for old PCs: "all of this belongs to GPT"
  block 1              the head: where the list is, where the second head is, and checksums of both
  blocks 2 to 33       the list: 128 rows of 128 bytes, one for each part
  ...                  the parts
  the last 33 blocks   the same list and a second head, in case the first ones get damaged
```

Golem's image has only 66 MB, so there the second head lies at 66 MB, and not at the real end of the pendrive. Here it moves to the real end.

THE POWER MAY GO AT ANY MOMENT, and Golem has to start afterwards. So the order is:

```
  1. The first and the last 34 blocks, and the old second list, are kept as files (golem\parts-DATE-...), and read back.
  2. The new part is filled in: an empty FAT32. Nobody knows of it yet, so if it stops here, nothing has happened.
  3. The new list and the second head, at the real end. The first head doesn't know of them yet. (The old ones, at 66 MB, stay.)
  4. Now the front. If the list in blocks 2 to 33 were simply overwritten, there'd be a moment when it doesn't fit its checksum. So the new list is first written to a free place behind
     Golem's part. Then the head, ONE block, says "the list is there now". Before that block the old list counts, after it the new one, and never none.
  5. Then the list is written to its usual place, blocks 2 to 33, which nobody reads at that moment, and once more one single block, the head, says "it's here".
```

SOME TOOLS LAY THE LISTS DIFFERENTLY (the owner's own pendrive, 24 Dec; Rufus wrote it, it seems): the first list lies at 2016 to 2047, right before Golem's part, and the second head is at the real end already. So the first list may be anywhere from block 2 to right before Golem's part, and it stays at its place. And when the second head is at the end already, step 3 would write over the spare list that still counts. So before it there's step 2b: the new list AND a second head for it go to the free place behind Golem's part, and then block 1, ONE block, says "both are there now". Only then the end is written, which nobody needs at that moment. At every moment block 1 leads to two good lists that say the same; and whenever block 1 itself is written, the end is good. The note for old PCs, block 0, stays as it is. It says how big the pendrive is, and there it still says 66 MB; Linux' tools remark on that, but nobody minds. Putting it right would be the only write here that nothing can mend: there's no spare one, and if just that block got damaged by a power cut, the PC wouldn't start from the pendrive any more (tried: test/part/cuts.py). Every block is read back. If one isn't as it should be, it stops there: also then Golem still starts.

WHICH PENDRIVE? Only the one Golem was started from can be meant. The firmware says from which part it loaded Golem, and the "way" to it (golem/files.c): the USB socket, and then the part. The same way without its last step is the pendrive as a whole. It has to hang at USB, it has to be one that can be pulled out, and it has to have Golem's own part on it, with the same long numbers. A disk inside the PC has another way, so it's never even looked at.

- **In:** Golem
- **It uses:** `golem/tools.c` (`ask`, `copy`, `same_bytes`, `take`); `golem/screen.c` (`show`, `show_number`)
- **Used by:** `carapace/disk/part.c` (`check32`, `check32_on`, `part_read`, `part_settled` and 3 more); `carapace/disk/look.c` (`check32`, `part_read`, `part_size`); `carapace/disk/fat.c` (`part_settled`, `part_write`); `carapace/disk/parts.c` (`check32`, `part_read`); `carapace/disk/inside.c` (`check32`); `carapace/disk/install.c` (`part_size`); `carapace/disk/stick.c` (`part_size`)
- **It keeps:** `pt_list` (where the first list belongs: 2, or further behind, but before Golem's part); `pt_disk`, `pt_media`, `pt_last` (the pendrive as a whole: the firmware's name for it, its number, its last block); `pt_first`, `pt_end`, `pt_row` (Golem's part: its first and last block, and its row in the list); `pt_step` (the last step of the way to it (golem/files.c: way_is_part)); `pt_old`, `pt_spare` (where the second head is now, and where its list begins); `pt_new`, `pt_new_end` (the new part: its first and last block); `pt_state` (what we found: see here); `pt_front` (the first 34 blocks, as they are); `pt_box` (64 KB for reading and writing); `pt_kept` (the first 34 blocks, as they were when you were asked); `check_list`; `part_back`

| Piece | Line | What it does |
|---|---|---|
| `check32_on` | 68 | go on with a checksum when the bytes come in pieces. The list of 256 answers is worked out the first time. |
| `check32` | 85 | the checksum (CRC-32) that lists of parts carry, over n bytes in one go. |
| `part_size` | 88 | show so many blocks as MB, or as GB when it's much. |
| `part_read` | 99 | read blocks from the pendrive, in pieces that fit into our box. 0 = the pendrive said no, or it would be beyond the end. |
| `part_write` | 112 | the only place here that writes past the files. One piece of at most 64 KB, and it's read back at once. It refuses to touch Golem's part, whatever it's told. |
| `part_write_each` | 124 | the same, one block after the other: for the lists, where the order counts. |
| `part_settled` | 130 | tell the pendrive to really write what it still holds back. |

## `carapace/disk/stick.c`

install pendrive: Golem onto a pendrive of its own

*It belongs to carapace/disk/inside.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `alarm_clock`, `ask`, `copy` and 11 more); `golem/files.c` (`close`, `exists`, `next_in`, `open_in` and 7 more); `golem/screen.c` (`key`, `page_drop`, `read_line`, `show` and 2 more); `carapace/disk/inside.c` (`in_fat`, `in_lists`, `in_places`, `in_read` and 1 more); `carapace/disk/files.c` (`in_all`, `in_file`, `in_memory`, `in_part`); `carapace/disk/install.c` (`in_golem`, `in_yes`); `carapace/github/github.c` (`need_token`, `token_forget`); `carapace/github/key.c` (`token_file`, `token_locked`); `carapace/disk/sectors.c` (`part_size`); and 7 other scripts
- **Used by:** `carapace/disk/files.c` (`stick_goes`); `carapace/disk/install.c` (`stick_start`)
- **On the pendrive:** `EFI\BOOT`, `EFI\BOOT\BOOTX64.EFI`, `golem\mainframe`, `token.txt`, `update\`
- **It keeps:** `stick_at`, `sticks` (the firmware's names for the pendrives that are there)

| Piece | Line | What it does |
|---|---|---|
| `stick_word` | 25 | one of the words that a device has about itself (its maker, its name), number "which", behind "to". |
| `stick_name` | 38 | what a pendrive calls itself: the device at whose socket this disk hangs is asked. |
| `stick_look` | 53 | which pendrives are there? Only whole ones at a USB socket, with something in them, and never the one that Golem runs from or that your files are on. |
| `stick_holds` | 72 | show the first names that lie on it, so you can see whether it's the right one. |
| `stick_take` | 91 | this pendrive is the one: put it where the pieces of the install look for their disk (carapace/disk/inside.c). 0 = fine, or else what isn't. |
| `stick_goes` | 109 | does this file or folder belong onto such a pendrive? ("in_stick" makes in_skip ask it, carapace/disk/files.c.) The programs before these ones stay behind: they may be so old that they know nothing of two places, and would write on the pendrive. |
| `stick_put` | 117 | write a small file there, and compare it. 1 = it's there. |
| `stick_fill` | 130 | steps 3 and 4. "key_": the locked token, key_long bytes (0 = none). "air_": the Wi-Fi networks too? "ear_": the headphones' keys? |
| `stick_start` | 160 | the command: choose, ask, erase, fill. |
