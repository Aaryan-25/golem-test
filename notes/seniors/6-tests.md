# Stage 6: how QEMU tests itself, and a bench that learns

Begun 03:05. New: test/rooms/guided.c and guided.sh. native.c was cut into three pieces (begin_, disks_, one_room), so that both benches use the same room.

### How QEMU does it
1. "Most CVEs aren't special to virtual PCs. They are simply C mistakes": a box too small, memory used after it was given back, a sum that runs over, a text used as a pattern (secure-coding-practices.rst). So the memory guards (ASAN) are the most useful tester of all.
2. Every number from the room, from a file, or from the net is a lie until it's looked at. The example there: a chip with two units, and the room chooses unit 200.
3. The room does things in the wrong order: starts a chip that isn't ready, changes its numbers while it works.
4. A save can come from somebody else. Loading must look at every number.
5. What a chip reads from the room's memory is copied first, then looked at, then used: never read twice. (With several processors the room could change it in between. Mantle's room stands still meanwhile.)
6. The learning fuzzer (generic_fuzz.c): it sees which lines were reached and keeps what reached new ones. Its best idea: whenever a chip fetches something from the room's memory, the next bytes of the fuzzer are put there just before. So it needn't guess where a chip will look. Each place only once per step, or it would find mistakes that no real room can cause.
7. Each try begins with the same PC; otherwise what was found can't be repeated. A found case is made small and becomes a test that stays (tests/qtest).
8. Builds have -ftrivial-auto-var-init=zero (forgotten numbers on the stack are 0) and -fzero-call-used-regs (what a function leaves in the processor's boxes is wiped).
9. CI: one build with the thread guard, one with coverage, and each fuzzer runs at least once on each change, so that the fuzzers themselves can't rot. (Mantle's own dice bench had rotted once: SENIORS-REPORT.md.)
10. security.rst: only parts marked "secure" are promised to hold. A crash that needs the room's own kernel is no hole there, only a mistake. Mantle is stricter: a room may never stop Golem.

### Our bench
- The row of bytes takes the place of the dice; idea 6 is in it too (ram, in guided.c).
- Every 32nd try is done twice, with other rubbish in fresh memory. The room must hear the same both times. So a leak of Golem's memory into the room, or of one of its addresses, is found too, which the guards alone don't see.

- Three kinds of tries (the first byte says which): a room; a damaged save; wild packets (the two last ones use Mantle's own attacks, so the learning part steers them too).
- Tried whether the bench finds anything: a mistake was planted in a copy (reading a card that isn't there told the room a place in Golem's memory). Found.
- Its first alarms were its own mistakes: the pretend firmware's dice weren't put back between two tries.
- Read by eye, whole: keeping/source.c, drives/given.c, drives/was.c, and most of web/lines.c, keeping/last.c, keeping/saves.c. No new fault there.

### Numbers (90 seconds of processor time each; mantle/ has 10617 lines that can be reached, in 1077 functions)
| | lines | functions |
|---|---|---|
| blind (native.sh, 230 rooms) | 5265 (50 %) | 689 |
| learning, only rooms as in native.sh | 5077 (48 %) | 681 |
| learning, with damaged saves and wild packets too | 6332 (60 %) | 794 |
| the same after a longer run (12 minutes, other tries first; last moments and staying disks too) | 6934 (65 %) | 856 |

With the same rooms the learning one isn't better in 90 seconds: noting every step makes it slower. What helps is that it also tries saves and packets, and that it goes on where the last run stopped.
- A second planted mistake (ram_fits says yes to pieces that go over the room's end): the learning bench found it in under 70 seconds, 100 blind rooms didn't. Both now aim lists more often at the room's last bytes.

### Read by eye, because neither bench reached them
keeping/{source,swap,saves,last}, drives/{given,was,back}, walls/rights, web/lines (most): every place that takes a number from a file asks first. No fault. Since then the bench reaches source, swap, last, was, back and the list of saves too.

### The 25 biggest pieces of mantle/ that neither reaches (215 in all; in brackets: script, lines)
tries_test(trials/tries,157), efi_main(start,149), room_session(view/typing,128), attack(walls/attack,82), seek_test(trials/seek,72), attack_big(walls/broken,84), attack_settings(walls/broken,76), net_test(trials/link,61), net_try(trials/net,79), linux_test(making/linux,62), lie_test(making/lie,45), proof_all(walls/proof,40), keys_test(view/screen,46), attack_wipe(walls/proof,46), room_test(start,40), first_room(making/first,39), room_give(drives/given,31), measure_work(trials/measure,36), look(chips/look,39), disk_test(bios/bios,37), may_report(walls/may,32), may_set(walls/rights,41), disk_new(drives/back,28), linux_start(making/linux,28), fat_name(making/golem,30)

Nearly all of these are Mantle's own tests, commands you type, or ways to start. What takes something from outside: room_give (a file of yours becomes a CD: read whole), may_set and may_text (settings files: read whole), memory_look, disk_new (your words). No fault seen by reading.

### Faults
None proved in this stage. The last run: 51595 tries in 2 times 700 seconds (29288 with one piece of memory, 22307 with TIGHT=1), nothing found. That doesn't mean there is nothing.

### What the bench can't see
- The parts' extra memory is one piece of 12 MB. A chip that writes into another chip's place inside it isn't noticed by the guards (only net_attack looks at the neighbours).
- Real processor, real time, real firmware: nothing of that is in it.
- A big disk in pieces (big_changes, back_left) is reached by the blind dice, not by the learning ones yet.
- The damaged note of a disk that stays (.back.list) was never refused in a try that was measured: that way was only read (back_fits).

### Files
- Mantle, whole: keeping/{source,saves}, drives/{given,back,was} (was: without its first lines), walls/rights (without the comments). In part: keeping/{swap,last,load}, web/{lines,door}, trials/nasty, walls/{attack,wishes,tricks,broken}, making/{room,uefi}, bios/disks.
- QEMU, whole: secure-coding-practices.rst. In part: security.rst (nearly all), fuzzing.rst, generic_fuzz.c (60 to 420). Searched: meson.build, .gitlab-ci.d.
- Not built or run again in this stage: builder/build.sh and test/compiler.py, because nothing in mantle/ was changed.

NEXT: stage 6 is done. If somebody goes on: let guided.sh run for hours on GitHub (the workflow file is ready, outside the repo), and give it a big disk.
