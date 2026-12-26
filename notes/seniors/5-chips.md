# Stage 5: picture card, screen, keys, mouse, timers, interrupt chips (27 Dec 2026)

## Mantle, read whole
- view/card.c: all switch numbers are cut with & before they are places in a table (7, 15, 31; paint box ends at 1023 of 1024). Fine. To ask: does a "rep stosb" with a huge count in the four layers (card.c:133) ever end? See chips/decode.c.
- view/modes.c: nothing divides by a number of the room's. Fine. To ask: who else writes V_LINE, V_FROM, V_WIDE, V_BANK (bios, uefi.c)?
- view/paint.c: each line is measured against the 4 MB (or 256 KB) before it's read, line by line (picture_place). Best way there is. No height or width can become 0.
- view/stretch.c: n and m are never 0 in the division; the neighbour line a+1 is asked for only when it's there (worked out: over < n, and 0 at the last line). Fine.
- view/show.c: a save's picture is believed only when it's a real mode (picture_careful). To ask: picture_pages wipes "written" marks at the place where the ROOM put its picture (show.c:51): what if that's on top of its ordinary memory, and is wall_line one table there?
- view/screen.c: start of the letters cut at 14384 (ends exactly at the 32 KB). 8 keys at most in one look. Fine.
- view/letters.c: to ask: dot_there's borders (bios/screen.c).
- view/typing.c: around the room: ten seconds of room, then the minutes and the end are looked at. Fine. (How the keys are looked at inside the ten seconds: room_run.)
- chips/chips.c: a beat of the old clock never lasts 0 ticks (beat_ticks), one pull for each look, 50 missed ones at most. All bits of lines are cut with 7 or 15. Fine. To ask: line_take gives L_FIRST + n: who cuts it to 255 after a save?
- chips/apic.c: timer_long is never 0; no number gets bigger than 64 bits (worked out: 2^61); a beat isn't asked for again while the last one waits; "done" takes the numbers from fixed rows. Way 3 of the timer (there is none) does nothing. Fine.
- chips/clock.c, calendar.c: battery bytes &127, days cut to 400 years, the alarm looks through one day at most (86400 small steps), the beat never comes faster than the room reads "what happened". Fine.
- chips/parts.c: row of keys: 60 at most, places % 64. Screen's numbers &31. Fine.
- chips/mouse.c: row of bytes the same way; messages a second at least 10 in the division. Fine.
- chips/speaker.c: count isn't 0 before the division; Golem is told 100 times a second at most. Fine.
- chips/decode.c, steps.c: a row ends at the edge of each page and after what the part allows: "rep stosb" can't go on for ever. Fine. Place + boundary: everything % PAGE.
- chips/extra.c, look.c: nothing of the room's.
SUSPECTS from reading: (a) bios/screen.c:180 and :193 divide by the big picture's height and line: are they 0 when no big picture is on? (b) picture_pages, see above. (c) BIOS orders with a huge count (65535 letters in a picture): how long does Esc wait?
- bios/screen.c (whole), making/uefi.c (its picture doors), making/run.c and room.c (the loop, whole): every division only when a big picture is on, and then nothing is 0: suspect (a) NOT A FAULT. Marks "written" in the wall are read by nobody but the picture, and wall_line makes the table if it isn't there: (b) NOT A FAULT.
- The loop: the keys are looked at by the PC's own time, not the room's, after every stop; a timer never rings Mantle more than 50000 times a second (nap_), and the room gets at least as much time as the drawing took. Esc held still works if a look comes only once a second (five Esc's in a row count too).
- SUSPECT C1 (from (c)): call 10, 13 in ah: "write these 4000 letters": if all are "one line down" in a big picture, the whole picture (3 MB) moves up 4000 times in ONE stop: Esc and F12 wait for seconds. screen.c:270, letters.c:76.
- C1 PROVED (test/rooms/chips-seniors.sh): 2 seconds in one call on the building computer, more on the Dell. Mended: the text ends after 100 lines up.
- Restarts in a row (bios_again): the loop looks at the keys after each one. NOT A FAULT.
## QEMU
- hw/display/bochs-display.c (whole): all sizes come out of the switches anew each time it draws, in numbers big enough, and beginning + size is measured against the memory once; if it doesn't fit, nothing is drawn. Mantle: measured when set, when loaded, and for each line.
- hw/display/vga.c, vbe_fixup_regs (line 559): size, line and beginning are put right together after EACH of them changes. Mantle's uefi_out does the same.
- vga.c (drawing), cirrus_vga.c (its guard for moving pieces), ps2.c, i8254_common.c, mc146818rtc.c, apic.c, apic_common.c, ioapic.c, pcspk.c, qemu-timer.c: searched, lessons below.

## THE END OF STAGE 5

### Lessons from QEMU (in plain words)
1. A picture is five numbers that must fit together: wide, high, bytes for each dot, from line to line, and where it begins. QEMU measures the END of the last line against the picture's memory, with numbers of 64 bits, so that a product can't begin again at 0 (bochs-display.c, get_mode). Mantle: when set, when loaded, and once more for each line (paint.c, picture_place).
2. If one of the five changes, look at all five again (vga.c:559). Mantle: uefi.c, uefi_out.
3. Moving pieces inside the picture (Cirrus, a card of 1993) was QEMU's sore spot: a step from line to line may be 0 or go backwards, and then the beginning isn't the lowest place (cirrus_vga.c:210). Mantle has no such orders, so nothing to guard.
4. A row of waiting bytes that comes from a save: work out its end from beginning and number, don't believe three numbers (ps2.c:1028). Mantle keeps only beginning and number, and cuts both.
5. A message of several bytes goes in whole or not at all (ps2.c:190 to 223), or the system reads the wrong byte as the first. Mantle: mouse.c, mouse_packet.
6. A timer that was asked for in the past rings "a little later", never "at once, again and again" (i8254_common.c, the end of pit_get_next_transition_time). Mantle: nap_, never less than a 50th of a thousandth of a second.
7. A line that's held and that nobody looks after calls again after each "done", for ever. QEMU lets the system breathe after 10000 times (ioapic.c:151). Mantle: only the room itself suffers; keys are looked at by the PC's time.
8. Bytes of a tone are worked out from a number of the room's: too small ones become silence (pcspk.c). Mantle: 40 to 8000, or silence.
9. Mantle's own: count what ONE stop can cost, not only what one byte costs. That was C1.
10. The old interrupt chip can be asked "who called?" when nobody calls any more; then it must still give a sensible number, 7 (i8259.c, pic_read_irq). Mantle asks and takes in the same moment, so that can't happen (room.c, tell_room).
11. The chip of keyboard and mouse remembers from whom the waiting byte is, so that a byte coming in between doesn't change it (pckbd.c, obsrc). Mantle: mouse.c, mouse_whose.

### Faults
| | what | status |
|---|---|---|
| C1 | One call of the BIOS, "write 4000 letters", all "one line down", in a big picture: 3 MB moved 4000 times in one stop. Esc and F12 waited 2 seconds on the building computer for each call, more on the Dell, again and again. Nothing got out. Now it ends after 100 lines up (a text with more than 100 lines up in a single call loses its end). | PROVED, mended in 8e1c074 |
| C2 | A room that asks its newest timer (the third way, "at this count") for a time more than half of all numbers away, and rests: Mantle looks 50000 times a second (run.c:19). Costs battery, nothing else. | READ ONLY, small, open |
| C3 | Division by the height or line of a big picture that isn't on (screen.c:180, 193). | NOT A FAULT: asked before |
| C4 | The room puts its picture on top of its own memory (show.c:51). | NOT A FAULT: nobody else reads those marks |
| C5 | "rep stosb" with a huge count into the four layers. | NOT A FAULT: ends at each page |
| C6 | Metronome, APIC timer or clock with a period of 0 or 1; a room that restarts again and again. | NOT A FAULT |

### What Mantle does right already
- No number of the room's is ever a place in a table without & or % in front.
- No division by a number of the room's that can be 0: also tried with dice, 60000 turns of all switches, with BIOS and UEFI, with crooked numbers out of a "save" (chips-seniors.sh, 2 1 and 2 2).
- The room stands still while its picture is drawn: so sizes can't change in the middle (QEMU's hardest problem with several processors).
- The way out never goes through the room: Esc and F12 come from the firmware, before the room's row of keys, and a full row doesn't stop them. The keys test on Bochs says OK: keys.
- After a long drawing the room gets as much time, and the keys are still looked at each time.

### Files
- Mantle, whole: view/{card,modes,paint,stretch,show,letters,screen,typing}.c, chips/{chips,apic,calendar,clock,mouse,parts,speaker,extra,look,steps}.c, bios/screen.c, making/run.c. Most of: chips/decode.c, chips/pci.c, making/room.c. Parts of: making/uefi.c, walls/memory.c, bios/{keys,bios,tools}.c.
- QEMU, nearly whole: bochs-display.c. Only searched: vga.c (sizes, drawing), cirrus_vga.c (its guards), ps2.c, i8254_common.c, mc146818rtc.c, apic.c, apic_common.c, ioapic.c, pcspk.c, qemu-timer.c. Also searched, last: pckbd.c, i8254.c, i8259.c. There's no old mistake for vga among tests/qtest's fuzz files.
- Not tried: anything on the real Dell.

NEXT: stage 5 is done. If somebody goes on: C2 (nap_ could sleep longer for a time that's far away), and once on the Dell: a big picture in a DOS room, and Esc while it writes.
