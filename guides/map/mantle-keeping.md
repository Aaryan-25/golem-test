# The map: `mantle/keeping/`

True for: Golem 77, Lantern 64, Needle 48, Eye 29, Spider 22, Mantle 30

Made by `builder/guides.py` out of the code. Don't change it here.
10 scripts, 117 pieces.

## `mantle/keeping/fresh.c`

nothing stays behind inside the processor

The wall (mantle/walls/memory.c) keeps a room out of all memory that isn't its own. But a processor keeps copies of what it used last, to be quick, and it guesses what comes next, and starts on it before it knows. A clever program can measure such leftovers with a very exact clock, and work out something about whoever ran before. That was found in 2018 (Spectre, Meltdown), and more of it each year since.

WHAT THE DELL'S PROCESSOR HAS OF THAT (Celeron N3350, "Goldmont", family 6, number 5c), from Intel's own list and Linux's:

```
  not:  L1TF, MDS, "MMIO stale data", TAA, SRBDS, "swapgs", and the page trick that stops the whole PC (iTLB multihit)
  yes:  RFDS (2024): numbers that lay in its boxes can be guessed at. Cure: a newer little program inside the processor ("microcode", it comes with the PC's BIOS), and the order verw before each way into a room
  yes:  Spectre: one program can teach it wrong guesses, so that another one stumbles. Cure: forget all guesses between two rooms (IBPB), and don't use what a room taught it about where to return to
  yes:  Meltdown: a program reads the memory of its own system. Only of its own: the wall isn't affected. So a room can only hurt itself with it
```

WHAT'S DONE HERE

```
  when a room begins, goes on, stands still or ends:  forget the guesses (if this processor can), and empty all fast stores into the memory. So the next one can't even find out how much was used
  each time Golem lets the room go on:                verw (mantle/chips/orders.c). Golem's numbers are gone from the scratch places. (Without the newer microcode the order does nothing, and does no harm.)
  each time the room stops:                           the list of "where do I return to" is filled anew
```

The token isn't in memory at all while a room runs (golem/open/program.c). So even if somebody finds a new trick of this kind, it isn't there to be found. That's the best protection.

WHAT THIS CAN'T DO: prove that nothing is left. How warm the chip is, which rows of the memory chips are open, what future researchers find: nobody can rule that out.

- **In:** Mantle, Danger
- **It uses:** `golem/screen.c` (`show`, `show_hex`); `mantle/chips/look.c` (`inside`); `mantle/chips/orders.c` (`order`); `mantle/keeping/notebook.c` (`what_says`)
- **Used by:** `mantle/trials/measure.c` (`fresh_edge`, `fresh_show`); `mantle/making/run.c` (`fresh_edge`); `mantle/walls/proof.c` (`fresh_show`)
- **It keeps:** `fresh_can`; `fresh_off` (1 = do nothing of all this. Only for measuring what it costs (mantle/trials/measure.c))

| Piece | Line | What it does |
|---|---|---|
| `fresh_look` | 29 | which ways does this processor have to forget what another room left in it? The answer lies in fresh_can. |
| `fresh_edge` | 40 | here one ends and another begins: a room, or Golem. |
| `fresh_show` | 49 | say in words what this processor has. |

## `mantle/keeping/heard.c`

rooms in Eye: what they do, and whom they talk to

A room can't be heard as a program can: it doesn't use Golem's scripts, and doesn't know that Golem is there. But whatever it wants from outside goes through Mantle. So Mantle writes it down for it, in the same record as everything else (golem/ears.c):

```
  mantle  began, stopped, saved ...   room\\NAME
  room NAME  called, gave to, got from, looked up, was refused   PLACE/PORT
```

Never what was in it. The long list with every connection is still mantle\\net (mantle/web/log.c).

Mantle's own trials make hundreds of rooms in a minute. Those stay out, or they'd push out everything else (heard_trial).

A ROOM THAT DOESN'T WANT TO BE SEEN has four tricks. What stands against each:

```
  it never hangs up         a line when it calls, and then every minute what went there and back since (door_tells, talk_tells)
  it hides words in names   "looked up" counts for the main name: "what-i-stole.evil.com" is one more letter count at evil.com
  it makes noise            after HEARD_MOST lines there's a warning, once: "found noisy". From then on small things are put
                            together as "many more", with their sizes added up. What is as big as HEARD_BIG still gets its own
                            line, up to HEARD_LAST lines
  it restarts all the time  "restarted", each time (bios_again, mantle/bios/bios.c)
```

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`add`, `add_number`, `copy`, `get64` and 4 more); `golem/ears.c` (`ear`, `ear_as`, `ear_text`); `mantle/walls/may.c` (`may_name`)
- **Used by:** `mantle/bios/bios.c` (`heard_room`); `mantle/drives/given.c` (`heard_room`); `mantle/keeping/load.c` (`heard_room`); `mantle/keeping/saves.c` (`heard_room`); `mantle/keeping/swap.c` (`heard_room`); `mantle/making/run.c` (`heard_room`); `mantle/web/lines.c` (`heard_place`); `mantle/web/log.c` (`heard_noise`); `mantle/web/loose.c` (`heard_place`); and 1 other scripts
- **It keeps:** `trying_what` (the command that Mantle was opened with (mantle/begin.c)); `heard_lines`; `heard_noisy`

| Piece | Line | What it does |
|---|---|---|
| `heard_trial` | 22 | is this only one of Mantle's own trials? |
| `heard_name` | 33 | the room's name. One without settings is called after its command. A name can come out of a save, and then it may have any letters in it: what would spoil the record becomes a ?, and a space a -. |
| `heard_room` | 40 | Mantle did this with the room. |
| `heard_noise` | 47 | this room makes so many lines that something else could hide between them. Said once, as long as Mantle is open. |
| `heard_place` | 50 | the room did this with a place on the internet. Its name comes from the room, so it's cleaned the same way. Only what becomes a new line counts for the limit: something said again is only counted one higher (ear, golem/ears.c). |
| `heard_second` | 65 | is this piece of a name (n letters) only a kind of place, as the co in evil.co.in? Then the main name is one piece longer. |
| `heard_question` | 75 | the room asks for the address of this name, and the question goes out. Whoever owns the main name gets to read the whole question, so data can leave that way without any connection. |

## `mantle/keeping/last.c`

the last moment of a room: written by itself whenever Lantern comes over it

*It goes on in mantle/keeping/swap.c and mantle/keeping/source.c.*

A room is a save: its disk, what it may do, and its last moment belong together. When Lantern comes over a room, the room stands still, and its last moment is written down. Later, also after the PC was switched off, GO ON brings it back exactly there.

WHY NOT AS F5 DOES IT (mantle/keeping/saves.c)? That writes all of the room each time, and Windows XP has hundreds of MB: far too slow for every look at Lantern. So here only those pages are written that are different from the last time. How is that known? For each page that is on the pendrive, there's a fingerprint in memory (8 bytes). Looking through 512 MB for changes that way takes less than a second.

THE FILES, both in mantle\saves:

```
  NAME.pages1 or NAME.pages2   the pages, one after the other, 4096 bytes each. A place in it is called a slot
  NAME.last                    the list: a page about it, the room's note (mantle/keeping/note.c), and 16 bytes for each slot: which page lies there (its number + 1, 0 = nobody), and its fingerprint. Then a fingerprint of the whole list
```

THE OLD MOMENT ONLY GOES WHEN THE NEW ONE IS WHOLE. A page that changed never goes over its old slot, but into another one. The list on the pendrive still speaks of the old slots, so until the new list is there, the old moment is whole. The steps:

```
  1. the changed pages go into free slots, and are read back     2. the new list is written beside the old one, and read back
  3. the old list goes, and the new one gets its name            4. now the old slots are free
```

Wherever the power goes, one of the two is whole (between the two halves of step 3 it's NAME.last.new: last_mend). A key stops it: then Lantern comes at once. What was written already isn't lost: the next time it goes on from there.

IN MEMORY, for the room that is there ("the table"; where it is stands in the room's note at NOTE_KEEP):

```
  a page of numbers (the enum below)  |  one bit for each page of its disk: written since the last moment?  |  16 bytes for each slot: its page's number, with two signs, and the fingerprint  |  a list to find a page's slot quickly
```

The two signs: SLOT_NOW = this is how the page is now; SLOT_LISTED = the list on the pendrive speaks of this slot, so nobody may write there. Finding: the page's number, stirred, says where in the last list its slot stands; is somebody else there, it stands a place further on.

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`ask`, `copy`, `fill`, `get32` and 3 more); `mantle/drives/disk.c` (`disk_`, `disk_marks`, `disk_pages`); `mantle/drives/big.c` (`big_moves`); `mantle/keeping/note.c` (`empty_page_`)
- **Used by:** `mantle/keeping/swap.c` (`keep_`, `keep_at`, `keep_bits`, `keep_end` and 10 more); `mantle/keeping/source.c` (`keep_make`, `keep_order`, `keep_put`, `keep_slot` and 2 more); `mantle/drives/disk.c` (`keep_touch`); `mantle/keeping/note.c` (`keep_end`)
- **It keeps:** `slots_file`, `slots_first`, `slots_many`, `slots_box`, `keep_wrote` ((keep_wrote: so many bytes this time))

| Piece | Line | What it does |
|---|---|---|
| `slot_now` | 35 | the sign "this is how it is now". |
| `slot_listed` | 36 | the sign "the list on the pendrive needs it". |
| `slot_number` | 37 | only the number, without signs. |
| `keep_at` | 39 | where the table is. 0 = there's none: this room has no last moment yet, or nobody knows what it's like. |
| `keep_` | 41 | one of its numbers. |
| `keep_put` | 42 | write one. |
| `keep_bits` | 44 | how many pages the bits for the disk take. |
| `keep_slot` | 46 | where slot number i stands in the table. |
| `keep_row` | 47 | where place i of the list for finding is. |
| `keep_end` | 49 | give the table back. (It says something about the room, so it's wiped.) |
| `keep_first` | 55 | where the search for this page begins. |
| `keep_find` | 57 | which slot belongs to this page? The answer is the slot + 1; 0 = none. |
| `keep_hang` | 68 | from now on this page is found in slot s. |
| `keep_order` | 78 | make the list for finding anew, and count the free slots. |
| `keep_make` | 87 | a table with room for so many slots. If there's a smaller one already, all of it moves over. 0 = no memory. |
| `keep_touch` | 101 | the room wrote on these pages of its disk: they must be looked at next time. |
| `keep_touched` | 108 | was this page written since the last moment? (Without a table: yes, all.) |
| `slots_go` | 114 | write what was collected. 0 = the pendrive didn't take it. |
| `slot_free` | 121 | a slot for a page. Mostly a new one at the end, because writing in one piece is quicker. Only when a third of the file is free places, those are used again. 0 = there's none; else the slot + 1. |
| `keep_page` | 136 | this page of the room looks like this now. Is it on the pendrive already? If not, it gets a slot, and is written. zeros: 1 = also a page of zeros counts (on the disk it can mean "this was wiped"). 0 = it didn't work. |

## `mantle/keeping/load.c`

saves: bringing a room back

*It belongs to mantle/keeping/note.c, which says what all of it is about.*

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`add`, `copy`, `fill`, `get64` and 4 more); `mantle/drives/disk.c` (`disk_`, `disk_put`, `disk_same`, `drive_` and 4 more); `mantle/keeping/source.c` (`source_close`, `source_end`, `source_keeps`, `source_line` and 3 more); `mantle/keeping/note.c` (`note_mark`, `note_new`, `note_open`, `note_wipe` and 2 more); `mantle/walls/may.c` (`may_both`, `may_by_word`, `may_fits`, `may_put`); `mantle/walls/memory.c` (`memory_take`, `memory_wipe`, `ram`, `room_most`); `mantle/chips/extra.c` (`extra`, `extra_take`); `mantle/drives/was.c` (`was_back`, `was_from`); `mantle/keeping/pipe.c` (`big_clean`, `save_path`); and 6 other scripts
- **Used by:** `mantle/view/typing.c` (`load_last`, `load_room`); `mantle/bios/bios.c` (`load_room`); `mantle/making/go.c` (`load_last`); `mantle/making/linux.c` (`load_room`); `mantle/start.c` (`load_room`); `mantle/walls/broken.c` (`load_room`); `mantle/walls/proof.c` (`load_room`); `mantle/walls/wishes.c` (`load_from`)

| Piece | Line | What it does |
|---|---|---|
| `line_fits` | 14 | may a line of the saved wall lead to this place? It must lie in the room's memory, its extra memory or its disk, and nowhere else. |
| `load_from` | 23 | the same from any file. No path (0): from the bytes at pipe_memory (mantle/walls/tricks.c gives it damaged ones that way). |
| `load_room` | 105 | load the save that is called save_name. |
| `load_last` | 107 | the last moment of the room with this name. |

## `mantle/keeping/note.c`

saves: what of a room is written down

*It goes on in mantle/keeping/pipe.c, mantle/keeping/saves.c, mantle/keeping/load.c.*

The room's note: a room that stands still, and saves

Everything about a room besides its memory fits on one page: the note. While the room stands still, note and memory are all there is of it. So it can wait while you're in Lantern, and so a save is simple: the note and the memory, in a file. Loading is the same backwards. Nothing in the room notices: for it, no time passed.

```
  THE NOTE   0 "GOLEMROOM-2"   16 where the memory is   24 its size   32 what runs in it (1 = Linux, 2 = whatever is on its disk)   64 the parts (mantle/chips/parts.c)   512 lines of the processor's notebook   40 where the extra memory is (mantle/chips/extra.c)   1024 the chips (mantle/chips/chips.c)   1536 the three drives (mantle/drives/disk.c)   2016 the date of the save   2048 the boxes (mantle/making/room.c)
  THE FILE   mantle\saves\DATE.room: the note, then each page of memory that isn't empty (its number, then the page), each piece of the disk that was changed (the same, with 10000000000 hex added), the parts' extra memory (with 20000000000), then a fingerprint of everything
```

- **In:** Mantle, Danger
- **It uses:** `mantle/keeping/notebook.c` (`cr4_not_yours`, `cr4_ours`, `note_`, `noted` and 3 more); `golem/tools.c` (`ask`, `copy`, `fill`, `get64` and 2 more); `mantle/chips/extra.c` (`extra_wipe`); `mantle/chips/look.c` (`inside`); `mantle/drives/disk.c` (`disk_wipe`); `mantle/drives/shared.c` (`shared_put`); `mantle/keeping/last.c` (`keep_end`); `mantle/walls/memory.c` (`ram_look`)
- **Used by:** `mantle/keeping/load.c` (`note_mark`, `note_new`, `note_open`, `note_wipe` and 2 more); `mantle/keeping/saves.c` (`empty_page_`, `note_mark`, `of_disk`, `of_extra`); `mantle/making/run.c` (`book_to_note`, `note_new`, `note_to_book`, `note_wipe`); `mantle/drives/back.c` (`note_new`, `note_open`, `note_wipe`); `mantle/walls/wishes.c` (`all_marks`, `of_disk`, `of_extra`); `mantle/drives/big.c` (`marks_first`, `marks_on`); `mantle/drives/sweep.c` (`marks_first`, `marks_on`); `mantle/keeping/pipe.c` (`marks_first`, `marks_on`); `mantle/keeping/swap.c` (`of_disk`, `of_extra`); and 15 other scripts
- **It keeps:** `book_lines`

| Piece | Line | What it does |
|---|---|---|
| `note_mark` | 14 | the mark at the beginning of a room's note, so that nothing else is taken for one. |
| `note_open` | 16 | go on with this note. |
| `note_new` | 18 | a new one. Everything that a room is, except its memory, hangs on this page. |
| `note_wipe` | 27 | wipe it and give it back. |
| `book_to_note` | 42 | copy the lines of the notebook that a save needs into the room's note. |
| `book_careful` | 52 | a save is only a file, and somebody could have written one by hand. Most wrong lines the processor refuses itself: then the room doesn't start, and that's all. But some it would take, and they would hurt Golem: |
| `note_to_book` | 64 | give the processor the room's state from the note. |
| `note_find` | 70 | is a room waiting? "p" is where its note is. |
| `marks_first` | 83 | the number every such fingerprint begins with. |
| `marks_on` | 85 | go on with a fingerprint. |
| `all_marks` | 87 | the fingerprint of n bytes. |
| `empty_page_` | 89 | is this page all zeros? Then it isn't written into a save. |
| `of_disk` | 93 | the numbers of a save's pieces begin here for its disk. |
| `of_extra` | 98 | the numbers of a save's pieces begin here for the pretend parts. |

## `mantle/keeping/notebook.c`

the notebook where the processor reads how the room is

The processor keeps a notebook for each room (it's called a VMCS): one page, which only it can read. Every line has a number, from its handbook. It has four parts:

```
  THE ROOM     how the processor's boxes are inside the room, written back each time the room stops
  GOLEM        how they must be when it comes back to us
  THE SWITCHES when the room must be stopped, and what it may do by itself
  THE REASON   why it stopped, and more about that
```

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`copy`, `fill`, `get16`, `get32` and 4 more); `mantle/chips/look.c` (`exact`, `inside`, `may`); `mantle/chips/extra.c` (`extra`); `mantle/chips/orders.c` (`order`); `mantle/walls/memory.c` (`page_new`)
- **Used by:** `mantle/making/run.c` (`engine_start`, `engine_stop`, `note_`, `noted` and 5 more); `mantle/chips/numbers.c` (`cr4_not_yours`, `cr4_ours`, `note_`, `noted` and 4 more); `mantle/keeping/note.c` (`cr4_not_yours`, `cr4_ours`, `note_`, `noted` and 3 more); `mantle/making/uefi.c` (`note_`, `noted`, `wall_forget`, `write_part` and 1 more); `mantle/bios/bios.c` (`note_`, `noted`, `write_part`, `write_room`); `mantle/making/room.c` (`note_`, `noted`, `outside_over`, `what_says`); `mantle/chips/parts.c` (`noted`, `own`, `what_says`); `mantle/view/show.c` (`noted`, `wall_forget`, `wall_notes`); `mantle/bios/keys.c` (`note_`, `noted`); and 23 other scripts
- **It keeps:** `has_kinds`; `notebook`, `engine` (the two pages the processor works with); `lists_were`; `my_list`, `my_task`; `cr0_was`, `cr4_was`, `engine_on`; `task_line`; `my_big`, `golems_big`, `kinds_big`, `kinds_was`; `free_numbers`; `timer_step`, `can_rest`; `cr4_in` (the third row of main switches while the engine is on); `ran` (the room ran before with this notebook. The first time has an order of its own); `has_timer`

| Piece | Line | What it does |
|---|---|---|
| `note_` | 11 | write one line into the processor's notebook about the room (the VMCS). |
| `noted` | 13 | read one. |
| `own` | 23 | the page of the chip inside the processor that belongs to this room. |
| `own_put` | 25 | write one of our own numbers about the room. |
| `cr4_ours` | 30 | switches of the third row that are on whatever the room says; it reads what it wrote itself. The room maker's own (8192), and "tell me when a part of the PC is broken" (64): if the processor finds a broken part while that one is off, the whole PC stops dead. |
| `switches` | 35 | a row of switches. "want" are the ones we want; the processor says which must be on anyway, and which can't be. |
| `what_says` | 54 | ask the processor what it told us about itself before the room began. |
| `engine_start` | 58 | switch the room maker on. 0 = it refused. |
| `engine_stop` | 83 | switch it off, and put everything back as the firmware had it. |
| `write_golem` | 96 | how everything must be when the processor comes back to us: exactly as it is now. |
| `write_part` | 114 | one of the room's memory parts: which one (0 es, 1 cs, 2 ss, 3 ds, 4 fs, 5 gs, 6 ldt, 7 task), where it begins, how long, of which kind. |
| `cr4_not_yours` | 125 | that number. (Not an enum: GitHub's compiler cuts those off at 32 bits.) |
| `write_room` | 127 | a room as simple as can be: all of its memory in one piece, 32 bits, starting at the place "from". |
| `outside_one_step` | 149 | wake me after the room's next step. 0 = this processor can't. |
| `outside_over` | 151 | the pages that were lent for a moment are taken away again. What the room wrote onto them is thrown away. |
| `free_number` | 161 | this number the room may read and change by itself. Only ones that are the room's own while it runs, and where the processor itself refuses nonsense. |
| `wall_notes` | 176 | can the processor write into each line of the wall "the room wrote on this page" (bit 200 hex)? Then nobody has to compare everything to find out what changed (mantle/view/card.c). |
| `wall_word` | 178 | how the processor should use our wall: where it is, how many floors it has. |
| `wall_big` | 181 | does the processor know lines for 2 MB in the wall? |
| `write_switches` | 183 | what stops the room, and what it may do alone. Each processor says itself which switches it has. |
| `wall_forget` | 217 | the wall was changed: the processor shall forget what it remembers about it. |
| `trees_forget` | 225 | the wall was changed: the processor must forget what it remembered about it. |

## `mantle/keeping/pipe.c`

saves: a pipe onto the pendrive, and sweeping up

*It belongs to mantle/keeping/note.c, which says what all of it is about.*

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`add`, `alarm_clock`, `ask`, `copy` and 8 more); `golem/files.c` (`close`, `delete`, `exists`, `get_info` and 3 more); `mantle/drives/disk.c` (`ends_with`, `folder_both`, `path_both`, `path_put`); `mantle/keeping/note.c` (`marks_first`, `marks_on`); `golem/ears.c` (`ear_file`); `mantle/drives/sweep.c` (`big_sweep`)
- **Used by:** `mantle/drives/was.c` (`pipe_close`, `pipe_done`, `pipe_get`, `pipe_put` and 4 more); `mantle/drives/back.c` (`pipe_close`, `pipe_done`, `pipe_get`, `pipe_put` and 3 more); `mantle/keeping/saves.c` (`pipe_done`, `pipe_empty`, `pipe_put`, `pipe_write` and 2 more); `mantle/keeping/source.c` (`pipe_close`, `pipe_get`, `pipe_read`, `pipe_whole`); `mantle/keeping/swap.c` (`pipe_done`, `pipe_put`, `pipe_whole`, `pipe_write`); `mantle/keeping/load.c` (`big_clean`, `save_path`); `mantle/bios/bios.c` (`save_path`); `mantle/making/linux.c` (`save_path`); `mantle/making/run.c` (`big_clean`); and 4 other scripts
- **It keeps:** `pipe_file`, `pipe_bad`, `pipe_have`, `pipe_at`, `pipe_mark`, `pipe_all`, `pipe_box`, `pipe_name`; `save_path_`; `pipe_memory`, `pipe_long` ((for attacks: a save that never was on the pendrive)); `pipe_over` (1 = there may be an old one of that name: it goes when the new one is right)

| Piece | Line | What it does |
|---|---|---|
| `save_path` | 12 | the whole name of a save, wherever it lies. |
| `pipe_empty` | 14 | write what's in the box onto the pendrive. |
| `pipe_put` | 22 | write into the save, in big bites. |
| `pipe_read` | 34 | open a file for reading. No path (0): read what lies at pipe_memory instead. |
| `pipe_get` | 50 | read from it. |
| `pipe_close` | 70 | close it. |
| `pipe_whole` | 72 | read a file to its end. Is the fingerprint, its last 8 bytes, right? pipe_all is its size then. |
| `pipe_write` | 88 | begin a new file, as PATH.new. |
| `pipe_done` | 99 | put the fingerprint at the end, and give the file its real name only then. A save that was cut off is never taken for a good one. |
| `saves_sweep` | 113 | a save that was cut off (the power went) has left a file NAME.room.new. Nobody can use it, but it takes room. |
| `big_clean` | 125 | a wrong bit in the room's big boxes would stop the whole PC when they go in. So before they do, everything that must be 0 there is made 0. |

## `mantle/keeping/saves.c`

saves: making one, the list, another name, a copy

*It belongs to mantle/keeping/note.c, which says what all of it is about.*

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`add`, `add_number`, `ask`, `copy` and 9 more); `mantle/drives/disk.c` (`disk_`, `disk_pages`, `drive_`, `drive_is_changed` and 6 more); `golem/files.c` (`close`, `delete`, `exists`, `get_info` and 4 more); `mantle/keeping/pipe.c` (`pipe_done`, `pipe_empty`, `pipe_put`, `pipe_write` and 2 more); `mantle/keeping/note.c` (`empty_page_`, `note_mark`, `of_disk`, `of_extra`); `golem/screen.c` (`show`, `show_line`, `show_number`); `mantle/keeping/swap.c` (`last_head`, `last_mend`, `note_clean`); `mantle/walls/may.c` (`may_name`, `may_throw`); `mantle/walls/rights.c` (`may_list`, `may_row`); and 5 other scripts
- **Used by:** `mantle/start.c` (`save_room`, `save_words`, `saves_show`); `mantle/view/typing.c` (`newest_save`, `save_pick`, `save_room`); `mantle/drives/was.c` (`drive_piece`, `saves_count`); `mantle/making/danger.c` (`save_words`, `saves_show`); `mantle/bios/bios.c` (`save_room`); `mantle/drives/back.c` (`drive_piece`); `mantle/keeping/load.c` (`drive_piece`); `mantle/keeping/swap.c` (`drive_piece`); `mantle/making/linux.c` (`save_room`); and 3 other scripts
- **On the pendrive:** `mantle\saves`
- **It keeps:** `save_name`, `save_size`; `saves_list`, `saves_there`, `save_is`, `save_date`, `save_kind`, `save_bytes`

| Piece | Line | What it does |
|---|---|---|
| `drive_piece` | 5 | how many bytes piece number i of a disk has: 4096, but the last one may have less. |
| `save_piece` | 14 | one page with its number. |
| `save_first` | 17 | how the names of this room's saves begin. A room without settings has no name, and its saves are only called by the date. |
| `save_room` | 24 | write the room, which stands still, into a file with the date as its name. 1 = it's there. |
| `save_kind_words` | 60 | say in words what kind of room this save is. "n": its first page. 0 = it isn't a save. |
| `save_open` | 78 | look at the save in this file |
| `saves_count` | 97 | make a list of all saves, on both parts. |
| `save_look` | 112 | open number i, and read what it's about. |
| `save_mine` | 115 | does this save belong to the room that is there? Its name says so. An older one only has the date as its name: then it's this room's if it started from the same disk. |
| `newest_save` | 126 | the one with the latest date, of the room that is there (without one: of all). Its name goes into save_name. 0 = there is none. |
| `save_called` | 141 | turn what you typed into the name of a save's file, in "to". 0 = a save can't be called that. |
| `save_pick` | 152 | this is the save that load_room shall load. |
| `save_throw` | 160 | delete one. |
| `save_rename` | 162 | give a save another name. 0 = there's no such save, or one with the new name already. |
| `save_copy` | 168 | copy one under another name. |
| `saves_show` | 193 | show them all. |
| `save_words` | 215 | "copy A B", "rename A B", "throw A". (load goes through mantle/view/typing.c, because a room comes up.) |

## `mantle/keeping/source.c`

reading a save, or a last moment, page by page

*It belongs to mantle/keeping/last.c and mantle/keeping/note.c.*

A room can be brought back from two kinds of files: a save that F5 made (one file, mantle/keeping/saves.c), or its last moment (a list and a file with pages, mantle/keeping/last.c). For the one who puts the room together again (mantle/keeping/load.c) both look the same here: first the room's note, then so many lines, each a page's number and the page.

It's read twice. The first time only to look: do all pages belong where they say, and what may the room do? The pages of a last moment aren't fetched for that, except the one with the room's rights: it can be hundreds of MB. Whether they are right is seen the second time, each one by its fingerprint. EVERY NUMBER HERE IS A LIE UNTIL IT'S CHECKED: somebody could have written these files by hand.

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`add`, `copy`, `get64`, `give` and 4 more); `mantle/keeping/last.c` (`keep_make`, `keep_order`, `keep_put`, `keep_slot` and 2 more); `mantle/keeping/pipe.c` (`pipe_close`, `pipe_get`, `pipe_read`, `pipe_whole`); `golem/files.c` (`close`, `open`); `mantle/keeping/swap.c` (`last_file`, `last_there`); `mantle/drives/big.c` (`big_moves`); `mantle/drives/disk.c` (`disk_marks`); `mantle/keeping/note.c` (`of_extra`)
- **Used by:** `mantle/keeping/load.c` (`source_close`, `source_end`, `source_keeps`, `source_line` and 3 more)
- **It keeps:** `source_lines` (so many lines behind the note); `source_last` (1 = it's a last moment); `source_way` (the file with its pages: 1 or 2); `source_list`, `source_used`, `source_at` (its list, how many slots, and the next one); `source_file`, `source_first`, `source_many`, `source_box` (the file with the pages, and which slots lie in the box); `source_note` (the room's note out of the list); `source_name`

| Piece | Line | What it does |
|---|---|---|
| `source_end` | 21 | give everything back. |
| `source_read` | 28 | read the list of a last moment into memory. "name": the room's. 0 = there's none, or it isn't whole. |
| `source_whole` | 48 | is it whole? path: a save's file; 0 = the bytes at pipe_memory. (A last moment was looked at by source_read already.) |
| `source_open` | 56 | begin at the beginning, and get the room's note. |
| `source_line` | 65 | the next line: 8 bytes with the page's number, then the page. look: 1 = only the numbers matter (and the page with the rights). |
| `source_close` | 81 | done with this time through. (What is kept of a last moment goes in source_end.) |
| `source_keeps` | 84 | the room is there again, out of its last moment: so the table of what lies on the pendrive is known too, and the next time only what changed has to be written. |

## `mantle/keeping/swap.c`

the last moment of a room: its files, and exchanging the old one for the new one

*It belongs to mantle/keeping/last.c, which says what all of it is about.*

- **In:** Mantle, Danger
- **It uses:** `mantle/keeping/last.c` (`keep_`, `keep_at`, `keep_bits`, `keep_end` and 10 more); `golem/tools.c` (`add`, `add_date`, `add_number`, `alarm_clock` and 9 more); `golem/files.c` (`close`, `delete`, `exists`, `make_folder` and 3 more); `mantle/drives/disk.c` (`disk_`, `disk_marks`, `disk_pages`, `drive_is_changed` and 2 more); `golem/screen.c` (`color`, `cursor`, `key_now`, `show_n`); `mantle/keeping/pipe.c` (`pipe_done`, `pipe_put`, `pipe_whole`, `pipe_write`); `mantle/view/screen.c` (`esc_ms`, `hurry_heard`, `hurry_on`); `mantle/keeping/note.c` (`of_disk`, `of_extra`); `mantle/walls/may.c` (`may_name`, `may_throw`); and 8 other scripts
- **Used by:** `mantle/making/go.c` (`keep_room`, `last_delete`, `last_head`, `last_mend` and 1 more); `mantle/keeping/saves.c` (`last_head`, `last_mend`, `note_clean`); `mantle/keeping/source.c` (`last_file`, `last_there`); `mantle/view/typing.c` (`keep_room`, `last_delete`); `mantle/drives/back.c` (`last_delete`); `mantle/drives/was.c` (`last_head`)
- **On the pendrive:** `mantle\saves`
- **It keeps:** `last_name_`; `keep_said`

| Piece | Line | What it does |
|---|---|---|
| `last_file` | 9 | the path of one of the files of this room: which: 0 = the list, 1 or 2 = the pages. |
| `last_mend` | 17 | the power went exactly between "the old list goes" and "the new one gets its name": then only NAME.last.new is there, and it's whole. Give it its name. |
| `last_there` | 24 | has this room a last moment on the pendrive? |
| `last_delete` | 26 | take the last moment of this room away. First the list: without it the pages mean nothing. |
| `last_head` | 34 | read the first page of the list (and behind it the room's note, if there's room for two pages). 0 = there's no such list. |
| `note_clean` | 40 | a copy of the room's note for the pendrive: where things were in memory doesn't belong there. |
| `keep_says` | 55 | write it, at most four times a second. |
| `keep_stops` | 65 | did you press a key? Then saving waits for the next time. (The keys of a task don't count.) (Pulled out while it's being written: it goes on to the end, and no key stops it any more.) |
| `keep_all` | 73 | all pages of the room, one after the other: its memory, its pretend parts, its disk. 1 = done, 2 = a key stopped it, 0 = it didn't work. |
| `keep_right` | 94 | read back every page that the new list needs, and that nobody has read back yet: is it right? |
| `keep_list` | 109 | write the new list, and let it take the place of the old one. |
| `keep_room` | 126 | write down the last moment of the room, which stands still. 1 = it's whole on the pendrive, 2 = a key stopped it, 0 = it didn't work, and the moment before is still there. |
