# Stage 2: disks, CD, shared folder, the BIOS's disk calls

## While working (raw notes)
- ide.c, orders.c, carry.c, cd.c read whole. Every transfer asks again (drive_there, may_not_write) at the moment it moves bytes, not only when the order comes. So changing the drive half way harms nothing.
- SUSPICION D1: carry.c:110 takes 8 bytes of the quick way's list at a place that is only a multiple of 4. At the end of a piece of the room's memory the last 4 bytes come from behind the piece.
- Not a fault: the box (never past 8192), the CD's answer (never past 4096), n + first overflow for the CD (line 106 subtracts).
- disk.c, shared.c, given.c read whole. No fault found: sizes are asked without adding (drive_there, drive_fits), memory is emptied before it's given back, names may only be letters, numbers, - _ and points. drive_in itself doesn't ask "is it a CD, may the room write?": the callers must (chip: yes; BIOS: to look at).
- big.c, sweep.c, back.c read whole (back.c but for its last 5 lines). No fault found. The order of steps against a power cut holds: changes flushed, note under another name and read back, copy, compare, note away, changes away. Numbers from the note on the pendrive (which piece, which file) are looked at before use (back.c:52 "i >= 2 * BIG_FILES", back.c:100 "at >= size").
- walls/memory.c, the helpers: pieces begin at multiples of 2 MB. ram(p) is right for p; what goes on behind p only up to ram_run(p). So D1 can really happen: list at 2 MB * k - 4.
- bios/disks.c, pc.c, tools.c read whole. disk_moves asks for "may not write" and for the place of each page: right. Call 87 copies through ram_out/ram_in: right.
- bios/keys.c, bios.c, screen.c read whole. The ring of keys and the letters' screen can't be led out of their boxes (ring_spot, page & 7, y <= 24). disk_moves and the page tables walk (making/room.c:45) ask before each step.
- SUSPICION D2: screen.c, call 4f06 (length of a line) after 4f07 (where the picture begins): 4f06 doesn't ask whether beginning + lines still fit. To look at: view/modes.c, paint.c.
- SUSPICION D3: names of drives out of a save, longer than 50 letters, in bios_line (200 letters). To look at: keeping/load.c.
- D4, READ ONLY: one order to the CD may ask for up to 512 MB (8192 list lines of 64 KB, all to the same place). With a big CD on a slow pendrive Mantle is busy for many seconds, and no key gets through meanwhile.
- D2: NOT A FAULT. The painter asks for every single line whether it lies in the picture's memory (paint.c:66).
- D3: NOT A FAULT. load.c:49 cuts each name at 59 letters, and a disk's name must be a fine one (50) to be found. At most 183 of the 200 letters.
- Every "ram(" in Mantle looked at once more: all others stay inside one page, take one byte, or ask ram_run. Only the disk chip's list (D1) is left.
- D1: PROVED and mended in a96b7f7. Test: test/rooms/disks-seniors.sh ("SENIORS2 1"). Before: the list's line said 512 bytes, but behind the piece lay the number 16 of somebody else, and 16 bytes were carried. So the room could read 4 foreign bytes by counting (its number of bytes, and the bit "the last one"). After: 512, always.
- The same test throws two million dice at the chip and the BIOS's way in a room that may only read: order changed half way, restart during a transfer, two drives, lists over the border. Nothing was written, no box too small.
- QEMU hw/ide/core.c, atapi.c, pci.c searched and read in part: ide_sect_range_ok (core.c:410) asks without adding, as drive_there does, and is asked again for each step of a long transfer (core.c:965). While a transfer runs, new orders and doors are ignored (core.c:1324; 1250). Restart first stops the transfer, then resets (core.c:2150). The list is read with pci_dma_read (pci.c:248), a helper that crosses borders by itself: Mantle's D1 was exactly the lack of that. A list ends after one page (pci.c:244). The CD's reply is compared with the box each time (atapi.c:271).
- tests/qtest/ide-test.c, names of the tests: list too short, too long, no list; "no bus master" (Mantle: carry.c:97); zero heads or sectors (Mantle: ide_heads, ide_ring); flush without a drive. Mantle has an answer to each.
- QEMU, only the checks: scsi-disk.c:1748 and block/io.c:830 (place, count, and both together, each by itself; asked once more in the lowest layer, whoever calls), 9p.c:1868 (a name may not be empty, hold a "/" or be ".."; Mantle allows far less: name_fine). fdc-test.c, fuzz-sdcard-test.c: mistakes came from an order changed half way (a new block size, a new length) while the old counters stayed.
- An earlier worker's half-written test (/tmp/DISKS/t/p.c) holds more suspicions: D5, a save made while the shared folder is unplugged forgets that it must stay unplugged; D6, INS from an ordinary program into a page of the system; D7, INS to a page that isn't there in a room of 2 GB.
- D5: PROVED (the leftover test, against today's code). Room saved with the shared folder; another room changes the folder; go back: unplugged, right; save again; go back again: plugged in, though the old system still has its old picture of it, and one write wiped the folder's FAT. Why: load.c:55 doesn't keep the fingerprint when shared_put says no, so the next save has 0 = "in any case".
- D7: PROVED. NOWHERE is 0x7fffffff (room.c:44), and that's the last byte of a room of 2 GB. INS of single bytes to a page that isn't there writes there, and the byte from the disk is lost.
- D6: PROVED, but only inside the room: INS/OUTS look for the place, not for the rights in the room's own tree of pages. An ordinary program that its own system allows to use a port could write into that system's pages. No way out of the room, and such programs are the system's trusted ones. Not mended: it needs the rights of 64-bit pages too (page_says knows only 32 bits), and that's more than a small change.
- D4: with a small CD (all in memory) one order of 500 MB takes 0.09 seconds. Only a big one, read from the pendrive, stays slow.
- D5 mended in 78ea2eb, D7 in 72f53d1 (NOT_THERE in chips/decode.c had the same trouble: 7ffffff1), D6 after all in 3b1fd7b: chips/decode.c's decode_find already knows the rights, for 64 bits too, so many_bytes only has to ask it. Tests 3, 4, 5 in disks-seniors.sh: each failed before, holds after. On the bench: "DISK=linux" (Linux comes up, saves, restarts) and "DISKS=chip" are OK. Not tried: a Linux with a real IDE driver (DISKS=ata needs a kernel that isn't here).
- Power cut (test 6): 181 steps with a small disk, 159 with a big one in boxes. Each time the power goes, half of that write still arrives. Afterwards the disk is always all old or all new, never half, and always starts. Not covered: a pendrive that says "written" and wrote it in another order.

## The end list

### Lessons (from QEMU's disks)
1. Ask again at the moment the bytes move, not only when the order comes. Between the two, the room can change the drive, the place or the count.
2. Place and count: "count <= all - place", never "place + count <= all", because a sum can run over the biggest number and look small.
3. A place in the room's memory is only good for as many bytes as lie there in one row. Whoever takes more than one byte needs a helper that crosses borders (ram_out, ram_in, ram_run). That was D1.
4. A mark for "nothing" must be a number that can't be real. Look at it again each time the biggest size grows. That was D7.
5. What the hypervisor does in the program's place, it must also forbid in the processor's place: here the rights in the room's own tree of pages (the list that says what may be read and written, and by whom). That was D6.
6. When something is refused, keep the reason too. The next save needs to know why the folder is unplugged. That was D5.
7. Old counters are dangerous after a new order: put all of them back (QEMU's mistakes with floppies and SD cards came from there).
8. The lowest layer looks at place and size once more, whoever calls (block/io.c; in Mantle drive_fits).
9. A list written by the room must come to an end by itself, whatever stands in it.
10. For a disk that's changed for good: first the new pieces, then the note, then the copy, then the note away. And try it by cutting the power at every step.

### Faults
| | what | status |
|---|---|---|
| D1 | A line of the quick way's list (DMA: the chip fetches by itself) across two pieces of the room's memory: 4 bytes came from behind the piece. The room could find out part of them. | PROVED, mended in a96b7f7 |
| D5 | A save made while the shared folder is unplugged forgot why. The next time the folder was plugged in under a system that remembers the old one, and its files could break. | PROVED, mended in 78ea2eb |
| D6 | With INS (bytes from a port into memory) an ordinary program could write into its own system's pages, if that system lets it use the port. Only inside the room. | PROVED, mended in 3b1fd7b |
| D7 | In a room of 2 GB, "nowhere" was the room's own last byte. | PROVED, mended in 72f53d1 |
| D2 | Length of a picture's line after its beginning. | NOT A FAULT (paint.c:66) |
| D3 | Long names out of a save in the BIOS's first line. | NOT A FAULT (at most 183 of 200) |
| D4 | One order to a big CD can keep Mantle busy for many seconds, and no key gets through. In memory: 500 MB in 0.09 s. From a pendrive: not measured. | READ ONLY, open |

### What Mantle does right already
- Every transfer asks anew: is it there, may the room write? Two million dice in a read-only room wrote nothing.
- The BIOS's way asks the same as the chip's way.
- The box of the chip and the CD's answer are never left; a restart stops the transfer.
- "May the chip reach into memory at all" is asked, as in QEMU.
- Names: only letters, numbers, - _ and points.
- Memory of a disk is emptied before it's given back, so nothing of it reaches another room.
- Writing back holds against a power cut at each step.
- There's no floppy chip at all, so QEMU's floppy mistakes can't happen here.

### Files
- Mantle, whole: drives/{ide,orders,carry,cd,disk,shared,given,big,sweep,back}, bios/{disks,tools,keys,pc,bios,screen}. (screen.c without its comments.)
- Mantle, in part: walls/memory, making/room, keeping/load, view/{paint,letters}, chips/decode, web/net.
- QEMU, only searched, no file whole: hw/ide/{core,atapi,pci}.c, hw/block/fdc.c, hw/scsi/scsi-disk.c, block/io.c, hw/9pfs/9p.c, tests/qtest/{ide-test,fdc-test,fuzz-sdcard-test}.c.
- Not looked at: drives/was.c (only through test 6), hw/ide/ahci.c (Mantle has no such chip), the fuzz folder.
- Not tried: a Linux or Windows with a real IDE driver after D6 (DISKS=ata, test/rooms/drives.sh: it needs a kernel with drivers). Worth doing once before this goes to main.

NEXT: stage 2 is done. If somebody goes on: DISKS=ata and DISKS=cd on the bench with a real driver, then D4 with a big CD.
