# Stage 3: memory walls, processor, reading the room's orders

## Mantle, read whole (each one line by line)
- walls/memory.c: fits without adding (101); wild places get one shared page of ones, never executable; the wall's tree is made of clean pages, so an empty line is really 0 (that's the measure against L1TF: a leak where a "not there" line still points at real memory). When 4096 table pages are used up the room ends, Mantle doesn't. No fault. Question W1: lines of 2 MB that may be run (199): on some Intel processors a room can stop the whole PC with those (iTLB multihit: the store of addresses for orders finds two answers at once). Look at wall_big.
- chips/orders.c: verw before going in, 32 dummy returns after coming out, XCR0 (which big boxes are on) put back before the room's boxes are put away. No fault. Question W2: who puts back cr2, the debug boxes, and the speculation number (MSR 0x48)?
- chips/look.c, chips/extra.c: no fault.

- chips/numbers.c: every number that goes into the real processor is looked at first (18, 47, 80, 113). Which big boxes: only 1, 2 and 4, and 4 only with 2. No fault.
- keeping/notebook.c: bitmaps right (which numbers the room may touch alone: 1 bit each, and all ports stop it). Two endless mistakes (1 and 17) and "broken part" (18) wake Mantle, as KVM does since 2015. Note W5 (READ ONLY): wall_forget (219) forgets nothing if the processor only knows the narrow kind of "forget the wall"; no known Intel processor is like that.
- keeping/fresh.c: right for the Dell. Note W6 (READ ONLY, only for other processors like an older Core): against L1TF (the room writes a "not there" line with any real place in it, and guesses what lies in the first fast store) KVM empties the first fast store before EACH way into the room; Mantle only when a room begins, stands still or ends.
- making/room.c, chips/steps.c, making/run.c to 150. SUSPICIONS:
  - W3: surprised() (room.c:24): a program in the room turns on "tell me at each step" (TF), then "mov ss" and right after it the one-byte order int1. The room stops with "not now" (NOT_NOW, 2) still on; Mantle puts mistake 1 in; the processor refuses such a mix (it wants a note about the step too): the whole room ends as "refused". KVM had that mistake until 2022. An ordinary program could so end its whole system.
  - W4: rest_inside (run.c:26) never looks WHY the processor came back: a broken part (18) while the room rests is never said, and the flag "I'm just telling" stays on: the next one stops the whole PC.
  - W7: does a call to the BIOS (vmcall, room.c:220) ask which program calls? Look at bios_called.
  - W8 (only the room hurts itself): step_over doesn't cut the place to 32 bits.

- chips/decode.c, plugs.c, power.c, chips.c (now whole), making/run.c (whole), making/uefi.c, start.c (whole except the last lines): SUSPICIONS:
  - W9: steps.c decode_row (31): when Mantle does "movs" (copy one piece of a row) for the room, it looks up only the FIRST byte's page. A piece of 2 to 8 bytes that crosses a page then goes to the page that lies next to it in the memory, not to the one that the program's tree names: an ordinary program that may touch the old screen's memory could read and write up to 7 bytes in a neighbour's page, also its system's. Same kind as D6.
  - W10: notebook.c:123 CR4_NOT_YOURS (which switches of the third row the room may not turn alone) is written down but used nowhere; line 135 only guards 18, 13 and 6.
  - W11: room.c:59 and decode.c:96 say "p + 8 > room_size", though lines of the old tree have only 4 bytes: the very last line of a table in the room's last page counts as "not there".
  - W7 is so on purpose: calls to the BIOS out of protected mode are refused; in the old 16-bit way inside a newer system (V86) they are let through, because EMM386, Windows 95 and XP need that. An old DOS program inside XP could so reach the disk past XP. On a real PC the BIOS's own port orders would be stopped there. READ ONLY, the owner's choice; closing it would probably break Windows 3.1/95.
  - Only notes: the room's own pages aren't marked "used" and "written on" when Mantle writes there for it (KVM does mark them); the switch SMAP ("the system itself may not touch a program's pages by mistake") isn't asked. Both only inside the room.

- W3 tried on Bochs: a room with "tell me at each step", mov ss, int1. Bochs neither notes "not now" there nor refuses the mix, so it can't be proved here: READ ONLY (KVM's own fix from 2022 describes exactly this for real processors). The mend, if somebody can try it on the Dell: in surprised(), before putting the mistake in: note_(NOT_NOW, noted(NOT_NOW) & 0xfffffffc). Tried on the bench: it does no harm.
- W10: beside processor_says: the room isn't told of PKU (22), LA57 (12), CET (23), KL (19) and so on, but may switch them on if the processor has them.

- W10 PROVED on Bochs (CPU=corei7_icelake_u): the first room turns on switch 22 and writes 12345678 into the box of its page rights (PKRU); the next room turns it on and reads 12345678 there. Not on the Dell: its processor hasn't got that box.
- W4 and W11 PROVED with the pretend processor (test/rooms/walls-seniors.sh). Mends are in the working copy, not committed yet.

- W9 PROVED (walls-seniors.sh, test 4) and mended in the working copy.
- W12 PROVED: test/rooms/decode.sh tested nothing any more since the room's memory may lie in pieces: "0 orders the same, 376404 not understood". Mended in the test itself: now 376404 the same, 0 wrong.

- All checks went well after the mends: NATIVE 1, OK: rooms, ATTACK 1 (150 nasty rooms), SENIORS1/2/3 1, OK: decode (376404 orders), OK: the compiler, the guides. Commits: W12 e6fb683, W11 5791e43, W4 1c027db, W10 4b0583a, W9 ab064d4.


## THE END OF STAGE 3

### Lessons (from QEMU, and from KVM, the room maker inside Linux)
1. What the program names is a place in ITS tree of pages (the list that says where each page really lies). Two pages side by side there can lie anywhere in the memory. So copy up to the edge of the page, then look the next page up anew (target/i386/emulate/x86_mmu.c, x86_write_mem_ex). That was W9.
2. Ask who wants it (the system or a program) at each page, not only at the first.
3. Look WHY the processor came back after every way into the room, also after the small side door for resting. That was W4.
4. What the room isn't told of, it must not be able to switch on. Telling "you haven't got it" (CPUID, the processor's list of what it can do) isn't a wall. That was W10.
5. Whatever a room can switch on must be emptied or put away between two rooms; if nobody does that, the switch must stay off.
6. Which big boxes are on (XCR0) is the room's wish, and must be cut down to what's allowed before the processor gets it. QEMU does the same.
7. If the processor was just telling the room something when it stopped, tell it again (hvf.c, hvf_store_events). Mantle does.
8. Each part says which sizes it takes, and at which places (system/memory.c:1343). Whoever doesn't have such a list must look in each part.
9. A part that's being used shall not be used again from within its own work (system/memory.c:547): a card that writes into its own switches. In Mantle that can't happen: ram() only ever leads to the room's memory.
10. A chain of pieces from the room is fetched piece by piece, and each piece is looked at again (dma-helpers.c).
11. A test that understands nothing must say NO. decode.sh printed "0 the same, 0 wrong" and nobody noticed. That was W12.
12. A line in a table is 4 or 8 bytes long: ask for the real length at the end of the memory. That was W11.

### Faults
| | what | status |
|---|---|---|
| W9 | movs on the edge of a page, with the old screen's memory at the other end: up to 7 bytes were read from, or written into, the page that lies next to it, also the system's own. Only inside the room. | PROVED, mended in ab064d4 |
| W10 | A room could turn on switches it isn't told of. With one (22, PKU) the next room read what the last one had left in a box (seen on Bochs as a newer processor). The Dell's processor hasn't got that box. | PROVED, mended in 4b0583a |
| W4 | A part of the PC broke while the room rested: nobody was told, and the next time would have stopped the whole PC. | PROVED with the pretend processor, mended in 1c027db |
| W11 | The last line of a 4-byte table in the room's last page counted as "not there". | PROVED, mended in 5791e43 |
| W12 | The test decode.sh tested nothing any more. | PROVED, mended in e6fb683 |
| W3 | TF, mov ss, int1: an ordinary program could perhaps end its whole room. | READ ONLY: Bochs doesn't have that rule. Mend written above |
| W6 | Against L1TF the first fast store is emptied only when a room begins, stands still or ends, not each time it goes in. The Dell doesn't have L1TF. | READ ONLY, matters only on older Core processors |
| W1 | Lines of 2 MB that may be run: on some Core processors (not the Dell) a room can stop the whole PC with them. | READ ONLY |
| W5 | wall_forget does nothing if the processor only knows the narrow kind of forgetting. | READ ONLY, no such processor known |
| W7 | A 16-bit program inside a newer system can call the room's BIOS past that system. | READ ONLY, on purpose (Windows 95, EMM386) |
| W8 | step_over doesn't cut the place to 32 bits. | READ ONLY, the room hurts only itself |
| | "Used" and "written on" marks in the room's own pages, SMAP, the ends of memory parts: not looked after when Mantle does an order for the room. | READ ONLY, only inside the room |
| W2 | Debug boxes, cr2, the speculation number. | NOT A FAULT: the debug boxes are changed around a room (run.c:81), cr2 means nothing to Golem, and the room can't reach number 0x48 |

### What Mantle does right already
- Everything in the wall's tree comes clean, and an empty line is 0. Wild places share one page of ones that can never be run.
- The two mistakes that repeat for ever (1 and 17) and "broken part" (18) wake Mantle.
- All ports and nearly all of the processor's numbers stop the room. The free ones are the room's own, and are looked at before they go in.
- The first row's "leave the fast store off" is only pretended.
- Main switches that don't fit together are refused, before the processor would refuse the whole room.
- Its return list is filled, verw empties the scratch places, the guesses are forgotten between two rooms.
- Unknown reasons end the room, never Mantle. A call that nobody can cover (NMI) is counted, and the room goes on.
- The decoder does 376404 random orders exactly as the real processor, reads at most 15 bytes, and stops at each page's edge, so no row can keep Golem busy.

### Files
- Mantle, whole: walls/memory, chips/{orders,look,extra,numbers,chips,decode,steps,power,plugs}, keeping/{notebook,fresh}, making/{room,run,uefi}. start.c: whole but for its last lines. In part: chips/{parts,apic}, keeping/note, bios/bios, walls/tricks.
- QEMU, only searched, no file whole: target/i386/emulate/x86_mmu.c (most of it), target/i386/hvf/hvf.c, system/{memory,physmem,dma-helpers}.c, target/i386/kvm/kvm.c (a few words only).
- Not looked at: target/i386/emulate/{x86_decode,x86_emu}.c (decode.sh against the real processor says more), hvf/{x86,x86_cpuid,vmx}.
- Not tried: anything on a real VT-x processor. Bochs isn't as strict as a real one (W3).

NEXT: stage 3 is done. If somebody goes on: W3 on the real Dell (a small room with TF, mov ss, int1), then W6 before Mantle runs on another processor than the Dell's, and DISKS=ata with a real driver (from stage 2).
