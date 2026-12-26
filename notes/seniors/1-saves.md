# Stage 1: saves (what a room brings back out of a file)

Begun 27 Dec 2026, 01:51.

## Mantle, read whole
keeping: note, notebook, saves, load, source, pipe, last, swap, fresh. walls: may, rights, broken. drives/was. making/go.

What was learned there:
- The way in is one door: load.c load_from. Everything is looked at once (all page numbers by line_fits, rights, disk marks) BEFORE the old room goes. Good.
- After that the whole note (4096 bytes) is copied out of the file (load.c:69). Only the drives, NOTE_EXTRA, NOTE_KEEP, the big boxes and the memory's place are made anew. So every number in parts, chips and the extra memory comes as the file says. Who checks them? That is the table below.
- The processor's lines: note.c:52 book_careful. Suspicion: note.c:57 lets a save switch on any switch of the third row that the processor knows; a running room only gets the first eleven (notebook.c:123).

NEXT: the table of fields: parts.c, chips.c, extra.c, and who cleans them (room_wake).
- chips/parts.c, chips.c, clock.c, calendar.c read whole: the row of keys is always taken modulo 64, the 32 screen lines are masked with 31, a beat is never 0 long, the alarm looks through one day at most, clock_wake (calendar.c:171) puts nonsense times right. FINE.
- chips/numbers.c, apic.c read whole: quick numbers go through fast_ok before the processor gets them (numbers.c:29). The APIC's numbers are always masked before they are used as a place; the timer never divides by 0. My suspicion about the third row of switches: NOT A FAULT, a running room may turn the same ones (numbers.c:264).
- To look at: load.c:69 also copies "where the pieces of the memory lie" (NOTE_RAM, NOTE_PIECES) out of the file. If extra_take then fails, memory_wipe might believe them.
- walls/memory.c 50-215 read. SUSPICION S1 (strong): load.c:75. The note out of the file also says where the pieces of memory lie (NOTE_RAM at 48, NOTE_PIECES at 272). If extra_take fails (no 12 MB free), memory_wipe runs, and pieces_give (memory.c:153) hands "pieces" back to the firmware that the FILE named: any place of Golem's own. A save by hand + little memory = Golem's memory is given away while in use.
- drives/ide.c, carry.c, orders.c, cd.c, shared.c read. The disk chip looks at every number again before each piece (drive_there, ide_ready). Two things:
  - SUSPICION S2: carry.c:102 quick_moves takes any "what I'm doing" of 6 or more. A save by hand can say 9: that is neither "read" nor "write", so the question may_not_write() is never asked, but drive_in writes. A room with "disk read only yes" could write, also into the shared folder.
  - carry.c:42 first + n can run over the end of the numbers and pass. READ ONLY, no harm: then it reads at most 8192 bytes before the answer, and there lies the same cable's box.
- drives/given.c, chips/pci.c, mouse.c, power.c, view/card.c, show.c read. mouse_wake empties a row that says it has more than 64 bytes; picture_careful believes only a whole, real mode; a crooked place of the picture is refused (card.c:122). The list "which bits may the system change" (pci.c, page + 256) comes out of the save too, but every reader of a place looks again. FINE.
- view/modes.c, paint.c, making/uefi.c (from line 20), web/net.c read whole, web/e1000.c first half (the rest was measured by the dice of nasty.c already). Colours and sizes are masked before use; the old card's ring is measured anew for each packet (net.c:200); nothing here trusts a save. FINE.
- web/door.c, names.c, log.c (from 60), bios/keys.c, big pictures of bios/screen.c read. The door's own tables are never saved (they are made anew). The text of the net list comes with the save; its size is looked at each time (log.c:88), its name must be a date (log.c:93). FINE.
- S1 looked at again: NOT A FAULT. memory_wipe (memory.c:218) only does something if room_at isn't 0, and the wipe of the old room just before made it 0. (It holds by that one line only.)
- SUSPICION S3 (strong): saves.c:56 save_kind has 140 letters, but save_kind_words (saves.c:58) puts together up to three names of 59 letters and the words between: 198. A save by hand writes 59 bytes behind the box. It's enough that the file lies in mantle\saves and somebody looks at the LIST; the fingerprint isn't even asked for there.

NEXT: prove S2 and S3 (test/rooms/saves-seniors.c), mend, commit one by one; then the table; then QEMU.
S2 and S3 are PROVED (test/rooms/saves-seniors.sh): the list of saves wrote 59 letters behind its box; the disk chip doing 8 to 11 wrote on the disk and into the shared folder of a room that may only read. Being mended now.

Both mended: S3 in commit 91594ff, S2 in the commit after it. The test: before NO, now SENIORS1 1. native 1 100, guides, compiler: OK.

## THE TABLE: what a save brings back, and who looks at it

| what | allowed | who looks | |
|---|---|---|---|
| the whole file | whole, right mark at the end | pipe.c:72 (only against accidents: whoever writes by hand can count the mark too) | fine |
| mark, size | GOLEMROOM-2; 2 MB to 2 GB, whole pages | load.c:31 to 33 | fine |
| number of each page | in the memory, the extra memory or the disk | load.c:14, both times | fine |
| where memory, extra memory, table and disks lie | never from the file | load.c:69 to 76, pieces_take | fine |
| NOTE_KIND, NOTE_UEFI | any; only compared with 1, 2 | apic.c:33, uefi.c:29 | fine |
| names of the drives | a good file name, the same disk | load.c:49 to 60, disk_put, shared_put | fine |
| the same names in the LIST of saves | 59 letters each | saves.c:64 | WAS A FAULT, mended |
| rights | what the save AND today's file allow | may.c:96, 110 | fine |
| the processor's lines | the processor looks; four rows Mantle | note.c:52 | fine |
| the six quick numbers | real places | numbers.c:29 | fine |
| list of kinds of memory (PAT) | the processor looks on the way in | notebook.c:204 | fine |
| kinds of big boxes, and the boxes | 1, 3 or 7; zeros where zeros must be | note.c:60, pipe.c:125 | fine |
| stops for a debugger | cut to 32 bits | run.c:94 | fine |
| row of keys | place modulo 64, count under 60 to add | parts.c:32, 42 | fine |
| old interrupt chips, metronome | masked; never divides by 0 | chips.c | fine |
| newer interrupt chip | numbers up to 255 only | apic.c:78, 119 | fine |
| clock | times put right, one day at most | calendar.c:171 | fine |
| mouse | at most 64 bytes wait | mouse.c:229 | fine |
| disk chip: place in the box, sectors | looked at before each piece | ide.c, carry.c:62 | fine |
| disk chip: what it is doing (I_DOES) | 0 to 7 | carry.c, quick_moves | WAS A FAULT, mended |
| list of parts (PCI) | each reader looks at the place again | card.c:122, pci.c:97 | fine |
| picture card | only a real mode, whole | show.c:119 | fine |
| old and newer network card | rings measured each time | net.c:200, e1000.c | fine |
| the net's list: size, name of its file | 40000; a date | log.c:88, 93 | fine |
| last moment: slots, which file | up to 1048000; 1 or 2; each page has its own mark | source.c:39, 78 | fine |
| older pieces of a disk (was) | page on the disk, same size, whole | was.c:62 to 66 | fine |

## QEMU, what was read

- migration/vmstate.c lines 1 to 455 (loading) whole, the rest is saving. Loading goes by a LIST of fields: name, size, from which version on. A file can't bring a field that isn't in the list (vmstate.c:333). A size out of the file is multiplied with a look for overflow (umul64_overflow, :130 and :155). A field "must exist" can stand for a test: false = "Input validation failed" (:436). After each part its own post_load ("after loading, look whether it makes sense") may refuse everything (:211).
- migration/vmstate-types.c searched: kinds of fields that check themselves: "must be equal to what I have" (:128), "between 0 and what I have" (:155).
- migration/savevm.c searched, the loading of sections whole (2660 to 2869): a part that this PC hasn't got is refused (:2728), a newer version too (:2737), and each part ends with a mark and its number (:2660), so a part that read too much or too little is noticed at once.
- migration/ram.c searched: each page's place is looked at against the block's length (offset_in_ramblock :3625, :3923).
- docs/devel/migration/main.rst searched: a stream coming in is to be treated as an enemy's, and refused if it's broken.
- post_load read, function by function (not the whole files): hw/ide/core.c, ide/pci.c, net/e1000.c, net/ne2000.c, input/ps2.c, pckbd.c, rtc/mc146818rtc.c, intc/apic_common.c, i8259_common.c, ioapic_common.c, timer/i8254_common.c, display/vga.c, pci/pci.c, target/i386/machine.c.

## A try with dice

walls/wishes.c:128 already damages good saves and makes the mark right again. But it only changes numbers that aren't 0. In a copy (/tmp, not kept) I also let the dice write small and strange numbers over zeros, in the disk chip, picture, mouse, clock, list of parts, interrupt chips and network card, with gcc's memory guards on: three seeds, 2500 saves each, with a small disk and with a "big" one. Nothing went outside its memory, nothing divided by 0, nothing hung.

## THE END OF STAGE 1

### Lessons from QEMU (in plain words)
1. A save is an enemy's letter. The mark at the end only finds accidents, because whoever forges the letter forges the mark too.
2. Have a list of what may come back, and take nothing that isn't on it. Mantle does this for the processor's lines; for the page of notes it goes the other way round: take all, then put right what is dangerous. That works, but each new number in the note needs a new look.
3. Each part looks at its own numbers after loading (QEMU calls it post_load). The best place is where the number is used, because then a running room is caught by the same look.
4. "What am I doing just now" is a number too. QEMU asks whether it is inside its table before using it (hw/ide/core.c:2919). Mantle didn't: that was S2.
5. Don't believe two numbers that must fit together. Work the second one out again from the first (hw/input/ps2.c:1049 counts the end of the row of keys anew).
6. Compare without adding: "n <= all - first", never "first + n <= all", because a sum can run over the biggest number and look small (core.c:2924).
7. What the PC itself knows (how big a part is, which bits may change) should not come out of the file. QEMU keeps those masks (a mask says which bits count) in its own code (hw/pci/pci.c:837).
8. If one number is wrong, refuse the whole save, and leave the old room as it was.
9. Looking at a save is reading it too: also the list, the name and the date are written by the enemy. That was S3.

### Faults
| | what | status |
|---|---|---|
| S3 | The list of saves wrote up to 59 bytes behind its box when a save had three long names. Looking at the list was enough. | PROVED, mended in 91594ff |
| S2 | A save could say that the disk chip does 8 or more, and a room that may only read then wrote on its disk and into the shared folder. | PROVED, mended in bd04eda |
| S1 | Places of memory out of the file, when there's too little memory. | NOT A FAULT (memory.c:218) |
| | Third row of switches. | NOT A FAULT (a running room may do the same) |
| S4 | carry.c:42 adds first + n. It can run over, but what is read then is the same cable's box. | READ ONLY, no harm found |
| S5 | saves.c:58 shows the names out of a save letter by letter. A name with a line end in it could draw a false line in the list. | READ ONLY |
| S6 | log.c:101: a save can bring its own text for the net's list (L_TEXT, with L_KEPT smaller than L_SIZE_), and it is written into the file as if the door had seen it. Only for a room that may go to the internet. | READ ONLY |

### What Mantle does right already
- It looks at every page number before the old room goes, and again while loading.
- Where things lie in memory never comes from the file.
- Rights: the save AND today's file must both say yes.
- The quick numbers are looked at before the processor gets them; the big boxes are cleaned.
- The disk must be the same one, by its fingerprint.
- A new save is read back before it gets its name.
- It attacks its own loading with dice (wishes.c).

### Files
- Mantle, whole: keeping/{note,notebook,saves,load,source,pipe,last,swap,fresh}, walls/{may,rights,broken}, drives/{was,ide,carry,orders,cd,shared}, making/go, chips/{parts,chips,clock,calendar,numbers,apic,pci,mouse,extra,plugs}, view/{card,show,modes,paint}, web/{net,door,names}.
- Mantle, in part: walls/memory, drives/{disk,given}, making/{run,uefi}, chips/{orders,power}, web/{log,e1000,e1000in}, bios/{keys,screen,pc}, walls/wishes.
- QEMU: see above. No file whole.
- Not looked at: hw/i386/kvm (the processor's own state goes through Linux there), QEMU's tests about loading.

NEXT: stage 1 is done. If somebody goes on here: S5 and S6 need a proof first.
