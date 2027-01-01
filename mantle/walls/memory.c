// mantle/walls/memory.c: the room's memory, and the wall around it
//
// A room gets a piece of the real memory, and believes that it's all the memory there is, starting at place 0. The processor has
// a list for that (EPT): for each page (4096 bytes) of the room it says which real page that is. What isn't on the list doesn't
// exist for the room: not Golem, not the token, nothing.
//
// The list is a tree with four floors. Each table has 512 lines of 8 bytes. The place the room asks for is cut into four numbers
// of 9 bits, one for each floor.
//
// WHEN THE ROOM REACHES OUTSIDE its memory, the processor stops it and wakes Mantle. A real PC gives rubbish there (all ones),
// and carries on. So does Mantle: it notes "refused", and gives the room a page of rubbish at that place. All such places get the
// same page, so there's nothing to find.

enum { PAGE = 4096, PAGES_MOST = 4096 };
u64 *pages_taken; u64 pages_count;                         // every single page taken for this room, to give back afterwards
u64 no_memory;                                             // 1 = there wasn't enough
// page_new: one clean page from the firmware, at a place that can be divided by 4096.
u64 page_new()
{
    u64 p = 0; if (pages_count >= PAGES_MOST || ask(boot, 40, 0, 2, 1, (u64)&p, 0, 0)) { no_memory = 1; return 0; }
    fill((u8 *)p, 0, PAGE); pages_taken[pages_count] = p; pages_count++; return p;
}

u64 room_at, room_size;                                    // where the room's memory really is, and how big
u64 wall_top, rubbish;                                     // the first table of the tree, and the page of rubbish
// (ordinary: memory the processor may keep in its fast store (48), whatever the room's own trees of pages say about it (64).
// Golem uses the same memory as ordinary, and if two disagree about that, the handbook warns that the PC may stop)
enum { MAY_READ = 1, MAY_WRITE = 2, MAY_RUN = 4, ORDINARY = 112 };

// wall_line: find the line for this place of the room, and make the tables on the way if they aren't there. 0 = no memory.
// A line of the third table may stand for 2 MB in one piece (it has the bit 128): that's quicker for the processor. If somebody
// wants one page out of it, it's cut into its 512 pages first.
enum { IN_ONE = 128, PAGE_BIG = 2097152 };
// wall_down: walk down the wall's tree to the line for this place in memory. 0 = there's none.
u64 wall_down(u64 place_, u64 to)                          // "to": how far down. 0 = to the last floor, 1 = to the lines for 2 MB
{
    u64 table = wall_top;
    for (u64 floor = 3; floor > to; floor--) {
        u64 at = table + (place_ >> (12 + floor * 9) & 511) * 8; u64 is = get64(at);
        if (!is || is & IN_ONE) {
            u64 p = page_new(); if (!p) return 0;
            if (is) for (u64 i = 0; i < 512; i++) put64(p + i * 8, ((is ^ IN_ONE) + i * PAGE) | MAY_RUN);
            put64(at, p | MAY_READ | MAY_WRITE | MAY_RUN);
        }
        table = get64(at) & 0xffffffffff000;
    }
    return table + (place_ >> (12 + to * 9) & 511) * 8;
}
// LINES OF 2 MB THAT MAY BE RUN. Some processors (Intel's Core of those years; the Dell's isn't one of them) can stop the whole PC
// when a place that is being run has a line of 2 MB and one of 4 KB at the same time ("iTLB multihit"). A room could bring that
// about on purpose. So on those the big lines may be read and written, but not run (big_runs, mantle/keeping/fresh.c). When the
// room wants to run something there, the processor wakes Mantle, and the line is cut into its 512 small ones, which may be run
// (wall_down does that). KVM does the same.
u64 big_runs(); void wall_forget();
u64 wall_cuts;                                             // how often that happened (for tests)
// wall_runs: the room wanted to run what lies at this place. 1 = now it may.   0 = that isn't its memory.
u64 wall_runs(u64 place_);
// wall_line: the line of the wall that belongs to this place.
u64 wall_line(u64 place_) { return wall_down(place_, 0); }

// THE ROOM'S MEMORY MAY LIE IN SEVERAL PIECES. The firmware uses a little memory here and there, so 2 GB in one row may not be
// free, though all of it together is. The room never notices: the wall's list says for each page where it really is. But Mantle
// has to look, when it reads or writes there itself. room_at is where the first piece is (always the biggest, and at least the
// first 64 MB of the room, or all of a smaller one: so everything that lies low, a BIOS, a letters' screen, the tables, can be
// counted from room_at). For any other place there's ram(p).
// Where the pieces are, and how many pages each has, stands in the room's note, to give them back: the first at NOTE_RAM, the
// others from NOTE_PIECES on, 16 bytes each. Each piece begins, for the room, at a place that can be divided by 2 MB, for the
// lines above. The firmware doesn't promise that; so a little more is taken each time, and what's too much at the front stays
// unused.
// (the last: so much must be left for Golem when a room had to be put together)
enum { PIECES = 15, PIECE_FIRST = 67108864, PIECE_LEAST = 4194304, PIECE_SPARE = 33554432 };
// (the last two: mantle/drives/disk.c, mantle/keeping/notebook.c)
u64 piece_note(u64 i); u64 wall_big(); u64 ram_run(u64 p);
// room_most: how big a room may be.
u64 room_most() { return 0x80000000; }
// for each piece: where it is, and which place of the room it begins with; how many pieces; how long the first one is
u64 ram_at[15]; u64 ram_from[15]; u64 ram_many; u64 room_first;
// ram_none: the room has no memory that could be reached.
void ram_none() { room_at = 0; ram_many = 0; room_first = 0; }
// ram_right: THE SECOND GUARD. The list is done: measure it once more, against what the firmware really gave. Each piece has to
// lie whole inside its own, and all together have to be the room, without a gap. Everything else believes this list: the wall,
// and every part that reaches into the room. So it asks in its own way, and doesn't take over any number from above it.
u64 ram_right()
{
    u64 all = 0;
    for (u64 i = 0; i < ram_many; i++) {
        u64 is = ram_run(ram_from[i]); u64 from = get64(piece_note(i)); u64 to = from + get64(piece_note(i) + 8) * PAGE;
        if (ram_from[i] != all || !is || ram_at[i] < from || ram_at[i] > to || is > to - ram_at[i]) return 0;
        all = all + is;
    }
    return ram_many && all == room_size;
}
// ram_look: read the note, and work out where each piece begins and ends. 0 = the list isn't right. Then nobody gets at it.
u64 ram_look()
{
    u64 from = 0; ram_many = 0; room_at = 0; room_first = 0;
    while (ram_many < PIECES && from < room_size) {
        u64 all = get64(piece_note(ram_many)); u64 n = get64(piece_note(ram_many) + 8); if (!all) { ram_none(); return 0; }
        u64 at = (all + PAGE_BIG - 1) / PAGE_BIG * PAGE_BIG; u64 fits = n * PAGE - (at - all);
        u64 size = fits / PAGE_BIG * PAGE_BIG;
        // (the last piece: the odd rest goes in too, if there's really room for it. Before 1 Jan 2027 this only looked whether
        // less than 2 MB were missing. But a room of 65 MB may have its last MB in a piece of its own, and then the first piece
        // was believed to be longer than it is: up to 2 MB behind it, which belong to somebody else, were the room's)
        if (fits >= room_size - from) size = room_size - from;
        ram_at[ram_many] = at; ram_from[ram_many] = from; if (!ram_many) { room_at = at; room_first = size; }
        from = from + size; ram_many++;
    }
    if (ram_right()) return 1;
    ram_none(); return 0;
}
// ram: where in our memory is this place of the room?   ram_run: how many bytes lie there in one row? (Whoever asks has looked
// before that the place is in the room at all. If not: the page of rubbish.)
u64 ram(u64 p)
{
    if (p < room_first) return room_at + p;
    if (p >= room_size || !ram_many) return rubbish;
    u64 i = ram_many - 1; while (p < ram_from[i]) i--;
    return ram_at[i] + p - ram_from[i];
}
// ram_run: how much of the room's memory lies in one piece from here on.
u64 ram_run(u64 p)
{
    if (p >= room_size) return 0;
    for (u64 i = 1; i < ram_many; i++) if (p < ram_from[i]) return ram_from[i] - p;
    return room_size - p;
}
// ram_out: n bytes of the room into our memory.   ram_in: the other way round. They may lie across two pieces. 0 = that's not all
// in the room.
// ram_fits: do n bytes from this place on lie in the room's memory?
u64 ram_fits(u64 p, u64 n) { return p <= room_size && n <= room_size - p; }
// ram_out: copy out of the room's memory. It may be cut into pieces.
u64 ram_out(u64 p, u8 *to, u64 n)
{
    if (!ram_fits(p, n)) return 0;
    while (n) {
        u64 k = ram_run(p);
        if (k > n) k = n;
        copy(to, (u8 *)ram(p), k); to = to + k; p = p + k; n = n - k;
    }
    return 1;
}
// ram_in: copy into it.
u64 ram_in(u64 p, u8 *from, u64 n)
{
    if (!ram_fits(p, n)) return 0;
    while (n) {
        u64 k = ram_run(p);
        if (k > n) k = n;
        copy((u8 *)ram(p), from, k); from = from + k; p = p + k; n = n - k;
    }
    return 1;
}
// ram_fill: fill all of it.
void ram_fill(u64 v) { for (u64 i = 0; i < ram_many; i++) fill((u8 *)ram_at[i], v, ram_run(ram_from[i])); }

// memory_take: take the room's memory, all clean. 0 = there isn't enough.   First in one piece. If that's refused: the biggest
// piece there is (found by halving: is there one of half the size? of three quarters? ...), then the biggest one for the rest,
// and so on.
// piece_try: ask the firmware for one piece of this size.
u64 piece_try(u64 size, u64 *all) { *all = 0; return !ask(boot, 40, 0, 2, (size + PAGE_BIG) / PAGE - 1, (u64)all, 0, 0); }
// piece_give: give one piece back to the firmware.
void piece_give(u64 all, u64 size) { ask(boot, 48, all, (size + PAGE_BIG) / PAGE - 1, 0, 0, 0, 0); }
// pieces_give: give all back.
void pieces_give()
{
    for (u64 i = 0; i < PIECES; i++) {
        u64 n = piece_note(i);
        if (get64(n)) ask(boot, 48, get64(n), get64(n + 8), 0, 0, 0, 0);
        put64(n, 0); put64(n + 8, 0);
    }
    room_at = 0; ram_many = 0; room_first = 0;
}
// pieces_take: take the memory for a room of this size, in as many pieces as it needs, without wiping it.
u64 pieces_take(u64 size)
{
    for (u64 i = 0; i < PIECES; i++) { put64(piece_note(i), 0); put64(piece_note(i) + 8, 0); }
    room_size = size; room_at = 0; ram_many = 0; room_first = 0; u64 left = size; u64 i = 0;
    u64 all = 0;
    if (!size || size > room_most()) return 0;
    while (left) {
        u64 now = left;
        if (!piece_try(now, &all)) {
            u64 low = PIECE_LEAST; if (!i) low = PIECE_FIRST;
            if (i + 1 >= PIECES || low >= left) { pieces_give(); return 0; }
            low = low / PAGE_BIG; u64 high = left / PAGE_BIG;
            while (high - low > 1) {
                u64 half = (low + high) / 2;
                if (piece_try(half * PAGE_BIG, &all)) {
                    piece_give(all, half * PAGE_BIG); low = half;
                } else high = half;
            }
            now = low * PAGE_BIG; if (!piece_try(now, &all)) { pieces_give(); return 0; }
        }
        put64(piece_note(i), all); put64(piece_note(i) + 8, (now + PAGE_BIG) / PAGE - 1); left = left - now; i++;
    }
    if (i > 1) { if (!piece_try(PIECE_SPARE, &all)) { pieces_give(); return 0; } piece_give(all, PIECE_SPARE); }
    if (!ram_look()) { pieces_give(); return 0; }
    return 1;
}
// memory_take: take memory for a room, and wipe it.
u64 memory_take(u64 size) { if (!pieces_take(size)) return 0; ram_fill(0); return 1; }
// memory_sizes: for "mantle check": how big a room could be now, tried for real, and in how many pieces it would lie. (Taken, and
// given back at once.)
u64 note_new(); void note_wipe();                          // further down: mantle/keeping/note.c
void memory_sizes()
{
    if (!note_new()) return;
    for (u64 mb = room_most() / 1048576; mb >= 512; mb = mb - 256) {
        if (!pieces_take(mb * 1048576)) continue;
        show((u8 *)"  the biggest room now: "); show_number(mb); show((u8 *)" MB, in ");
        show_number(ram_many); show((u8 *)" piece");
        if (ram_many > 1) show((u8 *)"s");
        show((u8 *)" (the first one "); show_number(room_first / 1048576); show_line((u8 *)" MB)");
        pieces_give(); note_wipe();
        return;
    }
    show_line((u8 *)"  a room of 512 MB doesn't fit now"); note_wipe();
}
u64 outside_lines[4]; u64 outside_count;                   // the places where it may write for one step
// wall_start: write the list for the room's memory.
u64 wall_start()
{
    outside_count = 0; pages_count = 0; no_memory = 0; pages_taken = (u64 *)take(PAGES_MOST * 8); if (!pages_taken) return 0;
    wall_top = page_new(); rubbish = page_new(); if (no_memory) return 0;
    fill((u8 *)rubbish, 255, PAGE); u64 big = wall_big(); u64 p = 0; u64 how = MAY_READ | MAY_WRITE | MAY_RUN | ORDINARY;
    u64 how_big = how | IN_ONE; if (big && !big_runs()) how_big = how_big ^ MAY_RUN;
    while (p < room_size) {
        u64 l = 0;
        if (big && p % PAGE_BIG == 0 && p + PAGE_BIG <= room_size && ram_run(p) >= PAGE_BIG) {
            l = wall_down(p, 1); if (!l) return 0; put64(l, ram(p) | how_big); p = p + PAGE_BIG; continue;
        }
        l = wall_line(p); if (!l) return 0; put64(l, ram(p) | how); p = p + PAGE;
    }
    return 1;
}
// (wall_runs, from above. The line may be cut already, because one page out of it was needed, and the processor still remembers
// the big one: then it only has to forget that.)
u64 wall_runs(u64 place_)
{
    if (place_ >= room_size) return 0;
    u64 l = wall_line(place_); if (!l) return 0; if (!(get64(l) & MAY_RUN)) return 0;
    wall_cuts++; wall_forget(); return 1;
}
// wall_stop: the list isn't needed any more. The room's memory stays. (These pages are wiped too: the room may have written into
// the page of rubbish.)   memory_wipe: the room is thrown away: everything in it is wiped, and then the memory goes back.
void wall_stop()
{
    if (!pages_taken) return;
    while (pages_count > 0) {
        pages_count--; fill((u8 *)pages_taken[pages_count], 0, PAGE);
        ask(boot, 48, pages_taken[pages_count], 1, 0, 0, 0, 0);
    }
    give((u8 *)pages_taken); pages_taken = 0;
}
// memory_wipe: wipe it, and give it back.
void memory_wipe() { if (room_at) { ram_fill(0); pieces_give(); } }

u64 outside_one_step();                                    // further down: mantle/keeping/notebook.c
u64 plugs_answer(u64 place_);                              // further down: mantle/chips/plugs.c
u64 refused; u64 refused_at;                               // how many times the room reached outside, and where the last time
// outside: the room reached for a place that isn't its own. 1 = it got rubbish, and may go on. 0 = it tried to run rubbish, or
// there's no memory left.
u64 outside(u64 place_, u64 how)
{
    refused++; refused_at = place_; if (how & 4) return 0;
    u64 l = wall_line(place_);
    if (!l) return 0;
    u64 had = get64(l);
    if (had && ((had & 0xffffffffff000) != rubbish || !(how & 2) || had & MAY_WRITE)) return 0;
    // Reading gives ones. WRITING is trickier: on a real PC what is written there is gone, and reading still gives ones. So the
    // page may only be read. If the room writes, it may do so for one single step (27: "wake me after the next one"), and then
    // the page is made of ones again. (An old processor without that: then what is written stays, in the one page that all these
    // places share.)
    // (READING at a part's own place, while the part is off, or with an order that Mantle can't read: the page is lent for one
    // step too. If it stayed, the room would only find ones there when the part is on again)
    if (!(how & 2)) {
        put64(l, rubbish | MAY_READ | ORDINARY); if (!plugs_answer(place_)) return 1;
    } else put64(l, rubbish | MAY_READ | MAY_WRITE | ORDINARY);
    if (outside_one_step() && outside_count < 4) {
        outside_lines[outside_count] = l; outside_count++;
    }
    return 1;
}
