# The map: `mantle/chips/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 32

Made by `builder/guides.py` out of the code. Don't change it here.
16 scripts, 242 pieces.

## `mantle/chips/apic.c`

the newer chip for lines and beats (APIC)

*It goes on in mantle/chips/power.c.*

APIC: the newer interrupt chip; and ACPI: the firmware's description of the PC, and the chip that switches it off

THE CHIP IN THE PROCESSOR (its name is local APIC). The old interrupt chips (mantle/chips/chips.c) know 16 lines. Newer processors have a chip of their own inside, which knows 256 numbers instead. A number arrives, and waits (asked); when nothing more important is going on, the processor is told, and works on it (busy); then the system says "done". It also has a timer of its own, a much finer one than the old metronome. A system talks to it as if it were memory, at the place fee00000. So the room stops there, and Mantle reads which order it was (mantle/chips/decode.c).

THE CHIP ON THE BOARD (IO-APIC), at fec00000. The parts pull its 24 lines, and for each line it has a note: under which number to tell the processor, or not at all. The parts of this room pull their lines as before (pull and holds, in mantle/chips/chips.c), and both chips hear it: the old one and the new one. The system covers the lines of the one it doesn't use.

ACPI: a system can't know which chips there are, on which lines, and how to switch off this board. So the firmware leaves tables in the memory, and a small program in a language of its own (its source is test/rooms/pc.asl). They lie at f0000. To the switch-off chip belong a few ports, from 600 on: what happened (the power button), what shall be told, off, and a clock of 3579545 beats a second.

Everything lies in the extra memory at X_APIC: one page exactly as the processor's handbook draws the chip's page; the numbers of mantle/keeping/notebook.c; and the board's chip on the third page. A room of the old kind (mantle linux, the first rooms) hasn't got any of this: has_apic says no.

- **In:** Mantle, Danger
- **It uses:** `mantle/chips/chips.c` (`chip`, `chip_put`, `is_over`, `room_ticks`); `golem/tools.c` (`get64`, `put32`, `put64`); `mantle/chips/steps.c` (`decode`, `decode_got`, `decode_next`); `mantle/keeping/notebook.c` (`own`, `own_put`); `mantle/chips/calendar.c` (`clock_shifted`); `mantle/chips/extra.c` (`extra`); `mantle/chips/numbers.c` (`place_bits`); `mantle/drives/disk.c` (`disk_`); `mantle/making/uefi.c` (`is_uefi`)
- **Used by:** `mantle/making/room.c` (`apic_due`, `apic_holds`, `apic_rings`, `apic_told` and 2 more); `mantle/chips/plugs.c` (`apic_outside`, `apic_place`, `board_place`, `has_apic`); `mantle/chips/numbers.c` (`apic_base_told`, `clock_moved`, `deadline_told`); `mantle/chips/power.c` (`apic_put`, `board_put`, `has_apic`); `mantle/chips/chips.c` (`beat_waits`, `board_pull`); `mantle/making/run.c` (`apic_next`, `beat_waits`); `mantle/chips/parts.c` (`has_apic`)
- **It keeps:** `newer_off` (1 = make rooms without all of this, as PCs were before 1996)

| Piece | Line | What it does |
|---|---|---|
| `has_apic` | 33 | does this room have the newer chip? Only rooms that start from a disk have it. |
| `apic_is` | 35 | read a place of the room's pretend APIC, the part that brings interrupts to the processor. |
| `apic_put` | 37 | write to it. |
| `board` | 39 | the same for the board of plugs (the IO-APIC), where disk, card and keys are plugged in. It keeps eight bytes for each. |
| `board_put` | 41 | write to that. |
| `bit_on` | 46 | set the mark for this number. |
| `bit_off` | 48 | take interrupt number n off one of the three long rows: asked for, busy, held. |
| `bit_is` | 53 | is it on that row? |
| `top_of` | 55 | the highest number on a row: high ones are more urgent. |
| `apic_awake` | 69 | has the room switched its APIC on? There are two switches, and both have to be on. |
| `apic_take` | 71 | a number arrives. "held": from a line that is held until it's looked after. |
| `old_lines` | 80 | do the old chips reach the processor? In a PC with both, their one wire goes through the new chip, which can cover it. |
| `class_up` | 89 | the bigger of two. |
| `apic_due` | 91 | which interrupt may come now? The highest one that was asked for, if nothing more urgent is busy. |
| `apic_holds` | 100 | held back only by cr8? Then the processor shall stop as soon as the room lowers it. |
| `apic_told` | 102 | the room got this one: from asked for to busy. |
| `apic_done` | 104 | the room says it's done with the most urgent one. If that plug is still pulled, it comes again. |
| `board_pull` | 115 | line n was pulled for a moment. |
| `board_looks` | 123 | which plugs were pulled or let go since the last time? |
| `beat_waits` | 137 | does an old beat of the clock still wait to be taken? Then no second one is asked for. |
| `board_says` | 143 | the room reads from the board: first it said which number, now it gets the answer. |
| `board_told` | 150 | the room writes to it. |
| `quartz_` | 165 | how fast this quartz beats, as the room was told. |
| `timer_way` | 167 | how the APIC's own clock runs: once, again and again, or until a fixed time. |
| `timer_split` | 169 | by how much its speed is divided. |
| `timer_long` | 171 | how many of the processor's ticks so many countings of the timer take. |
| `timer_begin` | 173 | the clock begins to count. |
| `timer_now` | 179 | how far it has counted down. |
| `deadline_told` | 188 | the room says at which tick it wants to be woken. |
| `apic_next` | 196 | when does the timer ring next? 0 = it doesn't. |
| `apic_rings` | 204 | has anything become due by now: a plug, or its clock? |
| `clock_moved` | 223 | the room changed the processor's count of ticks. Everything that waits for a certain count goes with it. (Only the timer's third way really means the count.) |
| `apic_forgets` | 235 | the whole chip is switched off: what was asked for, and what it was busy with, is gone. The held lines of the board may call again when it's back. |
| `apic_base_told` | 242 | the room wants to move its APIC, or switch it on or off. It may switch, but it always stays at the same place. |
| `apic_says` | 254 | the room reads one of the chip's lines. |
| `apic_writes` | 267 | a write of the room to one of the APIC's places. What this APIC doesn't have, is ignored. |
| `apic_place` | 299 | the room reached for the chip's page: which line is it, and did it read or write? |
| `board_place` | 301 | does this place belong to the board? |
| `apic_outside` | 304 | the room touched a place where no memory is: was it the APIC or the board? Then read the order it used, and do what it means. 1 = it was ours. |

## `mantle/chips/calendar.c`

the room's clock: what the room reads and writes there

*It belongs to mantle/chips/clock.c, which says what all of it is about.*

- **In:** Mantle, Danger
- **It uses:** `mantle/chips/clock.c` (`clk`, `clk_put`, `clock_apart`, `clock_beats` and 13 more); `mantle/chips/chips.c` (`pull`, `room_ticks`); `mantle/chips/parts.c` (`two_digits`); `mantle/walls/may.c` (`may_not_date`)
- **Used by:** `mantle/bios/bios.c` (`clock_reads`, `clock_says`); `mantle/chips/parts.c` (`clock_reads`, `clock_told`); `mantle/chips/plugs.c` (`clock_start`, `clock_wake`); `mantle/trials/tries.c` (`clock_reads`, `clock_says`); `mantle/bios/keys.c` (`clock_says`); `mantle/chips/apic.c` (`clock_shifted`)

| Piece | Line | What it does |
|---|---|---|
| `clock_shifted` | 5 | the room's time was moved: move the clock's plans with it. |
| `clock_place` | 12 | which of the parts of a time is this byte? 9 = none. |
| `clock_part` | 21 | year, month, day, hour, minute or second. |
| `clock_size` | 29 | how much memory there is: the battery keeps that too. The room can't change these. 256 = it isn't one of them. |
| `clock_says` | 45 | for Golem as the BIOS (mantle/bios/tools.c): always digits two and two, and 24 hours, however the room set the chip. |
| `clock_reads` | 47 | the room reads byte n of the clock. |
| `clock_holds` | 62 | put the time as it is now into the bytes, so that the room can change them. |
| `clock_lets_go` | 68 | the room had stopped the clock to set it. Now it goes on, from the new time. |
| `clock_told` | 77 | the room writes to it. |
| `clock_begins` | 110 | a new time from the PC, or the made-up one. |
| `clock_wake` | 118 | the room goes on after waiting. What would be nonsense by now is put right. |
| `clock_start` | 128 | a new room, or it's switched on again: then the time and the bytes stay (the battery), but it doesn't call any more. |

## `mantle/chips/chips.c`

the chips every room has: lines, beats, the serial door

*It goes on in mantle/chips/numbers.c.*

The chips that make a whole PC: interrupts, the metronome, the serial port, and the processor's own numbers

A system like Linux isn't content with memory and a screen. It wants to be told when something happens, and it wants to know how time goes by. In a PC, old chips do that:

```
  THE INTERRUPT CHIP (two of them, 8 lines each; their name is 8259). A part of the PC pulls a line: "look at me". The chip decides who goes first, and taps the processor
      on the shoulder. The system says "done" when it has looked. Line 0 is the metronome, 1 the keyboard, 4 the serial port. The second chip hangs on line 2 of the first.
  THE METRONOME (8254). It counts down 1193182 times a second from a number the system chose, pulls line 0, and begins again. Linux sets it to 100 beats a second.
  THE SERIAL PORT, with everything a driver looks for.
  THE PROCESSOR'S OWN NUMBERS (its handbook calls them MSRs): hundreds of settings, each with a number. A room gets the few it needs, and never touches one of Golem's.
```

THE ROOM'S OWN TIME: the processor counts its ticks. The room sees that count shifted, so that it began at 0 with the room, and stood still whenever the room did. So a room that waited, or came from a save, doesn't notice.

Everything a chip must remember lies in the room's note, from 1024 on (mantle/keeping/note.c), so it's saved with the room.

- **In:** Mantle, Danger
- **It uses:** `mantle/chips/apic.c` (`beat_waits`, `board_pull`); `golem/screen.c` (`pause`); `mantle/chips/orders.c` (`order`); `mantle/chips/parts.c` (`serial_say`); `mantle/keeping/notebook.c` (`what_says`)
- **Used by:** `mantle/chips/parts.c` (`beats_say`, `beats_told`, `chip`, `chip_put` and 7 more); `mantle/making/room.c` (`beats`, `chip`, `chip_put`, `is_over` and 4 more); `mantle/making/run.c` (`chip`, `chip_put`, `is_over`, `room_ticks` and 3 more); `mantle/bios/bios.c` (`beats_told`, `chip_put`, `lines_told`, `ticks` and 1 more); `mantle/chips/apic.c` (`chip`, `chip_put`, `is_over`, `room_ticks`); `mantle/chips/clock.c` (`is_over`, `pull`, `room_ticks`, `ticks`); `mantle/chips/mouse.c` (`chip`, `chip_put`, `pull`, `ticks`); `mantle/making/lie.c` (`chip`, `chip_put`, `ticks`, `watch_start`); `mantle/making/linux.c` (`chip`, `room_ticks`, `ticks`, `watch_start`); and 30 other scripts
- **It keeps:** `quartz_ms` (how many times the PC's quartz beats in it: the timer of the newer interrupt chip counts with it); `ticks_ms` (how many ticks in a thousandth of a second)

| Piece | Line | What it does |
|---|---|---|
| `chip` | 31 | read a number of a pretend chip. (All eight bytes at once: chip and chip_put are used thousands of times a second.) |
| `chip_put` | 33 | write one of the numbers that make up the room's chips. |
| `ticks` | 39 | how many ticks the processor has counted since it was switched on. |
| `watch_start` | 43 | how fast does the processor count? Measure it for a fiftieth of a second. Newer processors also say it themselves, exactly: a quartz of 19.2 or 24 or 25 million beats, times one number, divided by another. (Some don't say how fast the quartz is: |
| `is_over` | 63 | is it that time already? (A room can write any number into its count, also one that soon begins at 0 again. So it's the distance that counts, not which number is bigger.) |
| `room_ticks` | 65 | the room's own time. It stands still while the room waits. |
| `time_stops` | 67 | the room waits: remember what time it was. |
| `time_goes_on` | 69 | it goes on: from the same moment. |
| `pull` | 74 | a part pulls its line. The chip remembers it until the processor has been told. |
| `holds` | 77 | the newer parts don't pull shortly, they hold the line until they've been looked after (then: on = 0). So several of them can share one. |
| `line_first` | 85 | which line of this chip goes first? 8 = none. A line only gets through if it isn't covered, and nothing more important is being looked at. |
| `line_next` | 96 | which of the 16 goes first? 16 = none. |
| `line_take` | 103 | the processor takes interrupt n from the old chip for that. |
| `lines_told` | 113 | the system says something to a chip. Setting it up takes three or four steps; after that, one port is for "done", and the other for "cover these lines". |
| `lines_say` | 140 | what that chip answers when the room reads it. |
| `beat_ticks` | 153 | how many of the processor's ticks this many beats last. |
| `beat_counts` | 155 | so many ticks as beats of the old clock, which has 1193182 a second. |
| `beat_again` | 157 | does this beat begin again by itself? |
| `beat_start` | 159 | one of its counters begins. |
| `beat_now` | 166 | where the counter is now. |
| `beat_out` | 173 | is this counter's wire up? |
| `beats` | 186 | has the first one run out? Then pull line 0. If the room missed many beats (it had to wait for something of Golem's), it gets some of them, one after the other. |
| `beat_place` | 198 | which counter is meant? |
| `beat_keep` | 200 | "remember where you are now, I'll read it slowly". |
| `beat_stand_at` | 209 | where the answer of this counter waits. 0 there = none. |
| `beat_stand` | 211 | put the answer there (256 = there is one). Asked twice, the first answer stays. |
| `beats_told` | 218 | the room sets a counter. |
| `beats_say` | 241 | the room reads one. |
| `gate_told` | 253 | the room writes to port 61. |
| `gate_says` | 259 | door 0x61: is the beeper on, and has its counter run out? |
| `serial` | 266 | one of the numbers this port remembers. |
| `serial_empty` | 268 | the letter is gone, and the serial port tells the room that it can take the next one. |
| `serial_told` | 270 | the room writes to its serial line. What it says there can be read in a test. |
| `serial_says` | 295 | the room reads from it. Nobody ever says anything. |

## `mantle/chips/clock.c`

the room's clock: what time it is, and what it plans

*It goes on in mantle/chips/calendar.c.*

The clock chip: the date, an alarm, and a beat of its own

Every PC has a small chip with a battery (its name is MC146818, or "the RTC"). It knows the time while the PC is off, and keeps 128 bytes. A program puts into port 70 which byte it wants, and reads or writes it at port 71:

```
  0, 2, 4    seconds, minutes, hours      6 the day of the week (1 = Sunday)      7, 8, 9, 50  day, month, year, and the hundreds of the year      1, 3, 5  the alarm: seconds, minutes, hours (c0 and more = "any")
  10 (A)     how fast it beats (the lowest four bits), and "I'm just changing the time, wait" (128)
  11 (B)     what it shall tell: 64 each beat, 32 the alarm, 16 each second. 128 = "stand still, I'm setting you". 4 = plain numbers instead of digits two and two. 2 = 24 hours, not twice 12
  12 (C)     what happened: the same three bits, and 128 = "that's why I called". Reading it empties it. Until then the chip doesn't call again
  13 (D)     128 = the battery is good
```

It calls on line 8. Older Windows gets its time from its beat.

THE ROOM NEVER CHANGES THE PC'S CLOCK. If it sets the time, only the difference is remembered. Its seconds are counted with the room's own ticks; once a minute, and after it stood still, Mantle looks at the PC's clock whether that's still right. A room that may not know the date ("hide the date") never gets anything from the PC's clock: its time began on 1 January 2020.

Everything lies in the extra memory at X_CLOCK, so it's saved with the room. A save could have been written by hand: so no number from there is used as a place, and none makes a loop long.

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`ask`, `fill`, `get16`, `get64` and 1 more); `mantle/chips/chips.c` (`is_over`, `pull`, `room_ticks`, `ticks`); `mantle/chips/extra.c` (`extra`); `mantle/chips/parts.c` (`two_digits`); `mantle/walls/may.c` (`may_not_date`)
- **Used by:** `mantle/chips/calendar.c` (`clk`, `clk_put`, `clock_apart`, `clock_beats` and 13 more); `mantle/chips/plugs.c` (`clock_beat`); `mantle/making/room.c` (`clock_rings`)
- **It keeps:** `clock_due` (when the chip wants to do something next, in the room's ticks. 0 = nothing to wait for); `clock_looked` (when Mantle last looked at the PC's clock); `clock_is` (seconds, minutes, hours, day, month, year, day of the week)

| Piece | Line | What it does |
|---|---|---|
| `clk` | 25 | one of the numbers the clock remembers. |
| `clk_put` | 27 | write one of the clock's numbers. |
| `clock_byte` | 29 | a byte that is kept with the battery. |
| `clock_byte_put` | 31 | write it. |
| `clock_second` | 35 | how many ticks a second has (never 0: others divide by it) |
| `clock_leap` | 39 | has this year a 29th of February? |
| `clock_month` | 41 | how many days this month has. |
| `clock_apart` | 49 | take a number of seconds since 1 January 2000 apart into clock_is. |
| `clock_together` | 65 | a date and a time as one number of seconds. (A date that doesn't exist becomes one that does.) |
| `clock_real` | 76 | what the PC's own clock says. 0 = the room may not know, or the PC has no clock that says something sensible. |
| `clock_calls` | 88 | does it hold line 8 now? |
| `clock_happened` | 90 | a second, a beat or the alarm: note it, and pull the plug if the room wants to know. |
| `clock_one` | 97 | how many ticks between two beats. 0 = it doesn't beat. (32768 a second, halved again and again; the two fastest are strange, that's how the chip is.) |
| `clock_plan` | 106 | when must Mantle look here again? As long as the room hasn't read what happened, there's nothing to wait for: so a fast beat never comes faster than the room listens. |
| `clock_plain` | 116 | digits as the room wants them back into a number. |
| `clock_digits` | 127 | a number as this clock is set to say it: two digits in one byte or not, 12 hours or 24. |
| `clock_passed` | 136 | so many seconds went by, and now it's this time. Did the alarm's time lie in between? (At most a day is looked |
| `clock_goes` | 156 | whole seconds that went by, from the ticks into the time. |
| `clock_compare` | 164 | is it still what the PC's clock says? A second more or less doesn't matter. |
| `clock_now` | 174 | the room's date and time, in seconds. |
| `clock_beats` | 177 | the beat. If the room missed some, it gets them one after the other, 50 at most, as with the metronome. If it doesn't want to be told, nobody waits: only "there was one" is remembered. |
| `clock_rings` | 187 | something is due: go on, and work out what comes next. |
| `clock_beat` | 190 | a thousand times a second. |

## `mantle/chips/decode.c`

reading the room's orders: finding them, and the place they mean

*It goes on in mantle/chips/steps.c.*

Reading one order of the room, and doing it in its place

Most of the room's memory is real memory: the processor reads and writes it at full speed, and Mantle hears nothing. But some places aren't memory at all, they are switches of a part: a write there DOES something. (The picture card's memory in its old picture modes, or the switches of the newer interrupt chip.) At such a place the wall has no page. The processor stops the room, and says WHERE it reached; but it doesn't say WHAT it wanted to write, or into which box the answer belongs. So Mantle has to read the order itself, byte by byte, as the processor does. That's this script.

It knows the orders that programs use for such places: moving (mov, movzx, movsx, xchg), counting and comparing (add, or, adc, sbb, and, sub, xor, cmp, test, inc, dec, not, neg), and the ones for whole rows (stos, movs, lods, scas, also repeated). With 16, 32 and 64 bits. It doesn't know the ones with the big boxes (SSE).

HOW A PART USES IT, when the room reached for the part's places "first" to "last" (last is the first place behind them):

```
    if (!decode(first, last)) ...                       it's an order I don't know: do something else about it
    while (1) {
        if (decode_reads) decode_got(WHAT LIES AT decode_from);         decode_size bytes: 1, 2, 4 or 8
        if (decode_writes) WRITE decode_value TO decode_to;             (first the reading, then the writing: some orders do both)
        if (!decode_next()) break;                      the rest of a row, or: done, and the room goes on behind the order
    }
```

decode_from and decode_to are places of the room, as the part knows them; at least the first byte is between "first" and "last". The part must look at the others itself.

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`get32`, `get64`, `put64`); `mantle/keeping/notebook.c` (`note_`, `noted`); `mantle/walls/memory.c` (`ram`)
- **Used by:** `mantle/chips/steps.c` (`decode_byte`, `decode_find`, `decode_get`, `decode_line` and 11 more); `mantle/making/room.c` (`decode_find`, `decode_no_page`, `not_there`)
- **It keeps:** `decode_reads`, `decode_writes`, `decode_from`, `decode_to`, `decode_size`, `decode_value` (what a part needs to know); `decode_kind`; `decode_how` (which counting: 0 add 1 or 2 adc 3 sbb 4 and 5 sub 6 xor 7 cmp 8 test 9 inc 10 dec 11 not 12 neg); `decode_box`, `decode_box_size`, `decode_with`, `decode_signed`; `decode_first`, `decode_last` (the part's places); `decode_bits`, `decode_rex`, `decode_wide`, `decode_again`; `decode_seg` (which memory part it reads from); `decode_bytes`, `decode_n`, `decode_bad` (the order's bytes, and how many were read so far); `decode_fault_`; `decode_later`

| Piece | Line | What it does |
|---|---|---|
| `decode_byte` | 42 | the next byte of the order. One can have at most 15. |
| `decode_many` | 44 | a number of n bytes. |
| `decode_mask` | 47 | all ones, so many bytes long. |
| `decode_stretch` | 49 | the same number in 64 bits, also if it's below 0. |
| `decode_whole` | 59 | the whole box with this number. |
| `decode_get` | 61 | read a register, in the width that the order has. |
| `decode_put` | 67 | put a number of n bytes into the room's box number i. |
| `not_there` | 80 | that number. (Not an enum: GitHub's compiler cuts those off at 32 bits.) |
| `decode_find` | 82 | what the program calls place x: where is that in the room? Like room_place (mantle/making/room.c), but the answer may lie outside the room's memory, and it looks if the program may write there. |
| `decode_no_page` | 114 | tell the room's system "there's no page at x", as a real processor does. Then it can bring one, and the order is tried again. |
| `decode_byte_at` | 117 | where byte number i of a piece at p lies. If the piece goes over the edge of its page, the rest lies in another page, "over": the program's next page can be anywhere, and what lies behind p may belong to somebody else. |
| `decode_ram` | 120 | ordinary memory of the room, for the other end of a row. Outside of it: ones, and what's written is lost. |
| `decode_ram_put` | 133 | write to the room's memory, never beyond its end. |
| `decode_mine` | 143 | is this the place we are here for? |
| `decode_base` | 147 | where a memory part begins. In 64 bits only fs (4) and gs (5) count. |
| `decode_line` | 149 | the place that the order names, with its segment. |
| `decode_place` | 160 | which place does the order mean? Behind most orders comes a byte that says it: a place out of boxes, and a number to add. decode_later: "counted from the end of this order", which isn't known yet. |

## `mantle/chips/extra.c`

extra memory for the pretend parts

The note of a room is one page. Some parts need much more: a picture card has memory of its own, a network card too. So every room gets 12 MB of extra memory, which the room doesn't see (unless a part shows it a piece: wall_shows). It's wiped, saved and loaded along with the room. Where it is stands in the note, at NOTE_EXTRA.

```
  0 to 4 MB   the picture card's memory (mantle/view/card.c)
  then 64 KB for each part: see the numbers
  8 to 12 MB  the firmware of a room with a UEFI (mantle/making/uefi.c)
```

(0x480000: mantle/web/e1000.c)

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`ask`, `fill`, `get64`, `put64`); `mantle/keeping/notebook.c` (`wall_forget`); `mantle/walls/memory.c` (`wall_line`)
- **Used by:** `mantle/keeping/load.c` (`extra`, `extra_take`); `mantle/trials/net.c` (`extra`, `extra_take`); `mantle/view/card.c` (`extra`, `wall_shows`); `mantle/chips/apic.c` (`extra`); `mantle/chips/clock.c` (`extra`); `mantle/chips/mouse.c` (`extra`); `mantle/chips/numbers.c` (`extra`); `mantle/chips/pci.c` (`extra`); `mantle/chips/power.c` (`extra`); and 21 other scripts

| Piece | Line | What it does |
|---|---|---|
| `extra` | 13 | where this place of the room's extra memory lies for us. |
| `extra_take` | 15 | the memory for all pretend parts of a room, wiped. |
| `extra_wipe` | 23 | wipe it, and give it back. |
| `wall_shows` | 33 | let the room see a piece of extra memory at a place of its own (both must begin at a page). 0 = no memory for the list. |

## `mantle/chips/look.c`

can this PC make rooms?

Three things are needed. The processor must have a room maker (Intel's; AMD has another one, which isn't here yet). It must be able to put a wall around memory, and to run a room from the very first order on, as a real PC starts. And the PC's BIOS must not have locked it.

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`ask`, `fill`, `get32`, `get64` and 5 more); `golem/screen.c` (`show`, `show_line`, `show_number`); `mantle/chips/orders.c` (`order`)
- **Used by:** `mantle/start.c` (`bad`, `good`, `look`, `memory_look`); `mantle/keeping/notebook.c` (`exact`, `inside`, `may`); `mantle/making/lie.c` (`bad`, `good`, `line`); `mantle/walls/attack.c` (`bad`, `good`, `inside`); `mantle/walls/broken.c` (`bad`, `good`, `inside`); `mantle/bios/bios.c` (`bad`, `good`); `mantle/making/first.c` (`bad`, `good`); `mantle/making/linux.c` (`bad`, `good`); `mantle/trials/link.c` (`bad`, `good`); and 12 other scripts

| Piece | Line | What it does |
|---|---|---|
| `inside` | 11 | read one of the processor's own numbers (rdmsr). |
| `exact` | 14 | the more exact number for these switches, if the processor has it. |
| `may` | 16 | may this switch be on? (The upper half of the number says which may be on, the lower half which must be.) |
| `line` | 19 | one line of the look at the processor. |
| `good` | 21 | this is fine. |
| `bad` | 23 | this isn't: without it there are no rooms. |
| `look` | 26 | say what is there. 1 = rooms can be made. |
| `memory_look` | 74 | how big can a room be on this PC? The firmware has a list of its memory: from where, how many pages, and what it's used for (7 = free). A room needs one piece without a gap. Pieces that lie next to each other count as one, wherever they stand in the list. |

## `mantle/chips/mouse.c`

a mouse at the keyboard's chip (line 12)

Since 1987 the mouse hangs on the same chip as the keyboard, and uses the same two doors: 64 for orders to the chip and "what's new?", 60 for the bytes themselves. So this script has the two doors now. What belongs to the keyboard it hands on to mantle/chips/parts.c. A bit in the answer of 64 (32) says that the next byte comes from the mouse. "d4" into 64 means: the next byte I give you is for the mouse, not for you.

THE MOUSE has a small language of its own: ff begin anew, f4 tell me when you move, f5 be quiet, f2 what are you, f3 so many messages a second, and so on. To each byte it first says fa ("understood"). When it moves it sends three bytes: the buttons and the directions, how far to the right, how far UP. A mouse with a wheel sends a fourth. How does a system find out about the wheel? A secret knock: it asks for 200, then 100, then 80 messages a second, and then "what are you?". A mouse with a wheel now says 3 instead of 0.

WHERE THE MOVES COME FROM: Golem's own touchpad driver, if it found one (drivers/touch/finger.c), or else the firmware's mouse, if it has one. With neither, the mouse is there, but never moves.

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`ask`, `fill`, `get32`, `get64` and 1 more); `mantle/chips/chips.c` (`chip`, `chip_put`, `pull`, `ticks`); `mantle/chips/parts.c` (`key_put`, `key_take`, `keyboard_told`); `drivers/touch/finger.c` (`finger_moved`); `mantle/chips/extra.c` (`extra`)
- **Used by:** `mantle/chips/plugs.c` (`mouse_beat`, `mouse_has`, `mouse_in`, `mouse_out` and 3 more); `mantle/bios/keys.c` (`mouse_`, `mouse_put`, `mouse_take`); `mantle/bios/pc.c` (`mouse_`, `mouse_bios`, `mouse_put`); `mantle/view/screen.c` (`mouse_look`, `mouse_moved`)
- **It keeps:** `name_mouse`; `mouse_list`, `mouse_looked` (the firmware's list for its mouse; and did we look for it?); `mouse_last`

| Piece | Line | What it does |
|---|---|---|
| `mouse_` | 23 | one of the numbers the mouse remembers. |
| `mouse_put` | 25 | write one of the pretend mouse's numbers. |
| `mouse_settings` | 27 | the chip's settings: 1, 2 = pull line 1, line 12; 32 = the mouse is cut off |
| `mouse_byte` | 30 | the mouse has a byte for the room. 0 = the row is full. |
| `mouse_take` | 38 | the oldest byte that the mouse has to say. |
| `mouse_waiting` | 49 | is there a byte from the mouse? The keyboard goes first. |
| `mouse_pull` | 51 | pull its plug, if it has something to say and the room listens. |
| `mouse_whose` | 54 | from whom is the next byte? 0 nobody, 1 keyboard, 2 mouse. Once the room was told, it stays so until it has fetched the byte: something may come in between. |
| `mouse_new` | 62 | as after switching on. |
| `mouse_part` | 71 | how far to this side, for the next message. What doesn't fit into it stays for the one after. |
| `mouse_packet` | 81 | a movement is three bytes: buttons, sideways, up and down. |
| `mouse_told` | 89 | the room says something to the mouse. |
| `mouse_has` | 127 | is this port one of the two doors of keyboard and mouse, and is it the mouse's turn? |
| `mouse_in` | 129 | the room reads the keyboard's chip. The mouse shares it. |
| `mouse_out` | 144 | the room writes to it: for the mouse, or for the chip itself. |
| `mouse_moved` | 167 | so far to the right and down (or back: numbers below zero), and which buttons are down (1 left, 2 right, 4 middle). |
| `mouse_long` | 178 | four bytes with a sign, as eight. |
| `mouse_look` | 180 | 30 times a second, while you're in the room, and only if the room listens to its mouse: did you move something? |
| `mouse_bios` | 209 | the calls of old programs about the mouse. |
| `mouse_outside` | 226 | the room reached for a place outside its memory. The mouse has none there. |
| `mouse_start` | 228 | the mouse as after switching on. |
| `mouse_wake` | 232 | a room goes on: is what was saved about the mouse and the keys in order? |
| `mouse_beat` | 240 | is there something to say? Not before the last message was fetched, and at most so many a second as the room wanted |

## `mantle/chips/numbers.c`

the processor's own numbers, as the room sees them

*It belongs to mantle/chips/chips.c, which says what all of it is about.*

- **In:** Mantle, Danger
- **It uses:** `mantle/keeping/notebook.c` (`cr4_not_yours`, `cr4_ours`, `note_`, `noted` and 4 more); `golem/tools.c` (`get32`, `get64`, `put32`, `put64`); `mantle/chips/apic.c` (`apic_base_told`, `clock_moved`, `deadline_told`); `mantle/chips/chips.c` (`chip`, `chip_put`, `room_ticks`); `mantle/chips/extra.c` (`extra`); `mantle/chips/look.c` (`inside`); `mantle/chips/orders.c` (`order`); `mantle/walls/memory.c` (`ram`)
- **Used by:** `mantle/making/room.c` (`kinds_told`, `number_says`, `number_told`, `switch_told`); `mantle/making/run.c` (`big_rule`, `fast_golem`, `fast_room`, `numbers_start`); `mantle/chips/apic.c` (`place_bits`); `mantle/chips/power.c` (`numbers_start`); `mantle/walls/attack.c` (`fast_number`)
- **It keeps:** `golems_fast`; `fast_in` (1 = the room's are in the processor); `number_is` (the answer of number_says)

| Piece | Line | What it does |
|---|---|---|
| `fast_number` | 9 | which of the processor's numbers is number i of these six. |
| `fast_many` | 12 | how many of these numbers there are. (The sixth only where the processor knows the order rdtscp.) |
| `real_place` | 16 | could this be a place in memory at all? The processor insists |
| `fast_ok` | 18 | may this number go into the processor? One that it would refuse could stop the whole PC, so it's checked before. |
| `fast_room` | 20 | put in the room's settings for quick calls, just before it runs. |
| `fast_golem` | 31 | and Golem's own ones, when it comes back. |
| `cache_kind` | 48 | is this one of the kinds of keeping that exist? |
| `cache_list_ok` | 50 | does each of the eight kinds of memory in this list exist? |
| `place_bits` | 52 | how long the number of a place in memory can be |
| `numbers_start` | 61 | as the BIOS leaves them. |
| `big_rule` | 76 | has the room switched on only some of the kinds of big boxes? Then the order that goes into the room must switch the others off (mantle/chips/orders.c). |
| `kinds_told` | 78 | the room switches kinds of big boxes on. 0 = it may not. |
| `range_line` | 87 | where is this line of the processor's list of memory kinds kept? |
| `number_told` | 97 | the room changes one of its numbers. 0 = it may not: a real processor would complain too. |
| `number_says` | 163 | the room asks for one of the processor's own numbers (rdmsr). 1 = it may know it, and it's in number_is. 0 = there's no such number here. |
| `trees_note` | 234 | an old way of using memory (32 bits, more than 4 GB) has four numbers which the processor reads only once. So they must be in the notebook. |
| `box_offset` | 243 | where the room's boxes lie: the processor counts them rax, rcx, rdx, rbx, rsp, rbp, rsi, rdi, r8 ... (mantle/making/room.c) |
| `switch_told` | 245 | the room changed one of the processor's own switches: may it, and what follows? |

## `mantle/chips/orders.c`

the orders for the processor that C has no words for

Making a room needs a few of the processor's own orders. They are written here as the processor reads them, as bytes, with their names behind them. orders_start puts them into memory that may be run, and "order" runs one. (golem/seal/dice.c does the same for its few.) The processor's handbook calls all of this VT-x, or VMX. What it calls a VMCS, is called the notebook here.

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`ask`, `copy`)
- **Used by:** `mantle/chips/chips.c` (`order`); `mantle/chips/look.c` (`order`); `mantle/chips/numbers.c` (`order`); `mantle/chips/parts.c` (`order`); `mantle/keeping/fresh.c` (`order`); `mantle/keeping/notebook.c` (`order`); `mantle/making/danger.c` (`orders_start`); `mantle/making/room.c` (`order`); `mantle/making/run.c` (`order`); and 4 other scripts
- **It keeps:** `o_tell`; `o_ticks` (how many ticks since the start (rdtsc)); `o_inside`; `o_set_inside` (change one of them (wrmsr)); `o_get_cr0` (the processor's main switches, three rows of them: cr0, cr3, cr4); `o_put_cr0`; `o_get_cr3`; `o_get_cr4`; `o_put_cr4`; `o_on`; `o_off` (and off again (vmxoff)); `o_clear` (start with a clean notebook (vmclear)); `o_use` (use this notebook from now on (vmptrld)); `o_read` (read a line of the notebook (vmread)); and more

| Piece | Line | What it does |
|---|---|---|
| `order` | 98 | run one of these orders, with up to three numbers for it. |
| `orders_start` | 104 | make the little programs for the orders that C hasn't got. |

## `mantle/chips/parts.c`

the pretend parts: what the room finds when it looks around

A program finds the parts of a PC through ports: numbered doors, where it puts a byte in, or takes one out. The room never reaches a real port. Every try stops it, and lands here. The parts so far:

```
  3f8 to 3ff   the serial port: the oldest way for a PC to say something, and every system knows it (mantle/chips/chips.c)
  20, 21, a0, a1  the interrupt chips      40 to 43, 61  the metronome (both: mantle/chips/chips.c)
  60, 64       the keyboard: 64 says if a key is waiting, 60 gives it. Every key has a number, and says it again plus 128 when it's let go
  3d4, 3d5     the text screen: only where the cursor is. The letters themselves lie in the room's memory, at b8000 (mantle/view/screen.c shows them)
  70, 71       the clock: put into 70 what you want to know, take it from 71 (mantle/chips/clock.c)
```

At every other port there's nothing, and nothing answers as it does in a real PC: with all ones.

- **In:** Mantle, Danger
- **It uses:** `mantle/chips/chips.c` (`beats_say`, `beats_told`, `chip`, `chip_put` and 7 more); `golem/tools.c` (`copy`, `get32`, `get64`, `put64`); `mantle/keeping/notebook.c` (`noted`, `own`, `what_says`); `mantle/chips/calendar.c` (`clock_reads`, `clock_told`); `mantle/chips/plugs.c` (`plugs_in`, `plugs_out`); `mantle/chips/apic.c` (`has_apic`); `mantle/chips/orders.c` (`order`); `mantle/making/uefi.c` (`is_uefi`); `mantle/walls/may.c` (`tried_door`)
- **Used by:** `mantle/chips/mouse.c` (`key_put`, `key_take`, `keyboard_told`); `mantle/making/room.c` (`port_in`, `port_out`, `processor_says`); `mantle/trials/tries.c` (`key_put`, `port_in`); `mantle/view/screen.c` (`key_put`, `key_take`); `mantle/bios/bios.c` (`serial_say`); `mantle/bios/keys.c` (`key_take`); `mantle/chips/calendar.c` (`two_digits`); `mantle/chips/chips.c` (`serial_say`); `mantle/chips/clock.c` (`two_digits`)
- **It keeps:** `ended`, `ended_why`, `rounds`; `said`, `said_size` (what the room said through its serial port); `resting_` (the room looked for a key and there was none: a good moment to rest)

| Piece | Line | What it does |
|---|---|---|
| `key_put` | 27 | put a key's number in the row of waiting ones. |
| `key_take` | 36 | the room fetches a key's number. (Nothing new: the last byte once more, as a real one does.) |
| `keyboard_told` | 47 | the room says something to the keyboard. It answers what a real one does. |
| `two_digits` | 68 | the clock keeps its digits two and two, each with its own four bits: 45 is 4 * 16 + 5. (The clock: mantle/chips/clock.c) |
| `serial_say` | 72 | a letter from the room. When the paper is full, the first half goes. |
| `port_in` | 81 | the room reads from a port: which of the pretend parts answers, and what? |
| `port_out` | 96 | a room writes to a door. First our plugs are asked, then the oldest parts of a PC. What nobody has, disappears. |
| `processor_says` | 127 | the room asks the processor what it is (cpuid). It gets the real answer, minus what a room can't have: a room maker of its own, several cores, and parts that aren't made yet. |

## `mantle/chips/pci.c`

PCI: how a system finds the newer parts of a PC (ports cf8 and cfc)

In a real PC every newer part has a small page of its own, 256 bytes: who made me, what am I, which ports or which piece of memory do I answer to, which interrupt line do I pull. A system asks for all of these pages, one after the other, and so finds out what is there. It puts into port cf8 which page and which byte it means, and then reads or writes it at cfc.

This room has the parts of an ordinary PC of 1998 (Intel's 440BX board), which every system knows: the bridge to the memory (part 0), and one chip that is several things at once (part 7): the bridge to the old parts, the disk's chip (mantle/drives/ide.c), and the one that switches the PC off (mantle/chips/power.c). And places for a picture card (part 2) and a network card (part 3).

FOR THE OTHER SCRIPTS. A part says in its ..._start what it is, and everything else happens here:

```
  pci_part(PCI_NET, 0x100e8086, 0x020000);      who made it (the lower half) and which one it is, and its kind (a network card)
  pci_wants(PCI_NET, 0, 0x20000, 0, 0xf0000000);      its first wish: 128 KB of memory (0; 1 = ports; 8 = memory for pictures), and where it's put at the start. The size must be 16, 32, 64 ...
  pci_place(PCI_NET, 0)      where is it now? 0 = switched off. The system may move it: so ask each time
  pci_pulls(PCI_NET, 1)      the part pulls its interrupt line, until it's let go with 0
  pci_byte(PCI_NET, at)      a byte of its page
```

Memory of a part: nothing lies there at first. When the room reaches for it, ..._outside is asked: compare with pci_place, and answer (mantle/chips/decode.c), or show the room memory of your own there (wall_shows). When the system moves or switches off the part, such memory is taken away here, and ..._outside is asked again at the new place.

In the extra memory: 1024 bytes for each part: its page, and behind that a page that says which bits of it the system may change. At 8192: what stands in port cf8.

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`fill`, `get16`, `get32`, `get64` and 3 more); `mantle/chips/chips.c` (`holds`); `mantle/chips/extra.c` (`extra`); `mantle/chips/power.c` (`power_moved`); `mantle/keeping/notebook.c` (`wall_forget`); `mantle/making/uefi.c` (`is_uefi`); `mantle/walls/memory.c` (`wall_line`)
- **Used by:** `mantle/chips/plugs.c` (`pci_beat`, `pci_has`, `pci_in`, `pci_out` and 4 more); `mantle/web/e1000in.c` (`pci_page`, `pci_part`, `pci_place`, `pci_wants`); `mantle/web/net.c` (`pci_part`, `pci_place`, `pci_pulls`, `pci_wants`); `mantle/view/card.c` (`pci_part`, `pci_place`, `pci_wants`); `mantle/view/show.c` (`pci_part`, `pci_place`, `pci_wants`); `mantle/web/e1000.c` (`pci_byte`, `pci_page`, `pci_pulls`); `mantle/bios/keys.c` (`pci_in`, `pci_out`); `mantle/drives/ide.c` (`pci_byte`, `pci_place`); `mantle/trials/nasty.c` (`pci_out`, `pci_start`); and 4 other scripts
- **It keeps:** `pci_where` (part * 8 + which piece of it)

| Piece | Line | What it does |
|---|---|---|
| `pci_spot` | 31 | at which place of the list this part sits. |
| `pci_page` | 34 | the page of memory in which the card of this chip lies. |
| `pci_byte` | 36 | one byte of a card's description. |
| `pci_size` | 38 | how big one of its windows is. |
| `pci_may` | 40 | from this byte on, these bits may be changed. |
| `pci_part` | 42 | a card, with maker and kind. |
| `pci_wants` | 48 | it wants a window of this size, and says where. |
| `pci_place` | 56 | where the room has put that window. 0 = nowhere. |
| `wall_hides` | 62 | what was shown to the room there is taken away again. |
| `pci_hide` | 72 | let the room be stopped when it touches these places. |
| `pci_pulls` | 81 | the part pulls its interrupt line, or lets it go. |
| `pci_find` | 89 | which part does cf8 mean? 99 = there's none. |
| `pci_has` | 97 | does this port belong to the list of parts? (4d0 and 4d1 belong to the bridge too: there a system notes which interrupt lines are held, and which are only pulled. Here the parts themselves know.) |
| `pci_in` | 99 | the room reads a card's description. |
| `pci_out` | 112 | the room writes to it. |
| `pci_outside` | 137 | no place outside the room's memory belongs to this script. |
| `pci_start` | 139 | as the BIOS leaves everything after switching on. |
| `pci_wake` | 166 | nothing to do. |
| `pci_beat` | 168 | nothing to do. |

## `mantle/chips/plugs.c`

the sockets for the bigger pretend parts

Each bigger part has a script of its own, with the same seven functions. Here they're plugged in. So a new part needs one more line in each of these, and nothing else changes. further down: mantle/making/uefi.c

- **In:** Mantle, Danger
- **It uses:** `mantle/chips/pci.c` (`pci_beat`, `pci_has`, `pci_in`, `pci_out` and 4 more); `mantle/chips/mouse.c` (`mouse_beat`, `mouse_has`, `mouse_in`, `mouse_out` and 3 more); `mantle/web/net.c` (`net_beat`, `net_has`, `net_in`, `net_out` and 3 more); `mantle/chips/power.c` (`apic_beat`, `apic_has`, `apic_in`, `apic_out` and 2 more); `mantle/drives/cd.c` (`ide_beat`, `ide_in`, `ide_out`, `ide_outside` and 2 more); `mantle/web/e1000in.c` (`card_beat`, `card_has`, `card_in`, `card_out` and 1 more); `mantle/chips/apic.c` (`apic_outside`, `apic_place`, `board_place`, `has_apic`); `mantle/making/uefi.c` (`uefi_has`, `uefi_in`, `uefi_out`, `uefi_wake`); `mantle/view/show.c` (`picture_beat`, `picture_start`, `picture_wake`); and 6 other scripts
- **Used by:** `mantle/chips/parts.c` (`plugs_in`, `plugs_out`); `mantle/making/room.c` (`plugs_beat`, `plugs_outside`); `mantle/making/run.c` (`plugs_start`, `plugs_wake`); `mantle/bios/bios.c` (`plugs_start`); `mantle/making/uefi.c` (`plugs_start`); `mantle/trials/measure.c` (`plugs_start`); `mantle/walls/attack.c` (`plugs_outside`); `mantle/walls/memory.c` (`plugs_answer`); `mantle/walls/tricks.c` (`plugs_start`)

| Piece | Line | What it does |
|---|---|---|
| `plugs_in` | 8 | the room reads a port: which part has it? Ask them one after the other. |
| `plugs_out` | 21 | which part does this door belong to? It gets the write. 0 = to none. |
| `plugs_outside` | 34 | the same for a place in memory. |
| `plugs_answer` | 47 | does a part answer at this place by being asked each time? Then no page may stay there. (The newer interrupt chips, also while they're off, and the newer network card. The picture's memory is shown as pages of its own.) |
| `plugs_start` | 54 | all parts, as after switching on. |
| `plugs_wake` | 65 | the room goes on: each part looks whether something has to be put right. |
| `plugs_beat` | 77 | every thousandth of a second: each part does what is due. |

## `mantle/chips/power.c`

the chip for power, and the tables that tell of both

*It belongs to mantle/chips/apic.c, which says what all of it is about.*

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`copy`, `fill`, `get32`, `put16` and 2 more); `mantle/chips/apic.c` (`apic_put`, `board_put`, `has_apic`); `mantle/chips/chips.c` (`holds`, `room_ticks`); `mantle/keeping/notebook.c` (`own`, `own_put`); `mantle/walls/may.c` (`may_no_power`, `may_old_chips`); `mantle/chips/extra.c` (`extra`); `mantle/chips/numbers.c` (`numbers_start`); `mantle/chips/pci.c` (`pci_page`)
- **Used by:** `mantle/chips/plugs.c` (`apic_beat`, `apic_has`, `apic_in`, `apic_out` and 2 more); `mantle/chips/pci.c` (`power_moved`)
- **It keeps:** `dsdt_`

| Piece | Line | What it does |
|---|---|---|
| `power_from` | 8 | the first port of this chip, where the system put it. |
| `power_moved` | 15 | nothing to do here: the doors for power are always at the same place. |
| `power_looks` | 17 | should the plug for "power button and power clock" be pulled? |
| `power_button` | 19 | somebody pressed the power button of this room: a system switches itself off then |
| `power_clock` | 21 | a clock with 3579545 beats a second. Every PC has one, and Windows measures time with it. |
| `apic_has` | 27 | is this one of the doors for power? |
| `power_byte` | 29 | what one of these doors says. |
| `apic_in` | 37 | the room reads one. |
| `apic_out` | 43 | the room writes to one. That is also how it switches itself off. |
| `table_head` | 97 | every table begins with its name, how long it is, and a number that makes the sum of all its bytes 0. |
| `table_sum` | 104 | every table ends up with a sum of 0: one byte in it is there to make it so. |
| `door_line` | 111 | write into a table where a door is. |
| `tables_quiet` | 119 | two things that a room's settings can take out of the tables. The parts themselves stay as they are; the system only doesn't hear of them. Both are there for Windows XP (seen with SP3, notes/XP.md): "hide the newer interrupt chip": |
| `tables_write` | 127 | write the tables by which a system finds out what is in this PC. They are short: one processor, one APIC, the doors for power, and no more. |
| `apic_start` | 157 | as the BIOS leaves everything: the chip in the processor is on, and lets the old chips through on its wire 0. |
| `apic_wake` | 167 | nothing to do when the room goes on. |
| `apic_beat` | 169 | nothing to do at every beat: apic_rings does it. |

## `mantle/chips/speaker.c`

the loudspeaker inside an old PC: which tone does the room want now?

Before there were sound cards, a PC could only beep. The metronome's third counter (mantle/chips/chips.c) makes a steady up and down, so many times a second, and two bits at port 61 say: let the counter run (1), and let the loudspeaker hear it (2). Old games play whole tunes with that, one note at a time.

WHO PLAYS IT: Golem, with its own driver for the sound chip (drivers/sound/sound.c, sound_hum). Mantle only tells it the pitch, through the same door as the packets (golem/open/mantle.c, carry_packets), and only if the room's settings say "sound yes". The room itself finds no sound chip: it has the two bits and the counter, and all that ever leaves it is one number from 40 to 8000.

- **In:** Mantle, Danger
- **It uses:** `mantle/chips/chips.c` (`beat_again`, `chip`); `golem/tools.c` (`put64`); `mantle/walls/may.c` (`may_sound`); `mantle/web/nodoor.c` (`carry_do`); `mantle/web/outer.c` (`carry_do`)
- **Used by:** `mantle/making/run.c` (`speaker_look`, `speaker_stops`)
- **It keeps:** `speaker_told` (the tone Golem was told last); `speaker_used` (1 = Golem was asked at least once since the room began, or went on); `speaker_no` (1 = it can't play (no sound chip, an older Golem, or this is a task): don't ask again and again); `speaker_last` (when we looked last)

| Piece | Line | What it does |
|---|---|---|
| `speaker_now` | 13 | the tone, as "so many times a second" (440 is the note a). 0 = silence, or a tone that's too low or too high. |
| `speaker_look` | 27 | a hundred times a second, while the room runs: if another tone is on than before, tell Golem. speaker_stops: the room stands still, or is over: silence, and the sound chip may sleep. |
| `speaker_stops` | 34 | the tone ends with the room. |

## `mantle/chips/steps.c`

reading the room's orders: which one it is, and doing it

*It belongs to mantle/chips/decode.c, which says what all of it is about.*

- **In:** Mantle, Danger
- **It uses:** `mantle/chips/decode.c` (`decode_byte`, `decode_find`, `decode_get`, `decode_line` and 11 more); `mantle/keeping/notebook.c` (`note_`, `noted`); `golem/tools.c` (`copy`); `mantle/making/uefi.c` (`uefi_flash`); `mantle/walls/memory.c` (`ram`)
- **Used by:** `mantle/chips/apic.c` (`decode`, `decode_got`, `decode_next`); `mantle/view/card.c` (`decode`, `decode_got`, `decode_next`); `mantle/web/e1000in.c` (`decode`, `decode_got`, `decode_next`)
- **It keeps:** `decode_from_over`, `decode_to_over` (those next pages, for the two ends of a row); `decode_page_from`, `decode_page_to` (the pages it's in now)

| Piece | Line | What it does |
|---|---|---|
| `decode_sum` | 6 | count, and set the room's flags as the processor would: carry (1), even (4), carry in the middle (16), zero (64), below zero (128), too big (2048). |
| `decode_over` | 32 | does a piece at place x of the program go over the edge of its page? Then look up the next page as well, and whether the program may touch it. 0 = it may not, and the room was told so. |
| `decode_row` | 44 | get the next piece of a row ready: where from, where to. 0 = one of the two isn't there, and the room was told so. |
| `decode_code` | 76 | where do the bytes of an order lie in our memory? In the room's memory, or in the chip with its firmware (mantle/making/uefi.c), which a UEFI runs from at the beginning. 0 = nowhere. |
| `decode` | 83 | read one order of the room, find out what it does with a place that isn't memory, and what the room expects next. This is needed because the processor only tells us where, not what. |
| `decode_got` | 191 | this lay at decode_from. Put it where it belongs, or count with it (then decode_value is what goes back). |
| `decode_step` | 207 | one of the two boxes that walk along a row: forward, or back if the room's switch for that (1024 in the flags) is on. |
| `decode_next` | 215 | this piece is done. 1 = there's another one, and it's ready. 0 = nothing more to do now: the room goes on. (A long row ends here at the edge of each page, and the room begins the rest itself. So nobody can keep Golem busy with a row that never ends.) |
