# The map: `mantle/drives/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 32

Made by `builder/guides.py` out of the code. Don't change it here.
11 scripts, 173 pieces.

## `mantle/drives/back.c`

a disk that stays: what the room wrote goes into the disk's own files, for good. And new, empty disks

Normally a disk's file is never changed: what a room writes is gone with the room, or lies in its saves. But a system that you install must still be there tomorrow. So a room's settings can say "disk stays yes" (off by default; never for a room that's thrown away). Then, when the room STOPS (it switched itself off, F10, mantle room throw, mantle room new), what it wrote goes into the disk. Not when it only waits, and not when you go back to a save. "mantle room forget" throws it away without that. Saves that were made with this disk before still fit: what stood there is kept for them (mantle/drives/was.c). And the last moment of the room itself goes (mantle/keeping/last.c): the next time it starts from its disk, which has it all.

THE POWER CAN GO AT ANY MOMENT, so never may there be a disk that is half old and half new, with nobody who knows it:

```
  1. everything the room wrote goes into the file of changes, all of it, and that is closed. Its name becomes  saves\win.img.back  (.back.2 ... if it's long)
  2. the note:  saves\win.img.back.list.  It says which piece of 4 KB belongs where, with a fingerprint for each. It's written under another name, read back, and only then gets its own (mantle/keeping/note.c, the pipe)
  3. the pieces are copied into the disk's files. Then all of them are read again: is it the same?
  4. the note goes, and then the changes
```

The power goes before the note is there: the disk is as it was before (what the room wrote is lost, as when a room waits and the PC is switched off). After that: the next time somebody wants this disk, disk_put finds the note, and does step 3 once more, from the beginning. That can be done as often as you like, it always comes out the same. Only then does the disk start. The same if the pendrive was full in the middle: make room, and start the disk again.

THE NOTE: 0 "GOLEMBACK-1"   16 the disk's size   24 how many pieces   32 how long one of its files is at most   256 the size of each of its files, as they were before.   64 the room whose last moment goes along with it (empty: none).   Behind these 4096 bytes, 16 for each piece: 0 its number on the disk (4 bytes)   4 its number in the changes (4 bytes)   8 its fingerprint.   And the fingerprint of all of it, from the pipe.

A file on the pendrive that is made longer has old rubbish in between. So where a file ended before, zeros are written up to the piece. (That's why the sizes stand in the note: after a power cut they may have grown.)

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`add`, `add_number`, `alarm_clock`, `ask` and 11 more); `mantle/drives/disk.c` (`disk_marks`, `disk_pages`, `disk_put`, `drive_` and 8 more); `mantle/drives/big.c` (`big_changes_name`, `big_close`, `big_disk_name`, `big_files` and 7 more); `golem/files.c` (`close`, `delete`, `exists`, `make_folder` and 4 more); `mantle/keeping/pipe.c` (`pipe_close`, `pipe_done`, `pipe_get`, `pipe_put` and 3 more); `golem/screen.c` (`show`, `show_line`, `show_number`); `mantle/keeping/note.c` (`note_new`, `note_open`, `note_wipe`); `mantle/begin.c` (`note_trying`, `number_in`); `mantle/drives/was.c` (`was_file`, `was_keep`); and 6 other scripts
- **Used by:** `mantle/drives/disk.c` (`back_apply`); `mantle/drives/was.c` (`back_open`); `mantle/making/danger.c` (`disk_new`); `mantle/making/go.c` (`disk_new`); `mantle/making/run.c` (`disk_goes_back`); `mantle/start.c` (`disk_new`); `mantle/view/typing.c` (`disk_goes_back`)
- **On the pendrive:** `mantle\disks`, `mantle\saves`, `mantle\trying`
- **It keeps:** `last_goes` (1 = the room stops, and its last moment goes too (mantle/making/run.c)); `back_lost` (1 = what the room wrote couldn't be put into its disk); `back_name_`

| Piece | Line | What it does |
|---|---|---|
| `back_name` | 35 | a name that belongs to this disk: with .back.list or .back.N behind it. |
| `back_list` | 41 | the file that says which pieces of a disk were changed in place. |
| `back_data` | 43 | the file with those pieces as they were before. |
| `back_flush` | 47 | everything that was written into this file is really on the pendrive. 0 = no. (a slow pendrive may take minutes for it, and says nothing meanwhile) |
| `back_open` | 50 | number i of them. |
| `back_shut` | 59 | close all of them. What was written is made sure of first. |
| `back_zeros` | 70 | this file ended at "from"; zeros up to "to". |
| `back_round` | 82 | once through the note. writes = 1: copy each piece onto the disk; 0: look if the disk has it. 0 = something didn't work. |
| `back_fits` | 120 | is the note whole, and is it about the disk that is there? |
| `back_room` | 133 | which room's last moment goes along with this change? 0 = none. |
| `back_does` | 141 | do what the note says: put all pieces in, read them all again, and only then throw the note and the pieces away. |
| `back_apply` | 168 | is there a note for this disk? Then steps 3 and 4. 1 = done, or there was none. 0 = it's not done, and the disk may not be used. |
| `back_keep` | 179 | steps 1 and 2, for the room that stands still. The answer: how many pieces. 0 = it didn't work, and the disk is as before. |
| `disk_new_mark` | 238 | the disk has just been changed: look which fingerprint it has now, by plugging it in for a moment. |
| `disk_goes_back` | 245 | the room stops for good. If its disk stays, what it wrote goes into it now. |
| `disk_new` | 264 | "mantle disk new NAME 20": an empty disk of 20 GB. Only its first piece is there, and a file that says how big it is; the rest comes when a room writes it. |

## `mantle/drives/big.c`

big disks, in pieces: where each piece lies

*It goes on in mantle/drives/sweep.c.*

A big disk, piece by piece from the pendrive

A small disk (mantle/drives/disk.c) lies in memory as a whole. One of 1 GB would take a minute to read, and wouldn't fit. But a system only ever needs a little of its disk at a time. So here only what's needed is fetched, and what was fetched is kept for a while, because the same places are asked for again and again. Real disks do the same: that's their "cache".

THE BOXES: the disk is cut into chunks of 64 KB. In memory there are 512 boxes (32 MB) for them. Is a chunk wanted that is in no box, then the box that wasn't used for the longest time is emptied, and the chunk goes in.

WHAT THE ROOM WRITES doesn't go into the disk's file. It stays in its box; and when that box is needed for something else, the changed pieces (4 KB each) go into another file, the file of changes: 2:\mantle\saves\now-1234-0.changes (1234: where this room's note lies, so two rooms never get the same one; 0: the drive's number). A list in memory says where in it each piece lies. When the chunk is wanted again, it's put together from both files. A save takes the changed pieces from there (mantle/keeping/note.c), so it's as complete as before, and needs only the disk's file. When the room is thrown away, the file of changes goes too. If the power goes, the list is lost, and the file means nothing any more: then it's swept away later. (Only a room with "disk stays yes" gives its disk what it wrote, and only when it stops: mantle/drives/back.c.)

SEVERAL FILES. The pendrive can't hold a file of 4 GB or more. So a bigger disk (up to 64 GB) lies in pieces of 2 GB: win.img, win.img.2, win.img.3 ... The room sees one disk. "mantle disk new win 20" makes an empty one: beside win.img lies win.img.size, with its size in bytes. A piece that isn't there, or is shorter, counts as zeros from there on; so the disk takes room on the pendrive only as it's written. Without a .size every piece but the last must have exactly 2 GB (2147483648 bytes: "split -b 2G" on Linux, then the names as above). CDs in the same way: win.iso, win.iso.2 ... The file of changes goes on in now-1234-0.changes.2, and so on, too.

In memory, one after the other:  the boxes  |  24 bytes for each box: 0 the chunk's number + 1 (0 = empty), 8 which of its 16 pieces were changed (one bit each), 16 when it was last used

```
                                 |  4 bytes for each chunk: its box + 1  |  4 bytes for each piece of 4 KB: its place in the file of changes + 1
                                 |  a page about the files: 32 open files of the disk, from 256 on 32 open files of changes, from 512 on the size of each of the disk's files
```

IS IT STILL THE SAME DISK? A save has to know (mantle/keeping/note.c). Reading all of a big disk just for that would take too long. So the fingerprint here is made of its size, when its files were last written, its first MB, its end, and 64 samples in between. Every ordinary program that writes into a file changes the time, so this is good enough against accidents, but no proof.

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`add`, `add_number`, `alarm_clock`, `ask` and 7 more); `golem/files.c` (`close`, `delete`, `exists`, `get_info` and 4 more); `mantle/drives/disk.c` (`disk_pages`, `drive_`, `drive_big`, `drive_name` and 3 more); `mantle/keeping/note.c` (`marks_first`, `marks_on`); `mantle/drives/sweep.c` (`big_sweep`)
- **Used by:** `mantle/drives/sweep.c` (`big_box_at`, `big_changed`, `big_disk_name`, `big_file` and 11 more); `mantle/drives/back.c` (`big_changes_name`, `big_close`, `big_disk_name`, `big_files` and 7 more); `mantle/drives/disk.c` (`big_end`, `big_long`, `big_pages`); `mantle/drives/given.c` (`big_moves`); `mantle/drives/was.c` (`big_moves`); `mantle/keeping/last.c` (`big_moves`); `mantle/keeping/saves.c` (`big_moves`); `mantle/keeping/source.c` (`big_moves`); `mantle/keeping/swap.c` (`big_moves`); and 3 other scripts
- **On the pendrive:** `mantle\saves`
- **It keeps:** `big_many`; `big_turn` (counts up with every use, so the box with the smallest number wasn't used for the longest time); `big_beats`; `big_name`

| Piece | Line | What it does |
|---|---|---|
| `big_one` | 45 | how big one file of a disk may get, if the disk is spread over several. |
| `big_most` | 47 | how big a whole disk may be. |
| `big_chunks` | 50 | how many pieces a disk of this size has. |
| `big_pages` | 52 | how many pages of memory a big disk needs: boxes for what is being used, and the lists that go with them. |
| `big_box_at` | 57 | where box number b lies. |
| `big_note` | 59 | the note of that box: which piece of the disk is in it, what was changed, and when it was last used. |
| `big_where` | 61 | in which box a piece of the disk lies now. 0 = in none. |
| `big_piece` | 66 | where in the file of changes a page lies. 0 = it was never changed. |
| `big_files` | 68 | the open files of this disk. |
| `big_had` | 70 | how big number i of the disk's files is (0 = it isn't there) |
| `big_moves` | 77 | n bytes from (or to) this place in a file. The answer: how many really. |
| `big_size_of` | 89 | how big an open file is. |
| `big_size_at` | 91 | how big the file at this path is. |
| `big_nth` | 95 | number i of several files: nothing behind the first one's name, then .2, .3 ... |
| `big_first_name` | 98 | the beginning of the names of a running room's files, with a number that no other room has. |
| `big_changes_name` | 104 | the path of the file number i with the changes of this disk. |
| `big_disk_name` | 110 | the path of part number i of the disk itself. (FAT can't have files over 4 GB.) |
| `big_long` | 114 | how big is this disk, with all its files? Into "size"; 0 = it isn't as it should be. The answer: 1 = it has several files (or could have), 0 = one, as ever. |
| `big_file` | 137 | open file number i of this disk, or give the one that is open. |
| `big_reads` | 145 | n bytes of the disk as its own files have them. What no file has, is zeros. 0 = a file can't be read. |
| `big_changes` | 160 | number i of the files of changes. If nothing is in them yet: new ones. |
| `big_changed` | 170 | read or write the file of changes, across its parts. |
| `big_close` | 180 | close the disk's files. |
| `drives_rest` | 190 | the room waits: close all files, so that the pendrive could be pulled out. |
| `big_end` | 194 | the drive is thrown away. |

## `mantle/drives/carry.c`

the room's disk chip: carrying what was read and written

*It belongs to mantle/drives/ide.c, which says what all of it is about.*

- **In:** Mantle, Danger
- **It uses:** `mantle/drives/ide.c` (`ide`, `ide_answer`, `ide_box`, `ide_cable` and 8 more); `golem/tools.c` (`copy`, `fill`, `get64`, `put64`); `mantle/drives/disk.c` (`drive_`, `drive_in`, `drive_out`, `drive_there`); `mantle/walls/memory.c` (`ram`, `ram_out`, `ram_run`); `mantle/chips/chips.c` (`is_over`, `ticks`); `mantle/making/room.c` (`room_place`, `step_over`); `mantle/chips/pci.c` (`pci_byte`); `mantle/drives/cd.c` (`cd_packet`); `mantle/keeping/notebook.c` (`noted`); and 1 other scripts
- **Used by:** `mantle/drives/cd.c` (`cd_end`, `cd_fill`, `cd_wrong`, `ide_through` and 4 more); `mantle/drives/orders.c` (`quick_moves`); `mantle/making/room.c` (`ide_many`); `mantle/making/run.c` (`quick_flies`)

| Piece | Line | What it does |
|---|---|---|
| `cd_end` | 6 | a packet is done. Door 2 says 3 then: "this is no data, I'm finished". |
| `cd_wrong` | 8 | the CD couldn't do it. It's asked for the reason afterwards. |
| `cd_fill` | 14 | the next piece of what the CD has to give. Doors 4 and 5 say how many bytes. |
| `ide_ready` | 43 | how many bytes may go through door 0 now? giving: 1 = the room wants to read, 0 = it wants to write. |
| `ide_through` | 51 | data goes through the box, in either direction. |
| `ide_many` | 68 | "take all of this to door 0" (or fetch it), many bytes with one order. Going there one by one would stop the room 256 times for each sector. So a whole piece at once, up to the end of a page of the room's memory; for the rest the order comes again by itself. |
| `quick_stops` | 99 | the room broke it off in the middle (or the chip is done): nothing of it is remembered. |
| `quick_flies` | 101 | is one of the two cables in the middle of something? Then the room is asked more often (mantle/making/run.c). |
| `quick_moves` | 103 | everything is said: the order, the list, and "go". So do it, or the next part of it. |
| `quick_beat` | 161 | from time to time: carry on with what isn't done yet. |
| `quick_says` | 163 | the room reads from the part that brings data into its memory by itself (DMA). |
| `quick_told` | 170 | the room writes to it. |

## `mantle/drives/cd.c`

the room's CD drive, and the doors of both

*It belongs to mantle/drives/ide.c, which says what all of it is about.*

- **In:** Mantle, Danger
- **It uses:** `mantle/drives/ide.c` (`ide`, `ide_answer`, `ide_box`, `ide_cable` and 5 more); `mantle/drives/carry.c` (`cd_end`, `cd_fill`, `cd_wrong`, `ide_through` and 4 more); `golem/tools.c` (`copy`, `fill`, `get32`, `put64`); `mantle/drives/disk.c` (`drive_`, `drive_there`); `mantle/chips/chips.c` (`pull`); `mantle/chips/extra.c` (`extra`); `mantle/drives/orders.c` (`ide_order`); `mantle/walls/may.c` (`may_shared`)
- **Used by:** `mantle/chips/plugs.c` (`ide_beat`, `ide_in`, `ide_out`, `ide_outside` and 2 more); `mantle/drives/carry.c` (`cd_packet`); `mantle/drives/given.c` (`cd_big_put`)

| Piece | Line | What it does |
|---|---|---|
| `cd_big` | 6 | a number of n bytes with its big end first. |
| `cd_big_put` | 8 | four bytes, big end first. |
| `cd_says` | 10 | the answer is ready: n bytes, but no more than asked for |
| `cd_place` | 17 | a place on a CD can also be said in minutes, seconds and 75ths of a second, as on a music CD. It begins two seconds in. |
| `cd_packet` | 26 | an order to the CD: that is 12 bytes long. |
| `ide_read_door` | 92 | the room reads one of the doors. |
| `ide_write_door` | 105 | the room writes to one of the doors. |
| `ide_in` | 128 | the room reads from a door. |
| `ide_out` | 148 | the room writes to one. |
| `ide_outside` | 164 | the room reached for a place outside its memory. (This chip has none there.) |
| `ide_start` | 167 | a new room, or it's switched on again: as after switching on. (16 sectors at a time for the "many" orders: every BIOS sets that, and Linux only looks at it. Without it, one interrupt for each sector) |
| `ide_wake` | 174 | a room goes on. Nothing to do: everything lies in the extra memory, and came along. |
| `ide_beat` | 176 | from time to time: a long wish goes on (mantle/drives/carry.c). |

## `mantle/drives/disk.c`

the room's disk

A pretend disk is a file on the pendrive, mantle\disks\NAME: one sector after the other, 512 bytes each, just as they'd lie on a real disk. It may lie on Golem's part of the pendrive or on the second one (carapace/disk/sectors.c). Mantle reads a small one (up to 64 MB) whole into memory; a big one it reads piece by piece: mantle/drives/big.c. The room reads and writes there. THE FILE ITSELF ISN'T CHANGED (only if a room's settings say "disk stays yes", and then when it stops: mantle/drives/back.c): what the room writes belongs to the room. When the room is saved, the pieces it has changed go into the save, with the disk's name and fingerprint. So each save has its own disk, as it was at that moment, and a room that's thrown away leaves nothing behind.

A room can have three drives, as a PC has: 0 = its disk, 1 = a shared folder (mantle/drives/shared.c), 2 = a CD (a file whose name ends in .iso; nobody can write on that).

In the room's note, from 1536 on, 160 bytes for each drive: 0 where the disk lies in memory   8 its size   16 the fingerprint of the file   24 1 = a floppy, 2 = a CD   32 its name. (For a big disk also: 96 how many boxes it has in memory, 104 how many pieces lie in its file of changes, 112 how long one of its files is at most.) Behind the disk in memory there's a list with one byte for each piece of 4096 bytes: 1 = the room has changed it. (The note itself is explained in mantle/keeping/note.c. Its places:)

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`add`, `alarm_clock`, `ask`, `copy` and 7 more); `golem/files.c` (`close`, `exists`, `get_info`, `next_in` and 2 more); `mantle/drives/sweep.c` (`big_in`, `big_is_changed`, `big_out`, `big_take`); `mantle/drives/big.c` (`big_end`, `big_long`, `big_pages`); `golem/screen.c` (`show`, `show_line`); `golem/ears.c` (`ear_file`); `mantle/bios/bios.c` (`disk_linux`); `mantle/drives/back.c` (`back_apply`); `mantle/drives/shared.c` (`shared_back`); and 6 other scripts
- **Used by:** `mantle/drives/shared.c` (`disk_pages`, `drive_`, `drive_is_changed`, `drive_list` and 9 more); `mantle/drives/back.c` (`disk_marks`, `disk_pages`, `disk_put`, `drive_` and 8 more); `mantle/keeping/saves.c` (`disk_`, `disk_pages`, `drive_`, `drive_is_changed` and 6 more); `mantle/bios/bios.c` (`disk_`, `disk_name`, `disk_take`, `disk_there` and 5 more); `mantle/drives/sweep.c` (`disk_pages`, `drive_`, `drive_name`, `drive_note` and 4 more); `mantle/keeping/load.c` (`disk_`, `disk_put`, `disk_same`, `drive_` and 4 more); `mantle/bios/disks.c` (`disk_`, `drive_`, `drive_in`, `drive_one` and 3 more); `mantle/drives/big.c` (`disk_pages`, `drive_`, `drive_big`, `drive_name` and 3 more); `mantle/drives/was.c` (`disk_`, `disk_pages`, `drive_`, `drive_in` and 3 more); and 25 other scripts
- **On the pendrive:** `mantle\`
- **It keeps:** `room_note`, `boxes`, `parts`, `chips`; `big_from`; `disk_names`

| Piece | Line | What it does |
|---|---|---|
| `drive_note` | 29 | where in the room's note the numbers of drive d stand. |
| `drive_` | 31 | one of the facts about disk d. |
| `piece_note` | 36 | where in the room's note piece i of its memory is written down. |
| `disk_` | 38 | the same for the first disk. |
| `drive_name` | 40 | its name. |
| `disk_name` | 43 | what this room started from: its disk, its CD, or both with a space between. |
| `disk_pages` | 53 | how many pages are needed for so many bytes. |
| `disk_all` | 55 | how many pages a disk of this size takes, with the list behind it. |
| `name_fine` | 58 | may a file of ours be called that? Only letters, numbers, - _ and points inside: so no name can lead out of its folder. (What you type, and what a task says, comes through here.) |
| `path_put` | 75 | put such a name together: on the second part (two = 1), or on Golem's. |
| `path_both` | 85 | a file that may lie on the second part or on the first: where it is, or where it should go. |
| `folder_both` | 92 | open this folder on one of the two parts. |
| `twice` | 99 | the second time through (k = 1), a name that was there already the first time. |
| `ends_with` | 105 | does this name end in these letters? (big or small) |
| `drive_big` | 113 | is this a big disk? (mantle/drives/big.c, further down, has all about them.) |
| `drive_pages` | 117 | how much memory the disk takes. |
| `drive_wipe` | 123 | this drive is thrown away. |
| `disk_wipe` | 134 | all of them. (A shared folder is written back first.) |
| `drive_room` | 138 | room for a disk of this size. 0 = not enough memory. Its last page and its list are empty; what lies in the rest is up to the caller, who must fill all of it. |
| `drive_take` | 148 | an empty disk of this size. |
| `looks_like_floppy` | 155 | is this one of the sizes that floppies had? |
| `disk_take` | 157 | an empty first disk. |
| `disk_marks` | 162 | the fingerprint of a disk. A disk of 500 MB has many bytes, so it's taken eight at a time (all_marks takes one by |
| `disk_same` | 172 | is this the disk with that fingerprint? (Saves from before 24 Dec have the slow kind.) |
| `drive_read` | 178 | read a file straight into a drive's memory, without a second copy on the way: a disk can be big. 0 = no such file, or it doesn't fit. |
| `disk_put` | 210 | put the disk (or CD) with this name into the room that is there. 1 = done. A disk called "linux" is made here: mantle/bios/tools.c. "golem" too: mantle/making/uefi.c. |
| `disks_put` | 236 | the same for one or two names: "a.img", "cd.iso", or "a.img cd.iso". |
| `drive_one` | 248 | how big one sector of this drive is: 2048 bytes on a CD, else 512. |
| `drive_there` | 250 | are these sectors on the disk? |
| `disk_there` | 256 | the same for the first disk. |
| `drive_sector` | 258 | where a sector lies in memory. |
| `disk_sector` | 260 | the same for the first disk. (Nobody uses it now.) |
| `drive_fits` | 266 | do n bytes from this place on lie on the drive? |
| `drive_out` | 268 | read from a disk. 0 = not all of it is on it. |
| `drive_list` | 277 | where the marks for changed pieces are: right behind the disk itself in memory. |
| `drive_changed` | 279 | mark that this sector was changed, for the save. |
| `drive_in` | 282 | write onto a disk, and mark it. |
| `disk_changed` | 292 | the same mark for the first disk. |
| `drive_is_changed` | 294 | was this page of the disk changed? |
| `disks_show` | 301 | which disks are there? |

## `mantle/drives/given.c`

a file of yours for the room: on a CD that is put in while it waits

SHARED ROOM in Lantern's menu, or "mantle room give FILE". Nobody can put a file onto a disk that a running system is using: that system would mix up what it remembers with what is there now. But every system knows that a CD can be changed at any moment. So Mantle burns a pretend CD with the one file on it, while the room stands still, and puts it into its drive. When the room goes on, the drive says "there's a new one", and the file is there. The CD lies only in memory: it isn't in a save, and the drive is empty then.

Only a room that may share gets one (SHARING in its settings; off at first). It has a CD drive from its start on, an empty one. The other direction, out of a room, is the shared folder (mantle/drives/shared.c).

THE CD is cut into sectors of 2048 bytes. Everybody agreed on how a file is found on it (ISO 9660), with short names in capital letters; and Microsoft on a second list beside it with long names (Joliet), which Windows and Linux both prefer.

```
  16 what this CD is     17 the same for the long names     18 "that's all"     19 to 22 the folders, short and long, each with its numbers in both ways
  23 the top folder     24 the top folder with the long name     25 the file
```

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`add`, `copy`, `fill`, `get16` and 8 more); `mantle/drives/disk.c` (`drive_`, `drive_name`, `drive_note`, `drive_take` and 1 more); `golem/files.c` (`close`, `exists`, `get_info`, `open`); `golem/ears.c` (`ear_file`, `ear_text`); `golem/screen.c` (`show`, `show_line`); `mantle/drives/ide.c` (`ide`, `ide_put`); `mantle/drives/big.c` (`big_moves`); `mantle/drives/cd.c` (`cd_big_put`); `mantle/keeping/heard.c` (`heard_room`); and 1 other scripts
- **Used by:** `mantle/keeping/load.c` (`cd_news`); `mantle/making/go.c` (`room_give`)
- **On the pendrive:** `golem\`, `mantle\shared\`

| Piece | Line | What it does |
|---|---|---|
| `both4` | 18 | these CDs write numbers twice: small end first, and then big end first. Four bytes each. |
| `both2` | 20 | two bytes each. |
| `given_line` | 23 | a line in a folder: which sector, how many bytes, folder (2) or file (0), and its name. The answer: how long the line is. |
| `given_about` | 30 | the sector that says what this CD is. long_: 1 = the one for long names. |
| `given_short` | 55 | the short name: at most 8 letters, a point, and at most 3. Everything odd becomes a _. |
| `given_burn` | 70 | put the CD together, around the file, which lies at its place already. |
| `cd_news` | 85 | what is in the drive is another one now, or it's empty. The room hears of it at its next question. |
| `given_folder` | 91 | where the files lie that SHARED ROOM offers. |
| `given_find` | 93 | the file with this name: as you typed it; or in mantle\shared, on either part. |
| `rooms_begin` | 101 | does this text begin with that one? Big or small letters don't matter. |
| `room_give` | 103 | the room that waits gets this file. 0 = it doesn't, and it's said why. |

## `mantle/drives/ide.c`

the room's disk chip: its doors, and what it answers

*It goes on in mantle/drives/carry.c, mantle/drives/orders.c, mantle/drives/cd.c.*

The old IDE chip (ports 1f0 to 1f7, 3f6, 170 to 177, 376; lines 14 and 15): for systems that don't ask the BIOS

A system like Linux or Windows only asks the BIOS at its start. After that it talks to the disk's chip itself. In a PC that is IDE (its other names: ATA, and ATAPI for CDs). There are two cables, and two drives can hang on each. Here:

```
  first cable   (ports 1f0 to 1f7 and 3f6, line 14):  the room's disk, and as the second drive a shared folder, if the room has one
  second cable  (ports 170 to 177 and 376, line 15):  the CD
```

The disks themselves are in mantle/drives/disk.c. A floppy doesn't hang here: that has another chip, and only the BIOS knows it.

HOW A SYSTEM READS A SECTOR: it puts the wish into the doors, one byte each: how many (door 2), which one (3, 4, 5, and a bit of 6), and which drive (6). Then the order goes into door 7. The chip pulls its line: "ready". Now the bytes come out of door 0, two or four at a time. Writing is the same the other way round. Door 7 always says how it stands:

```
  128 I'm busy   64 I'm awake   16 I'm there   8 bytes are waiting (or wanted)   1 something went wrong, and door 1 says what
```

THE QUICK WAY (its name is DMA). Newer chips put the bytes into the memory by themselves. The system writes a list, "so many bytes to this place, so many to that one", tells the chip where the list lies, gives the order, and says "go". One interrupt at the end, instead of one for every few sectors. For that the chip has 8 doors more for each cable, from c000 on (mantle/chips/pci.c says where):

```
  0 go (1), and in which direction (8 = into the memory)   2 how it stands: 1 at work, 2 something went wrong, 4 done   4 to 7 where the list lies
```

The places on the list come from the room, so each one is looked at before anything goes there: the room's own memory, or nothing. The CD knows this way too: then the packet itself goes through door 0, and what it asks for goes into the memory.

THE CD understands other orders: twelve bytes, sent through door 0 after the order a0 ("a packet is coming").

WHAT THE ROOM MAY DO WRONG: anything. Each number of a sector is looked at before each piece (drive_there), and door 0 can only reach the box of 8192 bytes for this cable.

All of it lies in the extra memory at X_IDE, 32 KB for each cable: first these numbers, then the box, then what the CD answers: the doors

- **In:** Mantle, Danger
- **It uses:** `mantle/drives/disk.c` (`drive_`, `drive_in`, `drive_out`, `drive_there`); `golem/tools.c` (`get64`, `put64`); `mantle/chips/pci.c` (`pci_byte`, `pci_place`); `mantle/chips/chips.c` (`pull`); `mantle/chips/extra.c` (`extra`); `mantle/walls/may.c` (`may_not_write`)
- **Used by:** `mantle/drives/carry.c` (`ide`, `ide_answer`, `ide_box`, `ide_cable` and 8 more); `mantle/drives/orders.c` (`ide`, `ide_box`, `ide_done`, `ide_fill` and 8 more); `mantle/drives/cd.c` (`ide`, `ide_answer`, `ide_box`, `ide_cable` and 5 more); `mantle/drives/given.c` (`ide`, `ide_put`); `mantle/chips/plugs.c` (`ide_has`); `mantle/trials/link.c` (`ide_drive`)

| Piece | Line | What it does |
|---|---|---|
| `ide` | 55 | one of the numbers this chip remembers for a cable. |
| `ide_put` | 57 | write one of the numbers of a cable. There are two cables, with two disks each. |
| `ide_box` | 59 | the box through which data goes. |
| `ide_answer` | 61 | the CD's answer. |
| `ide_drive` | 65 | the drive at this end of this cable. NO_DRIVE = nothing hangs there. (A floppy never hangs on these cables.) |
| `ide_second` | 74 | is the second disk on the cable meant? |
| `ide_now` | 76 | which of our disks that is. |
| `ide_cable` | 78 | which of the two cables does this port belong to? 0 = the first, 1 = the second. |
| `ide_door` | 80 | which of a cable's doors this port is. |
| `quick_door` | 85 | is this port one of the quick way's doors, and which one? 99 = no. |
| `ide_has` | 93 | does this port belong to a disk? |
| `ide_line` | 102 | "look at me", unless the system has said that it doesn't want to hear of it (bit 2 of door 8). Then it's remembered. (The quick way's chip notes each pull, whatever it was for: 4) |
| `ide_done` | 112 | the order is done, and all went well. |
| `ide_wrong` | 114 | an order couldn't be done: say why. |
| `ide_says_kind` | 120 | disk or CD? That can be seen from two numbers. |
| `ide_settle` | 126 | after switching on, the doors say of the drive that's chosen, what it is. That goes on until the first order. |
| `ide_fill` | 136 | the next piece of the disk into the box. |
| `ide_wants` | 149 | the disk is ready to take data. |
| `ide_store` | 157 | the box is full: onto the disk with it. |

## `mantle/drives/orders.c`

the room's disk chip: its orders

*It belongs to mantle/drives/ide.c, which says what all of it is about.*

- **In:** Mantle, Danger
- **It uses:** `mantle/drives/ide.c` (`ide`, `ide_box`, `ide_done`, `ide_fill` and 8 more); `golem/tools.c` (`add_number`, `fill`, `length`, `put16` and 2 more); `mantle/drives/disk.c` (`drive_`, `drive_name`, `drive_there`); `mantle/drives/carry.c` (`quick_moves`); `mantle/keeping/note.c` (`all_marks`); `mantle/walls/may.c` (`may_not_write`)
- **Used by:** `mantle/drives/cd.c` (`ide_order`)

| Piece | Line | What it does |
|---|---|---|
| `ide_word` | 6 | write one of these 256 numbers. |
| `ide_text` | 8 | words in there have their letters in pairs the wrong way round. It has always been so. |
| `ide_heads` | 16 | how many heads the room believes this disk has. |
| `ide_ring` | 18 | how many sectors in a ring. |
| `ide_who` | 20 | the disk introduces itself: 512 bytes about what it is and can do. |
| `ide_wish` | 56 | which sector, and how many? "big" orders use each door twice, and so can count much further. A wrong sector gives a number that no disk has. |
| `ide_moves` | 70 | the room wants sectors moved. way: 2 read, 3 write, 4 only look if they're there. |
| `ide_last` | 80 | answer the question "which is your last sector?" |
| `ide_order` | 89 | an order to a disk: read, write, who are you, and so on. |

## `mantle/drives/shared.c`

shared folders

Rooms share nothing with each other. If a file has to go from one to another, there's one way: a shared folder. It is a small disk of its own, a file on the pendrive: mantle\shared\NAME.img. A room gets it only if its settings say so (mantle/walls/may.c), and then finds it as its second disk, beside the one it started from.

This is the only disk whose file changes: when the room stands still or ends, what it wrote goes into the file. So the next room that may see it finds it there. The new file is complete before the old one goes (golem/files.c: write_safe). If that fails, because the pendrive is full, the old one stays, and shared_trouble says so.

Inside is an ordinary FAT file system, which every system knows. (In Linux: mount /dev/sdb1 /mnt. Before you leave the room: umount /mnt, or sync. As with a real pendrive, what a system still keeps in its memory isn't on the disk yet.)

SAVES: a save only remembers which shared folder it had. If other rooms have changed it since, the old system would mix up what it remembers with what is there now, and break the files. So then it's unplugged, until that room restarts: after a start every system reads its disks anew.

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`add`, `alarm_clock`, `copy`, `fill` and 9 more); `mantle/drives/disk.c` (`disk_pages`, `drive_`, `drive_is_changed`, `drive_list` and 9 more); `golem/files.c` (`close`, `exists`, `make_folder`, `next_in` and 1 more); `golem/screen.c` (`show`, `show_line`); `mantle/keeping/note.c` (`all_marks`); `mantle/walls/may.c` (`may_shared`); `mantle/walls/rights.c` (`may_box`)
- **Used by:** `mantle/bios/bios.c` (`shared_again`, `shared_plug`); `mantle/trials/link.c` (`shared_new`, `shared_path`); `mantle/drives/disk.c` (`shared_back`); `mantle/keeping/load.c` (`shared_put`); `mantle/keeping/note.c` (`shared_put`); `mantle/keeping/saves.c` (`shared_back`); `mantle/keeping/swap.c` (`shared_back`); `mantle/making/golem.c` (`shared_plug`); `mantle/making/run.c` (`shared_back`); and 1 other scripts
- **On the pendrive:** `2:\mantle\shared`, `mantle\shared`
- **It keeps:** `shared_trouble` (1 = something written in a shared folder couldn't be kept); `shared_path_`

| Piece | Line | What it does |
|---|---|---|
| `shared_path` | 23 | the file in which this shared folder lies. |
| `shared_put` | 33 | plug it in. "mark": only if its fingerprint is still this one (0 = in any case). If it can't be plugged in now, its name stays in the note. |
| `shared_again` | 45 | the room restarts. If its shared folder was unplugged, it comes back now. |
| `shared_back` | 48 | write into the file what the room has changed. Nothing changed: nothing to do. 0 = it didn't work; it's tried again at the next chance. |
| `shared_new` | 64 | make an empty shared folder of so many MB: a disk with one part on it, and in that an empty FAT. sector 0: the list of parts. The part begins at sector 63. There: |
| `shared_plug` | 87 | a room starts: if it may share, its folder is plugged in. The one for all is made when the first room wants it: 16 MB. 0 = it isn't there, and it's said. |
| `shared_words` | 95 | "mantle shared" lists them, "mantle shared new NAME 16" makes one of 16 MB. |

## `mantle/drives/sweep.c`

big disks, in pieces: putting them away, and their saves

*It belongs to mantle/drives/big.c, which says what all of it is about.*

- **In:** Mantle, Danger
- **It uses:** `mantle/drives/big.c` (`big_box_at`, `big_changed`, `big_disk_name`, `big_file` and 11 more); `golem/tools.c` (`add`, `ask`, `copy`, `fill` and 9 more); `mantle/drives/disk.c` (`disk_pages`, `drive_`, `drive_name`, `drive_note` and 4 more); `golem/files.c` (`close`, `delete`, `exists`, `get_info` and 1 more); `mantle/keeping/note.c` (`marks_first`, `marks_on`); `golem/ears.c` (`ear_file`); `mantle/making/lie.c` (`has_word`)
- **Used by:** `mantle/drives/disk.c` (`big_in`, `big_is_changed`, `big_out`, `big_take`); `mantle/drives/back.c` (`big_put_away`); `mantle/drives/big.c` (`big_sweep`); `mantle/keeping/pipe.c` (`big_sweep`)
- **It keeps:** `big_waits` (where the note of the waiting room is (mantle/start.c))

| Piece | Line | What it does |
|---|---|---|
| `back_left` | 7 | is this file a leftover of a disk that stays (mantle/drives/back.c), without its list? |
| `big_sweep` | 16 | throw away files of changes that no room needs any more, for example after a power cut. |
| `big_mark` | 33 | the fingerprint, as said above. 0 = it can't be read. "size": as the files have it, not made full. |
| `big_take` | 54 | plug a big disk in (its name stands in the note already). If there isn't much memory, it gets fewer boxes. several: it lies in files of 2 GB. 0 = it can't be read, or it's too big, or there's no memory. |
| `big_put_away` | 76 | the changed pieces of this box go into the file of changes. Pieces that lie side by side there go together, that's quicker. 0 = it didn't work; then they stay in the box. |
| `big_free` | 99 | which box can be emptied? "clean": only one without changes |
| `big_box` | 115 | bring a piece of the disk into a box. If all are full, the one that wasn't used for longest makes room, and is written away first if it was changed. |
| `big_out` | 141 | read n bytes of a big disk. |
| `big_room` | 154 | box b is going to be changed. At least a quarter of the boxes always stays without changes, or a room on a full pendrive couldn't even read any more. 0 = the pendrive is full. |
| `big_in` | 166 | write onto the disk: into a box, and mark what was changed. |
| `big_is_changed` | 183 | was this page changed since the room began? |

## `mantle/drives/was.c`

a disk that stays: what was there before, so that older saves still fit

*It belongs to mantle/drives/back.c.*

A save only has what was different from its disk at that moment. When a room with "disk stays yes" stops, its disk changes (mantle/drives/back.c), and then an older save wouldn't fit it any more: the pieces that the save doesn't name would be others now. So before a piece of the disk is written over, what stood there goes into a file of its own:

```
  saves\win.img.was.1, .2, .3 ...   one for each time the disk was changed: 0 "GOLEMWAS-1"   16 the disk's fingerprint before   24 how
                                    many pieces   32 the disk's size.   Then for each piece its number on the disk (8 bytes) and its 4096 bytes, as in a save
  saves\win.img.was                 0 "GOLEMWAS-1"   16 the newest number   24 the disk's fingerprint since then. 0 = not known yet
```

LOADING an older save: its fingerprint says before which change it was made. The newest pieces are put back first, then the older ones, and the save's own at last. All of that belongs only to the room; the disk itself stays as it is. (If that room stops later, its disk becomes what the room has then: you went back, and so did the disk.)

It costs room on the pendrive, so it's only done if there is a save that needs it, and what no save needs any more is deleted. THE POWER CAN GO: the file is whole before the first piece of the disk changes. If the disk then doesn't change after all, the file says of some pieces what is there anyway, and that does no harm.

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`add`, `add_number`, `copy`, `fill` and 7 more); `mantle/keeping/pipe.c` (`pipe_close`, `pipe_done`, `pipe_get`, `pipe_put` and 4 more); `mantle/drives/disk.c` (`disk_`, `disk_pages`, `drive_`, `drive_in` and 3 more); `golem/files.c` (`close`, `delete`, `open`, `two_find` and 1 more); `mantle/keeping/saves.c` (`drive_piece`, `saves_count`); `mantle/walls/rights.c` (`may_list`, `may_row`); `mantle/drives/back.c` (`back_open`); `mantle/drives/big.c` (`big_moves`); `mantle/keeping/swap.c` (`last_head`)
- **Used by:** `mantle/drives/back.c` (`was_file`, `was_keep`); `mantle/keeping/load.c` (`was_back`, `was_from`); `mantle/drives/disk.c` (`was_settle`)
- **It keeps:** `was_path_`

| Piece | Line | What it does |
|---|---|---|
| `was_file` | 22 | the path of file number i of this disk. 0 = the small one that says which is the newest. |
| `was_start` | 28 | 64 bytes from the beginning of such a file. 0 = it isn't there, or something else. |
| `was_says` | 34 | write the small file: the newest number, and the disk's fingerprint since then. |
| `was_settle` | 41 | this disk was just plugged in. Was it changed the last time, and nobody wrote down yet which fingerprint it has since? Now it's known. |
| `was_from` | 48 | a save was made when this disk had the fingerprint "mark"; today it has "now". From which file on must the older pieces be put back? 0 = nobody knows how it was then: the save doesn't fit. |
| `was_back` | 57 | put these pieces back, for the room that is just made from an older save. |
| `was_drop` | 73 | delete all of it: nobody needs it, or it doesn't fit this disk any more. |
| `was_needs` | 81 | does this note (of a save, or of a last moment) belong to this disk? Then the lowest file that it needs; else "least". |
| `was_least` | 91 | go through all saves and all last moments (not that of the room "but"): the lowest number that one of them needs. |
| `was_keep` | 114 | the disk in drive d is going to change. Write down what stands there now, if a save needs it. "files_": its open files, "one": how long one of them may be, "but": the room whose last moment goes along with this change. 0 = it's needed, and couldn't be written. |
