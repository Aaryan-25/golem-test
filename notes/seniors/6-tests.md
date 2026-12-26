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

### Numbers (90 seconds of processor time each, only rooms, lines of mantle/ that can be reached: 10617)
- blind (native.sh): 5265 lines, 689 of 1077 functions
- learning, only rooms: 5077 lines, 681 functions. Not better in so short a time: it's slower, since it notes every step. Its strength is a long run that goes on where the last one stopped.

NEXT: measure with the saves and packets too; then a long run; commit the bench.
