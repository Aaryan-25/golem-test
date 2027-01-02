// mantle/keeping/fresh.c: nothing stays behind inside the processor
//
// The wall (mantle/walls/memory.c) keeps a room out of all memory that isn't its own. But a processor keeps copies of what it
// used last, to be quick, and it guesses what comes next, and starts on it before it knows.
// A clever program can measure such leftovers with a very exact clock, and work out something about whoever ran before. That was
// found in 2018 (Spectre, Meltdown), and more of it each year since.
//
// WHAT THE DELL'S PROCESSOR HAS OF THAT (Celeron N3350, "Goldmont", family 6, number 5c), from Intel's own list and Linux's:
//   not:  L1TF, MDS, "MMIO stale data", TAA, SRBDS, "swapgs", and the page trick that stops the whole PC (iTLB multihit)
//   yes:  RFDS (2024): numbers that lay in its boxes can be guessed at. Cure: a newer little program inside the processor ("microcode", it comes with the PC's BIOS), and the order verw before each way into a room
//   yes:  Spectre: one program can teach it wrong guesses, so that another one stumbles. Cure: forget all guesses between two rooms (IBPB), and don't use what a room taught it about where to return to
//   yes:  Meltdown: a program reads the memory of its own system. Only of its own: the wall isn't affected. So a room can only hurt itself with it
//
// WHAT'S DONE HERE
//   when a room begins, goes on, stands still or ends:  forget the guesses (if this processor can), and empty all fast stores into the memory. So the next one can't even find out how much was used
//   each time Golem lets the room go on:                verw (mantle/chips/orders.c). Golem's numbers are gone from the scratch places. (Without the newer microcode the order does nothing, and does no harm.)
//   each time the room stops:                           the list of "where do I return to" is filled anew
// The token isn't in memory at all while a room runs (golem/open/program.c). So even if somebody finds a new trick of this kind,
// it isn't there to be found. That's the best protection.
//
// TWO FAULTS THAT THE DELL DOESN'T HAVE, but many Core processors do (Intel's list: the Asus, family 6, number a5, has the first
// one, not the second):
//   the page that changes its size (iTLB multihit, 2018-12207): a room can stop the whole PC if its orders lie in lines of 2 MB of the wall. Cure: lines of one page each (wall_start, mantle/walls/memory.c)
//   L1TF (2018-3646): a room can guess what lies in the first fast store, whatever the wall says. Cure: that store is emptied at EACH way into the room, as Golem ran in between (fresh_way_in)
// The processor is asked for each of them. On one that hasn't got the fault, nothing is done.
//
// WHAT THIS CAN'T DO: prove that nothing is left. How warm the chip is, which rows of the memory chips are open, what future
// researchers find: nobody can rule that out.

// what this processor knows: 1 = forget the guesses, 2 = empty the first fast store, 4 = verw empties the scratch places, 8 = and
// those of RFDS, 16 = it says that RFDS doesn't concern it
u64 fresh_can;
u64 fresh_off;  // 1 = do nothing of all this. Only for measuring what it costs (mantle/trials/measure.c)
// fresh_look: which ways does this processor have to forget what another room left in it? The answer lies in fresh_can.
void fresh_look()
{
    fresh_can = 0; if (what_says(0, 0, 0) < 7) return; u64 d = what_says(7, 0, 3);
    if (d >> 26 & 1) fresh_can = 1; if (d >> 28 & 1) fresh_can = fresh_can | 2; if (d >> 10 & 1) fresh_can = fresh_can | 4;
    if (d >> 29 & 1) {
        u64 a = inside(0x10a);
        if (a >> 28 & 1) fresh_can = fresh_can | 8;
        if (a >> 27 & 1) fresh_can = fresh_can | 16;
    }
}
// fresh_as: what the processor shall be taken for. Only for measuring and for tests: 0 = as it is, 1 = as if it had both faults
// below, 2 = as if it had none, 4 (with 1) = as if it had no order of its own to empty the first fast store.
u64 fresh_as;
// fresh_more: a row of switches that says what this processor can do about leftovers (28: empty the first fast store; 29: it says
// by itself which faults it hasn't got).
u64 fresh_more() { if (what_says(0, 0, 0) < 7) return 0; return what_says(7, 0, 3); }
// fault_told: does it say by itself that it hasn't got this fault? (bit 0: L1TF; 3: somebody below us empties the store already;
// 6: the page that changes its size)
u64 fault_told(u64 bit) { if (!(fresh_more() >> 29 & 1)) return 0; return inside(0x10a) >> bit & 1; }
// fault_never: the small processors (Atom, and the Dell's) never had either of them, but the older ones can't say so. Any other
// one that doesn't say anything is taken for one that has them.
u8 fault_small[9] = { 0x37, 0x4a, 0x4c, 0x4d, 0x5a, 0x5c, 0x5f, 0x7a, 0x86 };
u64 fault_never()
{
    u64 who = what_says(1, 0, 0); u64 kind = (who >> 4 & 15) | (who >> 12 & 0xf0); if ((who >> 8 & 15) != 6) return 0;
    for (u64 i = 0; i < 9; i++) if (fault_small[i] == kind) return 1;
    return 0;
}
// fault_pages: can a room stop this PC with lines of 2 MB in the wall?   fault_store: can it guess what lies in the first fast
// store?
u64 fault_pages() { if (fresh_as) return fresh_as & 1; return !fault_told(6) && !fault_never(); }
// fault_store: see above.
u64 fault_store() { if (fresh_as) return fresh_as & 1; return !fault_told(0) && !fault_told(3) && !fault_never(); }
// fresh_way_in: how is the first fast store emptied at each way into the room? The processor can do it itself, as the very last
// thing before the room runs: the notebook has a list of its numbers to be set on the way in (200a says where, 4014 how many),
// and one line in it says "number 10b: 1". If it hasn't got that number, something else is read until nothing old is left: 64 KB
// in 16 pages, twice as much as such a store holds (fresh_reads).
u8 fresh_list[32]; u64 fresh_reads; u64 fresh_pages[16]; u64 fresh_sum;
void fresh_way_in()
{
    fresh_reads = 0; note_(0x4014, 0); if (fresh_off || !fault_store()) return;
    if (fresh_more() >> 28 & 1 && !(fresh_as & 4)) {
        u64 at = ((u64)fresh_list + 15) / 16 * 16; put64(at, 0x10b); put64(at + 8, 1);
        note_(0x200a, at); note_(0x4014, 1); return;
    }
    fresh_reads = 1;
    for (u64 i = 0; i < 16; i++) { fresh_pages[i] = page_new(); if (!fresh_pages[i]) fresh_reads = 2; }
}
// fresh_read: right before each way in: read those pages, if that's the way here. (Each page once first, so the processor knows
// where they lie. A question to the processor makes it finish what it began. And if there was no memory for them: empty all fast
// stores, which is slow, but right.)
void fresh_read()
{
    if (!fresh_reads) return;
    if (fresh_reads == 2) { order(DO_EMPTY, 0, 0, 0); return; }
    u64 s = 0;
    for (u64 i = 0; i < 16; i++) s = s + get64(fresh_pages[i]);
    what_says(0, 0, 0);
    for (u64 i = 0; i < 16; i++) for (u64 k = 0; k < PAGE; k = k + 64) s = s + get64(fresh_pages[i] + k);
    fresh_sum = s; what_says(0, 0, 0);
}
// fresh_edge: here one ends and another begins: a room, or Golem.
void fresh_edge()
{
    if (fresh_off) return;
    fresh_look();
    if (fresh_can & 1) order(DO_SET_INSIDE, 0x49, 1, 0);
    if (fresh_can & 2) order(DO_SET_INSIDE, 0x10b, 1, 0);
    order(DO_EMPTY, 0, 0, 0);
}
// fresh_show: say in words what this processor has.
void fresh_show()
{
    // (first a 0, then a question: then the version of its little program stands there)
    fresh_look(); order(DO_SET_INSIDE, 0x8b, 0, 0); u64 who = what_says(1, 0, 0); u64 version = inside(0x8b) >> 32;
    show((u8 *)"  the processor: "); show_hex(who, 6);
    show((u8 *)", its little program (microcode): "); show_hex(version, 4);
    show((u8 *)"\n    forget the guesses between two rooms: ");
    if (fresh_can & 1) show((u8 *)"yes"); else show((u8 *)"it can't");
    show((u8 *)"; empty its scratch places (verw): ");
    if (fresh_can & 8) show((u8 *)"yes, also its boxes (RFDS)");
    else if (fresh_can & 16) show((u8 *)"not needed (RFDS)");
    else if (fresh_can & 4) show((u8 *)"yes, but not its boxes (RFDS): that needs a newer BIOS");
    else show((u8 *)"it can't: that needs a newer BIOS");
    show((u8 *)"; the first fast store: ");
    if (fresh_can & 2) show((u8 *)"by itself\n"); else show((u8 *)"with all the others\n");
    show((u8 *)"    can a room stop the PC with big pieces of memory: ");
    if (fault_pages()) show((u8 *)"yes, so it only gets small ones"); else show((u8 *)"no");
    show((u8 *)"; can it guess at the first fast store (L1TF): ");
    if (fault_store()) show((u8 *)"yes, so that's emptied each time\n"); else show((u8 *)"no\n");
}
