# The map: `mantle/making/`

True for: Golem 77, Lantern 64, Needle 48, Eye 29, Spider 22, Mantle 30

Made by `builder/guides.py` out of the code. Don't change it here.
9 scripts, 90 pieces.

## `mantle/making/danger.c`

the start of danger mode, and the line where you type

The PC's firmware starts this program from its own pendrive, as it starts Golem from the other one. Before anything else it looks, and if one of these isn't right, no room starts:

```
  1. Is the program itself as it was built? (Its fingerprint, at its end. That finds damage. A program that was changed on purpose could lie about it: so make the pendrive new now and then.)
  2. Is there anything of yours on ANY disk that the firmware can read: your token, a Wi-Fi password, everyday Golem? Then that pendrive must come out first. It's looked at again before each room.
```

Then all free memory is written over with zeros, because memory can keep things for a while: at the start, and before it switches off.

WHAT IT CAN'T DO: take the disk inside the PC away. No room has a way to it. But if a program found a hole in the walls, the disk would be there. So it says so, each time. NO REAL VIRUS HERE EITHER, until the list is done and he says so (VIRUS_ROOM_OPEN in mantle/walls/may.c). Harmless rooms work.

- **In:** Danger
- **It uses:** `golem/tools.c` (`add`, `alarm_clock`, `ask`, `fill` and 9 more); `golem/screen.c` (`color`, `key`, `page_begin`, `pause` and 5 more); `golem/files.c` (`delete`, `exists`, `files_start`, `make_folder` and 1 more); `mantle/begin.c` (`all_back`, `note_trying`, `number_in`, `quiet_look`); `mantle/walls/may.c` (`may_command`, `may_disk`, `may_virus`); `mantle/walls/rights.c` (`may_list`, `may_read`, `may_row`); `mantle/keeping/saves.c` (`save_words`, `saves_show`); `golem/ears.c` (`ear_text`); `mantle/chips/chips.c` (`ticks`); and 8 other scripts
- **On the pendrive:** `EFI\BOOT\BOOTX64.EFI`, `golem\token-wifi.txt`, `mantle\disks`, `mantle\rooms`, `mantle\trying`, `needle\newest.efi`, `token.txt`
- **It keeps:** `danger_disks` (how many other disks (or parts of disks) the firmware can read)

| Piece | Line | What it does |
|---|---|---|
| `danger_name` | 16 | name i of files that may not be on a danger pendrive. |
| `danger_on` | 27 | is one of those files on the disk whose top folder this is? open looks at "root", so for a moment that is this folder. |
| `danger_wake` | 35 | the firmware only wakes the parts of the PC that it needs to start. So another pendrive can be plugged in, and its list of disks doesn't have it. (Found by test/danger.py.) So: wake everything. |
| `danger_clean` | 43 | look at every disk. 1 = nothing of yours is there. It only reads. |
| `danger_whole` | 65 | is this program as it was built? The last 32 bytes: GOLEMEND, two sizes, and the fingerprint of everything before it (golem/code/programs.c). |
| `danger_wipe` | 74 | zeros over all memory that nobody uses. Big pieces first, then smaller ones; each one is kept until the end, so the next is another. The answer: how many MB. |
| `danger_help` | 86 | the words of danger mode. |
| `danger_rooms` | 99 | which rooms are there. |
| `danger_room` | 109 | into a room. "waits" is the note of the one that waits (0 = none). The answer is the new one. |
| `danger_start` | 121 | into the room with this name: where it was, or from its disk. |
| `danger_walls` | 140 | so many rooms with nasty random programs (200 if you say no number), and a quarter as many damaged saves: do the walls hold on this PC? |
| `danger_off` | 150 | wipe all memory, and switch off. Between Golem and danger mode nothing should be left in it. |
| `efi_main` | 161 | danger mode begins here. It starts from a pendrive of its own, without Golem: only rooms, no internet, and nothing of yours. |

## `mantle/making/first.c`

the first rooms: hello, the wall, the freeze guard

Two tiny programs that run inside a room, written as the processor reads them. They know nothing about Mantle: they would do the same on a real PC.

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`ask`, `copy`, `get16`, `get32` and 3 more); `golem/screen.c` (`show`, `show_hex`, `show_line`, `show_n` and 1 more); `mantle/making/run.c` (`how_it_ended`, `room_end`, `room_make`, `room_run`); `mantle/chips/look.c` (`bad`, `good`); `mantle/chips/chips.c` (`ticks`)
- **Used by:** `mantle/start.c` (`first_room`, `second_room`)
- **It keeps:** `first_program`; `hang_program`

| Piece | Line | What it does |
|---|---|---|
| `first_words` | 21 | what the first room says. |
| `second_words` | 23 | what it says after it was caught. |
| `say_room` | 29 | what the room said, line by line. |
| `first_room` | 41 | hello, and the wall. 1 = all went as it should. |
| `second_room` | 87 | the freeze guard. |

## `mantle/making/go.c`

into a room by its name: go on where it was, or start it

MANTLE OF LIES in Lantern's menu, and danger mode, only know rooms by their names. What happens then:

```
  the room waits in memory             go on, at once
  it has a last moment                 bring it back from the pendrive (mantle/keeping/last.c), and go on
  neither                              switch it on: it starts from its disk
  another room waits                   only one can. So first it must be said what happens with that one: "save" (its last moment stays on
                                       the pendrive) or "throw" (it's as if somebody pulled its plug)
The words:  mantle room go             the room that waits, or the one you were in last
            mantle room go NAME        mantle room go save NAME, go throw NAME: and that happens with the other one
            mantle room keep           write the last moment of the room that waits
            mantle room throw NAME     away with its last moment: the next time it starts from its disk
            mantle room give FILE      a file for the room that waits, on its CD (mantle/drives/given.c)
```

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`add`, `add_number`, `copy`, `get64` and 6 more); `mantle/walls/may.c` (`may_again`, `may_disk`, `may_memory`, `may_name` and 2 more); `mantle/keeping/swap.c` (`keep_room`, `last_delete`, `last_head`, `last_mend` and 1 more); `mantle/walls/rights.c` (`may_default`, `may_list`, `may_read`, `may_row` and 1 more); `golem/screen.c` (`show`, `show_line`); `mantle/keeping/note.c` (`note_find`, `note_wipe`); `mantle/view/typing.c` (`room_end_waiting`, `room_session`); `golem/files.c` (`exists`); `mantle/drives/back.c` (`disk_new`); and 5 other scripts
- **Used by:** `mantle/start.c` (`go_room`, `go_words`); `mantle/making/danger.c` (`go_words`)

| Piece | Line | What it does |
|---|---|---|
| `go_newest` | 16 | the room with the newest last moment. 0 = there's none. |
| `go_away` | 28 | the room that waits makes room for another one. how: 1 = saved, 2 = thrown away. The answer is what waits then: 0 = nothing. |
| `go_disk` | 44 | its own disk isn't there yet, and its settings say how big it shall be: make it. The first name that ends in .img is the one. |
| `go_start` | 53 | switch this room on. The answer: the room that waits afterwards. |
| `go_room` | 69 | into a room. w: the words behind "go". |
| `go_throw` | 92 | throw away the last moment of a room, whether it waits or not. What it wrote onto a disk that stays goes into the disk, as if somebody had pulled the plug: so it must be brought back for that. |
| `go_words` | 111 | is it one of these words? Then do it. The answer: 1 = yes, and "to" is the room that waits then. |

## `mantle/making/golem.c`

rooms with a UEFI: Golem in a room, on a disk made for it

*It belongs to mantle/making/uefi.c, which says what all of it is about.*

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`add`, `alarm_clock`, `copy`, `fill` and 8 more); `mantle/drives/disk.c` (`disk_changed`, `disk_put`, `disks_put`, `disks_show` and 3 more); `golem/files.c` (`close`, `exists`, `next_in`, `open` and 1 more); `golem/screen.c` (`show`, `show_hex`, `show_line`, `show_n` and 1 more); `mantle/making/run.c` (`how_it_ended`, `room_end`, `room_make`, `room_run`); `mantle/chips/chips.c` (`ticks`, `watch_start`); `mantle/view/card.c` (`card_big`, `picture_kind`); `mantle/chips/extra.c` (`extra`); `mantle/drives/shared.c` (`shared_plug`); and 3 other scripts
- **Used by:** `mantle/drives/disk.c` (`disk_golem`); `mantle/start.c` (`uefi_test`); `mantle/view/typing.c` (`uefi_start`)
- **On the pendrive:** `EFI\BOOT\BOOTX64.EFI`, `golem\newest.efi`, `mantle\ovmf.fd`
- **It keeps:** `fat_at`, `fat_next` (where the disk lies in our memory; the next free piece); `fat_count`

| Piece | Line | What it does |
|---|---|---|
| `fat_place` | 17 | where sector n of the disk that is being made lies. |
| `fat_take` | 19 | so many pieces in a row, and their lines in both lists. 0 = the disk is full. |
| `fat_name` | 32 | a line in a folder, with the long name in front of it. The short one is only a number (G0000012), because nobody looks at it; but the names on the way to the start must be right in both ways. |
| `fat_folder` | 66 | make a new folder in the disk that Mantle writes. |
| `fat_file` | 76 | copy a file of the pendrive. 0 = it isn't there, or doesn't fit. |
| `golem_folder` | 87 | the folders on the disk of a Golem inside a room. |
| `golem_has_code` | 100 | is there a script right in this folder? (Others, such as reports and saves, stay where they are.) |
| `golem_tree` | 109 | everything in this folder of the pendrive that belongs along, and in the folders inside it. (First the files. Then one folder after the other, and each time from the beginning: so never more than one is open.) no_new: 1 = without its newest.efi: |
| `golem_disk` | 135 | make a disk with this very Golem on it, so that Golem can run in a room of Golem. |
| `disk_golem` | 168 | the empty disk for it. A save has everything that was on it, so when one is loaded, this is all it needs. (It can't be made anew then: Golem on the pendrive may be a newer one by now.) |
| `uefi_start` | 171 | a new PC with a UEFI, and this disk in it. |
| `uefi_test` | 205 | start it without a screen, for so many seconds, and say how far it came. |

## `mantle/making/lie.c`

the lie: "you're a whole PC"

Some programs look first if they're in a pretend PC, and then behave well, or don't run at all. Here is a harmless program that asks what such programs ask (its source: mantle/lie/checker.asm), and says in words which questions would give us away. "mantle lie" runs it.

IT'S NEVER PERFECT. We can answer the usual questions well. But somebody who measures patiently always finds something: how long certain orders take, how the fast store behaves, or that this PC has parts from 1995 and a processor from 2016. The last lines of the test say what is known to be visible.

THE TIME. The question "what processor are you?" takes a real one about 150 ticks. Here it stops the room, wakes Mantle, and takes thousands. That is the most famous way to find out. So Mantle takes that time out of the room's own clock: before the room goes on, its count of ticks is set back by what the answer took. Only for these quick questions. All clocks of the room (its count of ticks, the metronome) are made from the same count, so they still agree with each other, and Linux notices nothing. Only the clock with the date runs by itself; a program that does nothing but ask would see that one run ahead.

What going in and out of a room costs can't be seen from here, as it lies between our two looks at the clock. But the shortest time a room ever ran is nearly only that. Of this an eighth is left in: if we took out too much, the room would see time run backwards, and that would be worse than any other answer.

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`copy`, `fill`, `get16`, `get32` and 2 more); `golem/screen.c` (`show`, `show_hex`, `show_line`, `show_number`); `mantle/chips/chips.c` (`chip`, `chip_put`, `ticks`, `watch_start`); `mantle/making/run.c` (`how_it_ended`, `room_end`, `room_make`, `room_run`); `mantle/chips/look.c` (`bad`, `good`, `line`); `mantle/keeping/notebook.c` (`note_`, `write_room`); `mantle/bios/bios.c` (`bios_there`)
- **Used by:** `mantle/making/room.c` (`lie_answers`, `lie_comes`, `lie_goes`); `mantle/making/run.c` (`lie_comes`, `lie_goes`); `mantle/drives/sweep.c` (`has_word`); `mantle/start.c` (`lie_test`); `mantle/walls/proof.c` (`lie_test`)
- **It keeps:** `lie_from`, `lie_until`, `lie_least`, `lie_hides`; `checker`; `lies_bad` (how many questions gave us away)

| Piece | Line | What it does |
|---|---|---|
| `lie_answers` | 24 | this was a quick question. |
| `lie_goes` | 27 | the room goes on. If it was stopped just to look at the processor, the time that took is hidden, so it can't tell from the clock that it isn't on a real PC. |
| `lie_comes` | 39 | the room was stopped: when? |
| `lie_line` | 86 | one line of the test: ok, or SEEN: this question would tell the room that it's a room. |
| `has_word` | 88 | does this piece of memory have this word in it? |
| `has_maker` | 95 | does this text name a pretend PC (QEMU, VirtualBox ...)? Such words must not be found in a room. |
| `checker_run` | 103 | a room with the checker in it. 1 = it got to its end; its answers lie in the room's memory. |
| `lie_test` | 110 | what does the checker see? 1 = the usual questions don't give us away. |

## `mantle/making/linux.c`

a small Linux in a room

Linux isn't ours, and nothing in it is changed: an "unopened package", mantle\linux.bin. How it was made, and where its source is: mantle/linux/make.sh in the repo.

In a real PC, the BIOS loads a little starter from the disk, and that loads Linux. Here Golem is the BIOS, so it does it itself. Linux's own handbook says what it wants:

```
  - itself at 1 MB. (The file begins with an old starter, which isn't needed. One byte in it says how long that is.)
  - a page of notes: how much memory there is and where, which screen, and which line of words it gets along
  - the processor in 32 bits, with a list of memory parts, and the place of that page in a box (rsi). Everything else Linux does itself, also the step to 64 bits
```

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`add`, `add_number`, `alarm_clock`, `copy` and 8 more); `mantle/making/run.c` (`how_it_ended`, `room_end`, `room_make`, `room_pause` and 2 more); `golem/screen.c` (`show`, `show_hex`, `show_line`, `show_n` and 1 more); `mantle/chips/chips.c` (`chip`, `room_ticks`, `ticks`, `watch_start`); `golem/files.c` (`delete`, `read_file`); `mantle/begin.c` (`on_screen`, `type_in`); `mantle/chips/look.c` (`bad`, `good`); `mantle/keeping/load.c` (`load_room`); `mantle/keeping/notebook.c` (`note_`); and 3 other scripts
- **Used by:** `mantle/bios/bios.c` (`linux_said`, `show_screen`); `mantle/trials/link.c` (`linux_said`, `show_screen`); `mantle/drives/disk.c` (`linux_words`); `mantle/making/golem.c` (`linux_said`); `mantle/start.c` (`linux_test`); `mantle/trials/measure.c` (`linux_said`); `mantle/view/typing.c` (`linux_start`); `mantle/walls/proof.c` (`show_screen`)
- **On the pendrive:** `mantle\linux.bin`
- **It keeps:** `words_`

| Piece | Line | What it does |
|---|---|---|
| `linux_words` | 16 | the words that Linux gets at its start: say everything through the serial port, and on the screen; don't look for a mouse; and so many thousand ticks are a second (it needn't measure). |
| `memory_line` | 24 | write one line of the list of memory that Linux gets. |
| `linux_start` | 30 | a new room with Linux in it. 0 = it didn't work, and it's said why. |
| `linux_said` | 63 | has it said this through the serial port? |
| `show_screen` | 72 | what stands on the room's screen, for a report. |
| `linux_test` | 85 | start it, type, save, type more, go back to the save, type again. No keys needed. |

## `mantle/making/room.c`

a room: why it stopped, and what it wanted

*It goes on in mantle/making/run.c.*

Running a room, and answering it

THE ROUND: go into the room. The processor runs its code until something needs an answer. Look why it stopped, answer, go in again.

The room's boxes (the processor's registers) lie in its note while it stands still (mantle/keeping/note.c), 8 bytes each:

```
  0 rax   8 rcx   16 rdx   24 rbx   40 rbp   48 rsi   56 rdi   64 r8 ... 120 r15   128 cr2   136 which kinds of big boxes (mantle/chips/numbers.c, big_rule)   144 1 = empty the processor's scratch places (mantle/keeping/fresh.c)   1024 the room's big boxes
```

- **In:** Mantle, Danger
- **It uses:** `mantle/chips/chips.c` (`beats`, `chip`, `chip_put`, `is_over` and 4 more); `mantle/chips/apic.c` (`apic_due`, `apic_holds`, `apic_rings`, `apic_told` and 2 more); `golem/tools.c` (`get32`, `get64`, `put32`, `put64`); `mantle/chips/numbers.c` (`kinds_told`, `number_says`, `number_told`, `switch_told`); `mantle/keeping/notebook.c` (`note_`, `noted`, `outside_over`, `what_says`); `mantle/chips/decode.c` (`decode_find`, `decode_no_page`, `not_there`); `mantle/chips/parts.c` (`port_in`, `port_out`, `processor_says`); `mantle/making/lie.c` (`lie_answers`, `lie_comes`, `lie_goes`); `mantle/bios/bios.c` (`bios_again`, `bios_called`); and 8 other scripts
- **Used by:** `mantle/making/run.c` (`answer_room`, `broken`, `tell_room`); `mantle/bios/disks.c` (`nowhere`, `room_place`); `mantle/bios/tools.c` (`nowhere`, `room_place`); `mantle/drives/carry.c` (`room_place`, `step_over`); `mantle/web/net.c` (`room_place`, `step_over`); `mantle/bios/bios.c` (`step_over`); `mantle/walls/broken.c` (`answer_room`)
- **It keeps:** `broken_row`, `broken_says`, `calls_nmi`; `stops_for` (how often a room stopped for which reason); `waits_for_it` (1 = the processor was asked); `plugs_last`; `holds_was`

| Piece | Line | What it does |
|---|---|---|
| `fault` | 14 | tell the room that its order was wrong, as a real processor does. 6 = "there's no such order", 13 = "you may not" (that one comes with a number, 0; but not while the processor is still as in 1981, with 16 bits). |
| `surprised` | 24 | the room made one of the two mistakes that Mantle tells it about itself (mantle/keeping/notebook.c says why). 17 = "that place isn't at a whole number"; 1 = "you wanted to be told at each step, or at this place". |
| `step_over` | 35 | the order that stopped it is done; go to the next one. (Some orders say "no interrupts during the next one". That was this one, so it's over. And a program that wants to be told at each step hears of this one too, as on a real PC.) |
| `nowhere` | 46 | that number. (Not an enum: GitHub's compiler cuts those off at 32 bits.) |
| `room_place` | 47 | a program in the room has a tree of pages of its own, like the wall's: what it calls place X may lie somewhere else in the room's memory. Follow the tree. nowhere() = there's nothing at X, or the tree leads out of the room. |
| `many_bytes` | 77 | "send all of this to a port", or fetch: one piece each time. The order is only over when the count is at 0. 0 = there's no memory where it points. |
| `broken` | 122 | the processor says that a part of the PC is broken (its handbook: machine check). It keeps notes about that in a few rows, one for each kind of part; the first one with something in it is kept here, to be said. Then its flag "I'm just telling" goes back to 0: |
| `answer_room` | 141 | the room stopped. Find out why, do what it wanted, and say whether it may go on. 0 = it's over. |
| `next_told` | 245 | which number would the processor be told now? NOBODY = none. (First the old chips, if their wire gets through; then the newer one: mantle/chips/apic.c.) |
| `take_told` | 258 | the room got its interrupt. |
| `tell_room` | 269 | before the room goes on: is there an interrupt for it, and may it be told now? |

## `mantle/making/run.c`

a room: running it, opening it, and closing it

*It belongs to mantle/making/room.c, which says what all of it is about.*

- **In:** Mantle, Danger
- **It uses:** `mantle/keeping/notebook.c` (`engine_start`, `engine_stop`, `note_`, `noted` and 5 more); `mantle/chips/chips.c` (`chip`, `chip_put`, `is_over`, `room_ticks` and 3 more); `golem/screen.c` (`key_now`, `pause`, `show`, `show_hex` and 2 more); `golem/tools.c` (`copy`, `get64`, `put16`, `put32` and 1 more); `mantle/chips/numbers.c` (`big_rule`, `fast_golem`, `fast_room`, `numbers_start`); `mantle/keeping/note.c` (`book_to_note`, `note_new`, `note_to_book`, `note_wipe`); `mantle/walls/memory.c` (`memory_take`, `memory_wipe`, `wall_start`, `wall_stop`); `mantle/making/room.c` (`answer_room`, `broken`, `tell_room`); `mantle/chips/apic.c` (`apic_next`, `beat_waits`); and 16 other scripts
- **Used by:** `mantle/bios/bios.c` (`how_it_ended`, `room_end`, `room_make`, `room_pause` and 2 more); `mantle/making/linux.c` (`how_it_ended`, `room_end`, `room_make`, `room_pause` and 2 more); `mantle/view/typing.c` (`how_it_ended`, `room_end`, `room_make`, `room_pause` and 2 more); `mantle/walls/proof.c` (`how_it_ended`, `room_end`, `room_make`, `room_pause` and 2 more); `mantle/start.c` (`how_it_ended`, `room_end`, `room_pause`, `room_run` and 1 more); `mantle/trials/tries.c` (`room_end`, `room_make`, `room_pause`, `room_run` and 1 more); `mantle/walls/wishes.c` (`room_end`, `room_make`, `room_pause`, `room_run` and 1 more); `mantle/making/first.c` (`how_it_ended`, `room_end`, `room_make`, `room_run`); `mantle/making/golem.c` (`how_it_ended`, `room_end`, `room_make`, `room_run`); and 9 other scripts
- **It keeps:** `rest_ticks` (how long it rested, for mantle/trials/measure.c); `with_screen` (1 = the room has a screen and keys now); `room_key` (the key of Mantle's own that ended it: Esc, F5, F9 or F10); `watch_in`; `room_lives` (1 = a room began, and hasn't ended (for Eye: mantle/keeping/heard.c))

| Piece | Line | What it does |
|---|---|---|
| `nap_` | 9 | how long until Mantle has to look again: a hundredth of a second, or until the next beat. But never no time at all: then the room would only be stopped, again and again, and get nothing done. |
| `rest_inside` | 26 | the room rests. Let the processor rest too, inside the room: it wakes when the timer runs out, or when the PC itself is interrupted. 0 = it can't be done now. |
| `room_run` | 46 | let it run, at most so many thousandths of a second (0 = no end). Esc stops it. |
| `watch_golem` | 85 | the boxes that watch a place in memory (mantle/chips/orders.c): the room's away, and Golem's back in. |
| `chips_go_on` | 93 | before the room runs (again): its time, and its own numbers, in. |
| `chips_stop` | 106 | the room waits: remember what the processor holds of it, and stop its time. |
| `room_make` | 115 | a new room: so much memory, and a small program at place 1000 (hex). |
| `room_wake` | 126 | a room that stands still (its note is there) can go on. |
| `room_pause` | 134 | the room waits. Everything of it stays in memory, and Golem goes on. |
| `room_end` | 144 | throw it away. |
| `how_it_ended` | 156 | why a room ended, in words. |

## `mantle/making/uefi.c`

rooms with a UEFI: its flash, its tables, its window

*It goes on in mantle/making/golem.c.*

A room with a UEFI, as every PC since about 2012 has one instead of the BIOS

Golem itself is started by a UEFI, and so are new Windows and Linux. In a room with a BIOS (mantle/bios/tools.c) none of them finds what it needs. The firmware in this room isn't ours: it's an "unopened package", OVMF, the free UEFI that others made for pretend PCs (mantle\ovmf.fd, 3.5 MB; where it comes from: mantle/uefi/SOURCE.txt). It is nothing but a program, and it runs inside the room, behind the same walls as everything else there.

WHAT IT WANTS, that a room with a BIOS doesn't have:

```
  - itself at the very top of the first 4 GB (ffc00000 to ffffffff), where a real PC has the chip with the firmware. The processor's first order comes from fffffff0. In a room that's extra memory
    (X_FLASH), so it's saved with the room. The room may write there: OVMF sees that it's no real chip, and keeps its settings in memory instead.
  - the board it knows: Intel's 440FX, a little older than ours. The same parts, other numbers, and the bridge and its friends sit at place 1 instead of 7 (mantle/chips/pci.c asks "is_uefi")
  - a picture card that it knows: the simple one of the pretend PC Bochs, a row of numbers behind the ports 1ce and 1cf: how wide, how high, how many bits, on
  - the timer inside the processor with 1000 million beats a second. It doesn't measure, it believes that (mantle/chips/apic.c)
  - to know how much memory there is: that stands in the clock's memory, as before (mantle/chips/parts.c)
```

```
  - the tables that describe the PC (ACPI, mantle/chips/power.c). Golem doesn't miss them, but Windows and Linux can't do without. In a pretend PC they come through a little window, ports 510 and 511: into 510 goes
    the number of what you want to know, and out of 511 come its bytes, one after the other ("fw_cfg")
```

"mantle golem": a room with Golem in it: a disk with a copy of Golem on it (never the token), and this UEFI. (NOTE_UEFI: 1 = this room has a UEFI. X_DOTS: the numbers of the picture card)

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`copy`, `fill`, `get16`, `get64` and 4 more); `mantle/keeping/notebook.c` (`note_`, `noted`, `wall_forget`, `write_part` and 1 more); `mantle/view/card.c` (`card_big`, `card_big_put`, `picture_wall`); `mantle/chips/chips.c` (`chip_put`); `mantle/chips/extra.c` (`extra`); `mantle/chips/plugs.c` (`plugs_start`); `mantle/walls/memory.c` (`wall_line`)
- **Used by:** `mantle/chips/plugs.c` (`uefi_has`, `uefi_in`, `uefi_out`, `uefi_wake`); `mantle/walls/tricks.c` (`is_uefi`, `uefi_tables`, `uefi_wake`); `mantle/bios/bios.c` (`is_uefi`, `uefi_switch_on`); `mantle/chips/apic.c` (`is_uefi`); `mantle/chips/parts.c` (`is_uefi`); `mantle/chips/pci.c` (`is_uefi`); `mantle/chips/steps.c` (`uefi_flash`); `mantle/making/golem.c` (`uefi_switch_on`); `mantle/view/card.c` (`is_uefi`); and 1 other scripts

| Piece | Line | What it does |
|---|---|---|
| `flash_at` | 27 | where the flash of this room lies. |
| `is_uefi` | 29 | does this room start the new way, with UEFI? |
| `uefi_flash` | 32 | where a place of that chip lies in our memory. 0 = it isn't one of them. |
| `dots_is` | 42 | one of these numbers of the picture card. |
| `dots_put` | 44 | write one of the numbers of the simple screen. |
| `uefi_has` | 49 | is this port one that only a room with a UEFI has? |
| `uefi_in` | 55 | the room reads the doors that only a UEFI room has. |
| `uefi_out` | 72 | and writes to them. |
| `step_put` | 110 | write one step of the list that tells the firmware how to put the tables together. |
| `tables_all` | 121 | how long all tables are together. |
| `uefi_tables` | 123 | our tables, written so that the room's own firmware can put them where it likes. |
| `big_first` | 149 | byte number i of a number, big end first. |
| `window_byte` | 151 | the firmware asks through a small window what this PC is like: how much memory, which files. |
| `window_in` | 173 | the next byte of that answer. |
| `window_out` | 180 | which answer it wants. |
| `uefi_wake` | 183 | the wall is new: show the room its firmware again. |
| `uefi_switch_on` | 194 | the processor as it is when a PC is switched on: 16 bits, and the first order at fffffff0. |
