# The map: `mantle/bios/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 32

Made by `builder/guides.py` out of the code. Don't change it here.
6 scripts, 81 pieces.

## `mantle/bios/bios.c`

the BIOS of a room: switching on, and which call is which

*It belongs to mantle/bios/tools.c, which says what all of it is about.*

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`add`, `add_number`, `alarm_clock`, `copy` and 11 more); `mantle/bios/tools.c` (`ah`, `ah_put`, `al`, `low` and 7 more); `mantle/drives/disk.c` (`disk_`, `disk_name`, `disk_take`, `disk_there` and 5 more); `mantle/bios/keys.c` (`beats_today_put`, `call_beat`, `call_clock`, `call_key_came` and 3 more); `mantle/making/run.c` (`how_it_ended`, `room_end`, `room_make`, `room_pause` and 2 more); `mantle/bios/disks.c` (`call_disk`, `cd_floppy`, `cd_start_look`, `drive_number` and 1 more); `mantle/chips/chips.c` (`beats_told`, `chip_put`, `lines_told`, `ticks` and 1 more); `mantle/bios/screen.c` (`bios_says`, `call_screen`, `screen_empty`, `screen_new`); `mantle/keeping/notebook.c` (`note_`, `noted`, `write_part`, `write_room`); and 19 other scripts
- **Used by:** `mantle/making/room.c` (`bios_again`, `bios_called`); `mantle/start.c` (`disk_test`, `memory_words`); `mantle/trials/tries.c` (`bios_switch_on`, `bios_there`); `mantle/walls/wishes.c` (`bios_start`, `bios_switch_on`); `mantle/drives/disk.c` (`disk_linux`); `mantle/making/lie.c` (`bios_there`); `mantle/making/run.c` (`bios_again`); `mantle/trials/link.c` (`disk_start`); `mantle/trials/measure.c` (`disk_start`); and 1 other scripts
- **On the pendrive:** `mantle\linux.bin`
- **It keeps:** `bios_line`; `starter`; `room_wants` (so much memory (0 = 64 MB))

| Piece | Line | What it does |
|---|---|---|
| `rom_bytes` | 7 | what lies at the place of call n: VMCALL and "back" (cf). For the lines of the interrupt chip also "done" to the chip (20 into port 20, or a0). Call 8 also calls 1c, for programs. |
| `bios_switch_on` | 15 | the BIOS's pieces into the memory, and the processor as it is when a PC is switched on. |
| `bios_first_sector` | 34 | fetch the start of the disk, and go there. If there's nothing to start, say so and rest. |
| `bios_start` | 59 | the room's first order has led here. Wake the parts, as every BIOS does. |
| `bios_again` | 94 | the room wants to restart (or fell over its own mistakes, and a real PC restarts then too). 0 = it isn't that kind of room. |
| `page_says` | 111 | may the room itself write or read here, as its own tree of pages has it? |
| `page_missing` | 138 | are these n bytes all there, and may they be written? 1 = no, and the room was told. Then nothing else is done, and the same order comes again. |
| `big_needs` | 149 | how many bytes does this call for big pictures write to es:di? |
| `bios_called` | 158 | the room gave the order VMCALL. Was that one of the BIOS's pieces? Then do it. 0 = no, it was somewhere else. |
| `disk_linux` | 212 | a Linux is started without a start block: its core is put into memory right away. |
| `bios_there` | 233 | the BIOS into the room that is there, without a disk to start from. |
| `memory_words` | 237 | the words "memory 256" behind a disk's name: a room with 256 MB. They're taken off the name. |
| `disk_start` | 247 | make a room for this disk, and start it. |
| `disk_test` | 266 | start this disk, look for so many seconds, and show the screen. With Linux on it: until Linux says that it's up; then type something, save, go back, and restart. |

## `mantle/bios/disks.c`

the BIOS of a room: its disks, and starting from a CD

*It belongs to mantle/bios/tools.c, which says what all of it is about.*

- **In:** Mantle, Danger
- **It uses:** `mantle/bios/tools.c` (`ah`, `ah_put`, `al`, `al_put` and 12 more); `mantle/drives/disk.c` (`disk_`, `drive_`, `drive_in`, `drive_one` and 3 more); `golem/tools.c` (`copy`, `get16`, `get32`, `same_bytes`); `mantle/making/room.c` (`nowhere`, `room_place`); `mantle/walls/may.c` (`may_not_write`); `mantle/walls/memory.c` (`ram`)
- **Used by:** `mantle/bios/bios.c` (`call_disk`, `cd_floppy`, `cd_start_look`, `drive_number` and 1 more); `mantle/keeping/load.c` (`cd_floppy`); `mantle/walls/wishes.c` (`drive_number`)
- **It keeps:** `cd_first`, `cd_many`, `cd_to`, `cd_how`

| Piece | Line | What it does |
|---|---|---|
| `heads` | 9 | how many heads this disk has, by the old way of counting. |
| `per_ring` | 11 | how many sectors one ring of this disk has. |
| `rings` | 21 | how many rings. |
| `drive_number` | 29 | the number of the disk that the room starts from: 0 for a floppy, 128 for a hard disk. |
| `drive_hard` | 32 | is this one a hard disk? |
| `hard_disks` | 34 | how many hard disks it has. |
| `drive_called` | 37 | which of our disks is meant by this number? |
| `disk_moves` | 47 | sectors between the disk and the room's memory. 0 = there are no such sectors, or no such memory. |
| `disk_answers` | 65 | the call is done: 0 = good, 1 = no such call, 4 = no such sector. |
| `cd_start_list` | 72 | where the list of what can be started lies on this CD. 0 = nothing on it starts. |
| `cd_start_look` | 87 | can the CD be started, and does its start fit where it wants to go? |
| `cd_floppy` | 94 | the old way: the floppy's picture becomes the room's floppy. (A copy: what's written on it stays in the room.) 0 = it isn't that kind of CD, or the place is taken. |
| `call_cd` | 104 | the calls for the CD. All in the new way, with 2048 bytes for a sector. |
| `call_disk` | 139 | call 0x13: read, write and ask about disks. |

## `mantle/bios/keys.c`

the BIOS of a room: keys, the mouse, and the time

*It belongs to mantle/bios/tools.c, which says what all of it is about.*

- **In:** Mantle, Danger
- **It uses:** `mantle/bios/tools.c` (`ah`, `ah_put`, `al`, `al_put` and 12 more); `mantle/chips/mouse.c` (`mouse_`, `mouse_put`, `mouse_take`); `golem/tools.c` (`get64`, `put64`); `mantle/chips/pci.c` (`pci_in`, `pci_out`); `mantle/keeping/notebook.c` (`note_`, `noted`); `mantle/view/screen.c` (`plain_keys`, `shift_keys`); `mantle/chips/calendar.c` (`clock_says`); `mantle/chips/parts.c` (`key_take`)
- **Used by:** `mantle/bios/bios.c` (`beats_today_put`, `call_beat`, `call_clock`, `call_key_came` and 3 more); `mantle/trials/tries.c` (`call_key_came`, `ring_next`, `ring_spot`)

| Piece | Line | What it does |
|---|---|---|
| `ring_spot` | 7 | where the ring keeps its two hands: where the next letter goes in, and where it comes out. |
| `ring_next` | 9 | the next place in the ring of keys that wait. |
| `ring_put` | 11 | put a key there. If the ring is full, it's lost, as on a real PC. |
| `hold_key` | 18 | note that Shift, Ctrl or Alt goes down or up. |
| `is_abc` | 20 | is it a letter? |
| `call_key_came` | 22 | the keyboard pulled its plug: turn the number of the key into a letter, and put both into the ring. |
| `call_keys` | 54 | the BIOS's part for keys (call 16): give the next key, look for one, or say which of Shift and Ctrl are held. |
| `call_mouse_came` | 72 | carry the mouse's message to the program that waits for it. |
| `beats_today` | 84 | how many beats since midnight. |
| `beats_today_put` | 86 | the clock's beats since midnight. |
| `call_beat` | 88 | 18 times a second: one beat more. At midnight it begins again. |
| `call_parts` | 93 | b1 in ah: the list of parts (mantle/chips/pci.c), asked for through the BIOS. ReactOS's and Windows' own starters look here whether there is such a list at all, and leave a note for the system. Without it, the system never looks for the newer parts. (bx: |
| `from_two` | 128 | two digits in one byte, as a number. |
| `call_clock` | 130 | call 0x1a: time and date. |

## `mantle/bios/pc.c`

the BIOS of a room: how much memory there is, and questions about the PC

*It belongs to mantle/bios/tools.c, which says what all of it is about.*

- **In:** Mantle, Danger
- **It uses:** `mantle/bios/tools.c` (`ah`, `ah_put`, `al`, `al_put` and 8 more); `mantle/chips/mouse.c` (`mouse_`, `mouse_bios`, `mouse_put`); `mantle/chips/chips.c` (`is_over`, `room_ticks`); `mantle/walls/memory.c` (`ram_in`, `ram_out`); `golem/tools.c` (`put64`); `mantle/drives/disk.c` (`disk_`); `mantle/keeping/notebook.c` (`noted`)
- **Used by:** `mantle/bios/bios.c` (`call_pc`)
- **It keeps:** `memory_from`, `memory_long`, `memory_kind`

| Piece | Line | What it does |
|---|---|---|
| `memory_row` | 7 | one line of the list of memory: from where, how much, and whether it's free. |
| `list_place` | 16 | in call 87's list a place is written in three pieces. |
| `call_pc` | 18 | the BIOS's part about the PC itself (call 15): how much memory, copying, waiting, the mouse. |

## `mantle/bios/screen.c`

the BIOS of a room: the screen

*It belongs to mantle/bios/tools.c, which says what all of it is about.*

- **In:** Mantle, Danger
- **It uses:** `mantle/bios/tools.c` (`ah`, `al`, `al_put`, `cursor_shows` and 15 more); `mantle/view/card.c` (`card`, `card_big`, `card_big_put`, `picture_big_at` and 2 more); `mantle/view/modes.c` (`big_mode`, `paint`, `picture_big`, `picture_mode`); `mantle/view/letters.c` (`letter_draw`, `letters_step`, `letters_up`); `mantle/view/paint.c` (`picture_look`, `picture_place`); `mantle/keeping/notebook.c` (`noted`)
- **Used by:** `mantle/bios/bios.c` (`bios_says`, `call_screen`, `screen_empty`, `screen_new`); `mantle/view/letters.c` (`dot_there`)

| Piece | Line | What it does |
|---|---|---|
| `slide` | 5 | move a piece of the screen up (or down) by n lines; what comes free gets this colour. n = 0: empty all of it. |
| `screen_empty` | 22 | wipe all eight pages. |
| `tell_letter` | 24 | write a letter where the cursor is, and go on. 13, 10, 8 and 7 mean: to the left, one down, one back, ring. |
| `bios_says` | 46 | the BIOS itself writes a text. |
| `screen_new` | 48 | the screen as it is after switching on: 80 letters in 25 lines. |
| `dot_there` | 57 | one dot of the picture, read or written by the BIOS: slow, but some programs do it. |
| `screen_mode` | 82 | letters or pictures, whatever the program asks for. "keep" = don't wipe what is there. |
| `call_paint` | 93 | the paint box: which colours the room mixes. |
| `call_big` | 115 | the calls for big pictures. |
| `call_screen` | 219 | call 0x10: everything a program can ask about the screen. |

## `mantle/bios/tools.c`

the BIOS of a room: its small tools

*It goes on in mantle/bios/screen.c, mantle/bios/disks.c, mantle/bios/pc.c, mantle/bios/keys.c, mantle/bios/bios.c.*

Golem is the room's BIOS

When you switch a PC on, the processor behaves as in 1978: 16 bits, one megabyte. Its very first order is always at the same place, ffff0, and there lies the BIOS. That wakes the parts, says a line or two, fetches the first sector of the disk to the place 7c00, and jumps there. From then on it's the disk's turn. But the BIOS stays, as a servant: "write a letter", "read that sector", "how much memory is there?". A program asks with the order INT and a number, with its wishes in its boxes.

In a room, GOLEM ITSELF is that servant. In the room's memory there's only a row of tiny pieces, one for each of the 256 numbers, at fe000: each is the order VMCALL ("call the one who made this room"), and then "back to the program". The order stops the room, Mantle does what was asked, and the room goes on. From any other place this order is a mistake, as on a PC without rooms.

EVERY PLACE THE ROOM NAMES IS LOOKED AT FIRST: peek and poke only ever touch the room's own memory. If it names a place outside, it reads ones, and what it writes is lost.

Which kind of room it is, is in its note: 2 = one with this BIOS.

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`fill`, `get64`, `put64`); `mantle/keeping/notebook.c` (`note_`, `noted`); `mantle/making/room.c` (`nowhere`, `room_place`); `mantle/walls/memory.c` (`ram`)
- **Used by:** `mantle/bios/screen.c` (`ah`, `al`, `al_put`, `cursor_shows` and 15 more); `mantle/bios/disks.c` (`ah`, `ah_put`, `al`, `al_put` and 12 more); `mantle/bios/keys.c` (`ah`, `ah_put`, `al`, `al_put` and 12 more); `mantle/bios/pc.c` (`ah`, `ah_put`, `al`, `al_put` and 8 more); `mantle/bios/bios.c` (`ah`, `ah_put`, `al`, `low` and 7 more); `mantle/trials/tries.c` (`pad2`); `mantle/walls/wishes.c` (`part_real`)
- **It keeps:** `nothing_`

| Piece | Line | What it does |
|---|---|---|
| `spot` | 28 | our place for a place of the room. 0 = it isn't in its memory. |
| `peek1` | 38 | read one byte of the room's memory. |
| `peek2` | 40 | two bytes. |
| `peek4` | 42 | four bytes. |
| `poke1` | 44 | write one byte into the room's memory. |
| `poke2` | 46 | two bytes. |
| `poke4` | 48 | four bytes. |
| `pad1` | 51 | one byte of these notes. |
| `pad2` | 53 | two bytes of the pad, the place at 0x400 where a BIOS writes its notes. |
| `pad_put1` | 55 | write one byte there. |
| `pad_put2` | 57 | write two. |
| `low` | 61 | the lower 16 bits of a box. |
| `low_put` | 63 | write only the low 16 bits of a register. The rest stays as it is. |
| `box32` | 65 | the low 32 bits of a register. |
| `ah` | 67 | the upper half of AX: there stands what a program wants from the BIOS. |
| `al` | 69 | the lower half. |
| `ah_put` | 71 | write the upper half. |
| `al_put` | 73 | write the lower half. |
| `part_at` | 75 | where a segment begins in memory. |
| `place_in` | 77 | a place that is given as segment and distance. |
| `flag` | 81 | set one of the flags that the room's program will see when it goes on. |
| `went_wrong` | 88 | the carry flag says whether a call went wrong. |
| `part_real` | 91 | in this old way of working, a memory part begins at 16 times its number. |
| `page_place` | 95 | where the letters of a page of the screen lie. |
| `screen_number` | 97 | write one of the screen chip's numbers. |
| `cursor_shows` | 99 | put the cursor of the screen chip where the pad says. |
