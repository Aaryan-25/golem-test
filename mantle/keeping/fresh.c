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
}
