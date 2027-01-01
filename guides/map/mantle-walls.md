# The map: `mantle/walls/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 32

Made by `builder/guides.py` out of the code. Don't change it here.
8 scripts, 104 pieces.

## `mantle/walls/attack.c`

attacking the walls: did anything get through?

*It belongs to mantle/walls/tricks.c, which says what all of it is about.*

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`alarm_clock`, `ask`, `fill`, `get64` and 2 more); `golem/screen.c` (`show`, `show_hex`, `show_line`, `show_number`); `mantle/making/run.c` (`room_end`, `room_pause`, `room_run`, `room_wake`); `mantle/walls/wishes.c` (`attack_bios_make`, `attack_disks`, `attack_save_make`, `attack_save_ready`); `mantle/chips/chips.c` (`chip`, `ticks`, `watch_start`); `mantle/chips/look.c` (`bad`, `good`, `inside`); `mantle/walls/tricks.c` (`attack_make`, `roll`); `golem/files.c` (`delete`); `mantle/chips/extra.c` (`extra`); and 7 other scripts
- **Used by:** `mantle/making/danger.c` (`attack`); `mantle/start.c` (`attack`); `mantle/trials/parts.c` (`golem_now`); `mantle/trials/tries.c` (`golem_now`); `mantle/walls/proof.c` (`attack`)
- **On the pendrive:** `mantle\disks\attack.img`
- **It keeps:** `wall_seen`, `wall_hole` (how many pages it leads to; and the first one that's wrong); `whys` (how often a room stopped at the end for which reason)

| Piece | Line | What it does |
|---|---|---|
| `wall_ours` | 10 | do these n bytes lie in the memory that this room was given? |
| `wall_right` | 19 | go through the whole wall, page by page: does it let the room into anything that isn't its own? It also counts what it saw. |
| `golem_now` | 49 | a fingerprint of everything of Golem's that a room could spoil in the processor: its switches, its lists, its own numbers. |
| `attack_reach` | 62 | a loaded room only runs a tiny program. So Mantle is asked here what it would answer if the room reached for the places where parts are. |
| `attack` | 81 | so many rooms, from this seed on. kind: 0 = programs for the processor, 1 = for the BIOS, 2 = damaged saves. 1 = Golem didn't notice any of them. |

## `mantle/walls/broken.c`

proving that the safety holds: broken settings, disks and saves

*It goes on in mantle/walls/proof.c.*

The list "Before the first virus" (notes/MANTLE.md), all of it with one command: mantle attack all

Each line of that list gets its tests, and at the end stands the list with OK or NO for each. About four minutes on the Dell; no keys needed, so it works in a task. All of it is harmless: no virus is anywhere near. OK means: these tests found nothing. It doesn't mean that there is nothing. And the virus room stays locked whatever comes out here (mantle/walls/may.c).

Most tests are in scripts of their own (tries.c, attack.c, seek.c, lie.c). Here are the ones that were missing: settings files full of rubbish, a big disk piece by piece, a broken part of the PC, and whether throwing away really wipes.

- **In:** Mantle
- **It uses:** `golem/tools.c` (`alarm_clock`, `copy`, `get64`, `give` and 6 more); `mantle/walls/rights.c` (`may_default`, `may_file`, `may_good_name`, `may_lines` and 2 more); `golem/files.c` (`delete`, `make_folder`, `read_file`, `write_file`); `mantle/drives/disk.c` (`disk_put`, `drive_big`, `drive_in`, `drive_out`); `mantle/making/run.c` (`room_end`, `room_make`, `room_pause`, `room_wake`); `golem/screen.c` (`show`, `show_line`, `show_number`); `mantle/chips/look.c` (`bad`, `good`, `inside`); `mantle/walls/may.c` (`may_both`, `may_fits`); `mantle/walls/tricks.c` (`roll`, `strange`); and 8 other scripts
- **Used by:** `mantle/walls/proof.c` (`attack_big`, `attack_broken`, `attack_settings`); `mantle/start.c` (`attack_big`, `attack_settings`)
- **On the pendrive:** `mantle\disks`, `mantle\disks\attack.img`

| Piece | Line | What it does |
|---|---|---|
| `sample` | 17 | line i of the examples. |
| `attack_settings` | 48 | settings full of nonsense: does any of them ever allow something by mistake? |
| `attack_big` | 135 | try such a disk: write anywhere, read it back, save it, load it, with little room and at every edge. |
| `attack_broken` | 228 | pretend such a call came while a room ran: is the room thrown away, and does Golem go on? |

## `mantle/walls/may.c`

what each room may do

WHAT ISN'T ALLOWED IS OFF. For every room of yours there's a small file, mantle\rooms\NAME.txt, that you can read and change in Needle. "mantle start NAME" starts the room with it. Each line is one thing, first what, then how much:

```
    disk linux                  which disk it starts from (a file in mantle\disks, or "linux")
    memory 64                   how many MB of memory it gets, 4 to 2048
    internet no                 may it go out? Only through the one door that writes everything down
    shared no                   yes = SHARING: it sees the one shared folder, and gets files from you on its CD (mantle/drives/given.c). A name instead = a shared folder of its own
    sound no                    yes = the tones of its old loudspeaker sound, quietly (mantle/chips/speaker.c)
    disk read only no           yes = it can't write, not even into its own copy of the disk
    disk stays no               yes = what it writes on its disk goes into the disk's own file when it stops, for good (mantle/drives/back.c). An installed system needs that
    letters only no             yes = no pictures
    hide the date no            yes = its clock says 1 January 2020, and goes on from there
    true shape no               yes = its picture keeps its shape, with black at the sides. no = it fills the whole screen (mantle/view/stretch.c)
    new disk 8                  its own disk isn't there yet: 8 GB, made when it starts for the first time (1 to 64)
    minutes 30                  so long it may run each time you go in. Not said = as long as you like
    newer network card yes      Intel's 82540EM, for Windows 7 to 10, which don't know the older one. Our own Linuxes only know the older one
    hide the newer interrupt chip no   yes = the tables don't name it, so a system takes the old ones. Windows XP is much faster that way (mantle/chips/power.c)
    hide the power saving no    yes = the tables don't name the processor. Windows XP needs that, or it stops with a blue screen (mantle/chips/power.c)
    throw away afterwards yes   nothing of it stays: no saves, and when you leave it, it's wiped
    virus room yes              only in older files: everything above is off, thrown away, wiped twice, and there's a report of what it tried. Such a room stays locked. (There's no virus room beside the others any more: every room has the same walls, and a virus is a room with everything off. His words, 26 Dec 2026)
    # a line like this is only for you
```

A line that Mantle doesn't understand means NO. A thing said twice, once yes and once no, means NO. No file at all means NO to everything.

The lines themselves are read, written and changed in mantle/walls/rights.c, which Lantern has too.

WHERE IT'S KEPT: in the room's extra memory, at X_MAY, which the room itself never sees. So a room that waits knows it still, and a save too. But a save is only a file. So after loading one, Mantle reads the room's settings again, and the room gets only what BOTH allow. Take a right away in the file, and all older saves of that room have lost it too.

THE OTHER PARTS ASK HERE, each time, before they do something: may_internet(), may_sound(), may_shared() (0, or the folder's name), may_memory() (0 = not said), may_throw(), may_virus(), may_not_write(), may_not_draw(), may_not_date(), may_minutes() (0 = as long as you like).

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`add`, `add_date`, `add_number`, `copy` and 8 more); `mantle/walls/rights.c` (`may_default`, `may_file`, `may_good_name`, `may_list` and 4 more); `mantle/drives/disk.c` (`disk_`, `disk_pages`, `drive_`, `drive_big` and 2 more); `golem/files.c` (`exists`, `make_folder`, `write_file`); `golem/screen.c` (`show`, `show_line`); `mantle/chips/extra.c` (`extra`); `mantle/walls/memory.c` (`ram_fill`)
- **Used by:** `mantle/making/go.c` (`may_again`, `may_disk`, `may_memory`, `may_name` and 2 more); `mantle/view/typing.c` (`may_again`, `may_minutes`, `may_name`, `may_same` and 1 more); `mantle/keeping/load.c` (`may_both`, `may_by_word`, `may_fits`, `may_put`); `mantle/making/danger.c` (`may_command`, `may_disk`, `may_virus`); `mantle/chips/power.c` (`may_no_power`, `may_old_chips`); `mantle/drives/back.c` (`may_name`, `may_stays`); `mantle/keeping/saves.c` (`may_name`, `may_throw`); `mantle/keeping/swap.c` (`may_name`, `may_throw`); `mantle/making/run.c` (`may_farewell`, `may_put`); and 20 other scripts
- **On the pendrive:** `mantle\reports`, `mantle\reports\`
- **It keeps:** `tried_orders`, `tried_numbers`, `tried_bios`, `tried_count`, `tried_doors`; `ports_refused` (how often it tried a port with nothing behind it); `may_report_name`

| Piece | Line | What it does |
|---|---|---|
| `may_at` | 37 | the settings of the room that is there; if there's none, those for the next one. |
| `may_is` | 39 | one of the settings of the room that runs. |
| `may_name` | 41 | its name. |
| `may_disk` | 43 | its disk. |
| `may_virus` | 45 | a virus was found or tried in it: then nearly everything is forbidden, whatever its settings say. |
| `may_internet` | 48 | may this room go to the internet? |
| `may_sound` | 50 | may it make sounds? |
| `may_throw` | 52 | is it thrown away at the end? |
| `may_not_write` | 54 | is its disk read only? |
| `may_stays` | 56 | do its changes stay on the disk itself? |
| `may_not_draw` | 58 | may it only show letters? |
| `may_not_date` | 60 | is the real date hidden from it? |
| `may_new_card` | 62 | does it get the newer network card? |
| `may_old_chips` | 64 | do its tables keep quiet about the newer interrupt chip? |
| `may_no_power` | 66 | do its tables keep quiet about the processor, and its ways to save power? |
| `may_shape` | 68 | does its picture keep its shape? |
| `may_minutes` | 70 | how long it may run. 0 = as long as it wants. |
| `may_memory` | 72 | how many MB it gets. 0 = not set. |
| `may_shared` | 74 | the folder that it shares. 0 = none. |
| `may_put` | 79 | a new room was made: these are its settings from now on. And nothing was tried yet. |
| `tried_door` | 86 | the room tried a port with nothing behind it. The first sixteen different ones are kept, for the report. |
| `may_fits` | 96 | may a save with these settings (as they lie in the file) and this much memory be loaded at all? 0 = its room may have less memory now, or it's a room that is never saved. |
| `may_by_word` | 108 | is there a room without settings of its own now, that goes out because you said so ("mantle net")? Then going back to one of its saves (F9) doesn't take that away. |
| `may_both` | 110 | a save is loaded, and the settings have changed since: from both, take what allows less. |
| `may_again` | 131 | a room that waited goes on: its file may say less now. |
| `may_same` | 138 | does the room that waits belong to the settings that were read for the next one? (Two rooms can have the same disk.) |
| `may_command` | 142 | "mantle may": which rooms are there; "mantle may NAME": what may it do; "mantle may new NAME DISK": a new file, with no to everything. |
| `tell_count` | 178 | one line of the report: words, and a number. |
| `may_report` | 180 | write down what a locked room did, as it was counted from outside. |
| `may_farewell` | 214 | a locked room ends: write its report, and wipe its memory and disk. |
| `virus_points` | 233 | how many points of that list aren't done yet. |

## `mantle/walls/memory.c`

the room's memory, and the wall around it

A room gets a piece of the real memory, and believes that it's all the memory there is, starting at place 0. The processor has a list for that (EPT): for each page (4096 bytes) of the room it says which real page that is. What isn't on the list doesn't exist for the room: not Golem, not the token, nothing.

The list is a tree with four floors. Each table has 512 lines of 8 bytes. The place the room asks for is cut into four numbers of 9 bits, one for each floor.

WHEN THE ROOM REACHES OUTSIDE its memory, the processor stops it and wakes Mantle. A real PC gives rubbish there (all ones), and carries on. So does Mantle: it notes "refused", and gives the room a page of rubbish at that place. All such places get the same page, so there's nothing to find.

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`ask`, `copy`, `fill`, `get64` and 3 more); `golem/screen.c` (`show`, `show_line`, `show_number`); `mantle/keeping/note.c` (`note_new`, `note_wipe`); `mantle/keeping/notebook.c` (`outside_one_step`, `wall_big`); `mantle/chips/plugs.c` (`plugs_answer`); `mantle/drives/disk.c` (`piece_note`)
- **Used by:** `mantle/keeping/load.c` (`memory_take`, `memory_wipe`, `ram`, `room_most`); `mantle/making/run.c` (`memory_take`, `memory_wipe`, `wall_start`, `wall_stop`); `mantle/drives/carry.c` (`ram`, `ram_out`, `ram_run`); `mantle/web/e1000.c` (`ram`, `ram_fits`, `ram_run`); `mantle/web/e1000in.c` (`ram`, `ram_fits`, `ram_in`); `mantle/bios/pc.c` (`ram_in`, `ram_out`); `mantle/making/room.c` (`outside`, `ram`); `mantle/bios/bios.c` (`ram`); `mantle/bios/disks.c` (`ram`); and 20 other scripts
- **It keeps:** `pages_taken`, `pages_count` (every single page taken for this room, to give back afterwards); `no_memory` (1 = there wasn't enough); `room_at`, `room_size` (where the room's memory really is, and how big); `wall_top`, `rubbish` (the first table of the tree, and the page of rubbish); `ram_at`, `ram_from`, `ram_many`, `room_first`; `outside_lines`, `outside_count` (the places where it may write for one step); `refused`, `refused_at` (how many times the room reached outside, and where the last time)

| Piece | Line | What it does |
|---|---|---|
| `page_new` | 18 | one clean page from the firmware, at a place that can be divided by 4096. |
| `wall_down` | 35 | walk down the wall's tree to the line for this place in memory. 0 = there's none. |
| `wall_line` | 50 | the line of the wall that belongs to this place. |
| `room_most` | 66 | how big a room may be. |
| `ram_none` | 70 | the room has no memory that could be reached. |
| `ram_right` | 74 | THE SECOND GUARD. The list is done: measure it once more, against what the firmware really gave. Each piece has to lie whole inside its own, and all together have to be the room, without a gap. Everything else believes this list: |
| `ram_look` | 85 | read the note, and work out where each piece begins and ends. 0 = the list isn't right. Then nobody gets at it. |
| `ram` | 104 | where in our memory is this place of the room? |
| `ram_run` | 112 | how much of the room's memory lies in one piece from here on. |
| `ram_fits` | 121 | do n bytes from this place on lie in the room's memory? |
| `ram_out` | 123 | copy out of the room's memory. It may be cut into pieces. |
| `ram_in` | 134 | copy into it. |
| `ram_fill` | 145 | fill all of it. |
| `piece_try` | 151 | ask the firmware for one piece of this size. |
| `piece_give` | 153 | give one piece back to the firmware. |
| `pieces_give` | 155 | give all back. |
| `pieces_take` | 165 | take the memory for a room of this size, in as many pieces as it needs, without wiping it. |
| `memory_take` | 192 | take memory for a room, and wipe it. |
| `memory_sizes` | 196 | for "mantle check": how big a room could be now, tried for real, and in how many pieces it would lie. (Taken, and given back at once.) |
| `wall_start` | 212 | write the list for the room's memory. |
| `wall_stop` | 228 | the list isn't needed any more. The room's memory stays. (These pages are wiped too: the room may have written into the page of rubbish.) |
| `memory_wipe` | 238 | wipe it, and give it back. |
| `outside` | 245 | the room reached for a place that isn't its own. 1 = it got rubbish, and may go on. 0 = it tried to run rubbish, or there's no memory left. |

## `mantle/walls/proof.c`

proving that the safety holds: what a room leaves behind, and all of it together

*It belongs to mantle/walls/broken.c, which says what all of it is about.*

- **In:** Mantle
- **It uses:** `mantle/making/run.c` (`how_it_ended`, `room_end`, `room_make`, `room_pause` and 2 more); `golem/screen.c` (`show`, `show_line`, `show_number`); `golem/tools.c` (`copy`, `fill`, `put64`); `mantle/walls/broken.c` (`attack_big`, `attack_broken`, `attack_settings`); `mantle/begin.c` (`on_screen`, `type_in`); `mantle/chips/chips.c` (`ticks`, `watch_start`); `mantle/chips/look.c` (`bad`, `good`); `mantle/drives/disk.c` (`disk_`, `disk_put`); `mantle/trials/seek.c` (`seek_push`, `seek_test`); and 12 other scripts
- **Used by:** `mantle/start.c` (`attack_wipe`, `proof_all`)
- **On the pendrive:** `mantle\disks\attack.img`
- **It keeps:** `proof_no`

| Piece | Line | What it does |
|---|---|---|
| `marks_in` | 7 | write such a mark into every place of this memory. |
| `attack_wipe` | 14 | is really nothing left in memory after a room was wiped? |
| `proof_line` | 69 | one line of the list. how: 0 NO, 1 OK, 2 "--": can't be tried, or not proven. |
| `proof_part` | 79 | did this part of "mantle attack tries" go well? |
| `proof_all` | 81 | the whole list that has to be right before the first real virus. Nothing in it may say NO. |

## `mantle/walls/rights.c`

the settings file of a room: reading it, writing a new one, and changing one line of it

mantle\rooms\NAME.txt says what a room may do; mantle/walls/may.c explains every line. Two programs need to understand that file: Mantle, which obeys it, and Lantern, which shows it as words in the menu ROOMS and changes it. Both take this same script, so what Lantern shows is always what Mantle does.

- **In:** Lantern, Mantle, Danger
- **It uses:** `golem/tools.c` (`add`, `add_number`, `copy`, `fill` and 9 more); `golem/files.c` (`close`, `make_folder`, `next_in`, `open` and 2 more)
- **Used by:** `lantern/menu/rooms.c` (`may_default`, `may_file`, `may_good`, `may_good_name` and 7 more); `mantle/walls/may.c` (`may_default`, `may_file`, `may_good_name`, `may_list` and 4 more); `mantle/walls/broken.c` (`may_default`, `may_file`, `may_good_name`, `may_lines` and 2 more); `mantle/making/go.c` (`may_default`, `may_list`, `may_read`, `may_row` and 1 more); `lantern/sets/more.c` (`may_list`, `may_read`, `may_row`, `next_is`); `lantern/sets/change.c` (`may_read`, `may_set`, `next_is`); `mantle/making/danger.c` (`may_list`, `may_read`, `may_row`); `mantle/drives/was.c` (`may_list`, `may_row`); `mantle/keeping/saves.c` (`may_list`, `may_row`); and 8 other scripts
- **On the pendrive:** `mantle\rooms`, `mantle\rooms\`
- **It keeps:** `may_next` (for the room that is made next. All zeros = nothing is allowed); `may_file_`; `may_rows`

| Piece | Line | What it does |
|---|---|---|
| `next_is` | 14 | one of the rights of the room that is made next. |
| `name_is_part` | 18 | is this file in mantle\disks only a piece of a disk (win.img.2, win.img.size)? Then it isn't shown, and can't be started. (mantle/drives/big.c) |
| `may_default` | 30 | nothing is allowed. |
| `may_good` | 34 | the same, with at most so many letters: the line "disk" may name a disk and a CD, and those are two names. |
| `may_good_name` | 45 | names become names of files. So only letters, digits, space, - _ and dots, but no dot at the start and no two in a row: nothing that could lead into another folder. |
| `may_box` | 48 | SHARING is one yes or no: there's one shared folder for all rooms that may, and this is its name. ("shared NAME" in the file still means a folder of its own.) |
| `may_file` | 51 | the script with this room's settings. |
| `yes_no` | 59 | 1 = yes, 2 = no, or something that isn't clear. was: what an earlier line said. Once no is always no. |
| `may_line` | 61 | one line of the file, already without spaces around it. |
| `may_lines` | 111 | all lines of such a file, n bytes long. |
| `may_read` | 132 | read the settings of this room, for the next room that is made. 0 = there's no such file (then nothing is allowed). |
| `may_row` | 144 | the name of room i on that list. |
| `may_before` | 146 | does name a come before b, by the alphabet? (The pendrive's own order changes each time a file is written.) |
| `may_list` | 148 | which rooms are there? |
| `may_say` | 162 | one line of a settings file: the right, and yes or no. |
| `may_text` | 164 | the settings as text. |
| `may_write` | 187 | write such a script, with an explanation in it. |
| `may_line_is` | 202 | is this line about this right? |
| `may_set` | 211 | change one line of it. Everything else stays as you wrote it. |

## `mantle/walls/tricks.c`

attacking the walls: a program of random and nasty orders

*It goes on in mantle/walls/wishes.c, mantle/walls/attack.c.*

Harmless programs that attack the walls

No virus is needed to find out if the walls hold. This makes little programs of random orders, each of them something a room may not do, or something that has often gone wrong in programs like Mantle: strange numbers for the processor's switches, ports with nothing behind them, the room maker's own orders, places outside its memory, pure rubbish. Each program runs in a new room for a moment. The room may crash as much as it likes. Golem may not notice anything: its secret, its switches, its own numbers stay as they are.

The same number (the seed) always makes the same programs. So if one gets through, it can be tried again.

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`fill`, `put32`, `put64`); `mantle/making/uefi.c` (`is_uefi`, `uefi_tables`, `uefi_wake`); `mantle/keeping/notebook.c` (`note_`, `noted`); `mantle/chips/plugs.c` (`plugs_start`); `mantle/making/run.c` (`room_make`); `mantle/view/modes.c` (`picture_mode`)
- **Used by:** `mantle/walls/wishes.c` (`roll`, `strange`, `w1`, `w4`); `mantle/walls/attack.c` (`attack_make`, `roll`); `mantle/walls/broken.c` (`roll`, `strange`); `mantle/trials/nasty.c` (`roll`); `mantle/trials/seek.c` (`roll`)
- **It keeps:** `dice` (the random numbers: each comes from the one before); `write_at` (the program is written here, byte by byte); `bad_orders`

| Piece | Line | What it does |
|---|---|---|
| `roll` | 16 | a random number below n. |
| `strange` | 18 | a number that programs like to stumble over: nothing, everything, one bit, just past an edge, or any. |
| `w1` | 32 | write one byte of that program. |
| `w4` | 34 | write four bytes into the program that is being made up. |
| `w_box` | 36 | put a number into a box: 0 eax, 1 ecx, 2 edx, 3 ebx |
| `door` | 38 | a door to try, mostly one of those that are really there. |
| `number_` | 55 | one of the processor's own settings to try. |
| `one_order` | 79 | write one nasty thing. At most 27 bytes. |
| `attack_make` | 191 | a room with such a program. Whatever goes wrong in it, it goes on with the next order: first it notes at 500 where that one is, and every fault leads there. |

## `mantle/walls/wishes.c`

attacking the walls: every wish a room can have, and broken saves

*It belongs to mantle/walls/tricks.c, which says what all of it is about.*

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`add`, `copy`, `fill`, `get32` and 6 more); `mantle/making/run.c` (`room_end`, `room_make`, `room_pause`, `room_run` and 1 more); `golem/files.c` (`delete`, `make_folder`, `read_file`, `write_file`); `mantle/drives/disk.c` (`disk_`, `disk_put`, `disk_take`, `drive_in`); `mantle/walls/tricks.c` (`roll`, `strange`, `w1`, `w4`); `mantle/keeping/note.c` (`all_marks`, `of_disk`, `of_extra`); `mantle/bios/bios.c` (`bios_start`, `bios_switch_on`); `mantle/bios/disks.c` (`drive_number`); `mantle/bios/tools.c` (`part_real`); and 4 other scripts
- **Used by:** `mantle/walls/attack.c` (`attack_bios_make`, `attack_disks`, `attack_save_make`, `attack_save_ready`); `mantle/walls/broken.c` (`attack_disks`)
- **On the pendrive:** `mantle\disks`, `mantle\disks\attack.img`
- **It keeps:** `good_save`, `good_size`, `attack_big_`; `saves_taken`

| Piece | Line | What it does |
|---|---|---|
| `w2` | 8 | write two bytes of the program. |
| `edge` | 10 | for nasty tries: a number at the edge of what fits into 16 bits. |
| `attack_call` | 20 | a call to the BIOS to try. |
| `attack_wish` | 31 | throw the dice for what is asked of the BIOS: mostly a call that exists. |
| `attack_bios_make` | 52 | make a start block full of nonsense that calls the BIOS again and again. |
| `attack_disks` | 98 | a disk full of rubbish, often with one thing in it that is right. |
| `attack_save_ready` | 106 | make a room with a disk of nonsense, for saving and loading it. |
| `attack_save_make` | 128 | damage a good save somewhere, and try to load it. |
