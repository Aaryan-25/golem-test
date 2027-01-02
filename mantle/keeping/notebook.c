// mantle/keeping/notebook.c: the notebook where the processor reads how the room is
//
// The processor keeps a notebook for each room (it's called a VMCS): one page, which only it can read. Every line has a number,
// from its handbook. It has four parts:
//   THE ROOM     how the processor's boxes are inside the room, written back each time the room stops
//   GOLEM        how they must be when it comes back to us
//   THE SWITCHES when the room must be stopped, and what it may do by itself
//   THE REASON   why it stopped, and more about that

// note_: write one line into the processor's notebook about the room (the VMCS).
void note_(u64 line_, u64 value) { order(DO_WRITE, line_, value, 0); }
// noted: read one.
u64 noted(u64 line_) { return order(DO_READ, line_, 0, 0); }

u64 extra(u64 at);                                          // further down: mantle/chips/extra.c
// the interrupt chip inside the processor (mantle/chips/apic.c); one page behind it lie the processor's own numbers as the room
// set them:
enum { APIC_PAGE = 0x450000,
       OWN_RANGES = 0, OWN_FIXED = 16, OWN_REST = 27, OWN_SHIFTED = 28, OWN_SWITCH = 29, OWN_CACHE = 30, OWN_KINDS = 31,
           OWN_APIC = 32, OWN_DEADLINE = 33, OWN_WATCH = 34
       };
// own: the page of the chip inside the processor that belongs to this room.
u64 own(u64 i) { return get64(extra(APIC_PAGE + 4096 + i * 8)); }
// own_put: write one of our own numbers about the room.
void own_put(u64 i, u64 v) { put64(extra(APIC_PAGE + 4096 + i * 8), v); }
u64 has_kinds;
// cr4_ours: switches of the third row that are on whatever the room says; it reads what it wrote itself. The room maker's own
// (8192), and "tell me when a part of the PC is broken" (64): if the processor finds a broken part while that one is off, the
// whole PC stops dead.
u64 cr4_ours() { return 0x2000 | (inside(N_CR4_MAY) & 64) | inside(N_CR4_ON); }
enum { R_RSP = 0x681c, R_RIP = 0x681e, R_FLAGS = 0x6820, R_CR0 = 0x6800, R_CR3 = 0x6802, R_CR4 = 0x6804, WHY = 0x4402, WHY_MORE = 0x6400, WHY_PLACE = 0x2400, WHY_FAILED = 0x4400,
       ORDER_LENGTH = 0x440c, PUT_IN = 0x4016, TIMER_ = 0x482e, NOT_NOW = 0x4824, HALF_TOLD = 0x4408 };

// switches: a row of switches. "want" are the ones we want; the processor says which must be on anyway, and which can't be.
u64 switches(u64 n, u64 want) { u64 v = inside(exact(n)); return (want | (v & 0xffffffff)) & v >> 32; }

u64 notebook, engine;                                      // the two pages the processor works with
// the firmware's own lists: 0 of memory parts (gdt), 16 of what to do when something happens (idt), 32 the six selectors
u8 lists_were[48];
// our copy of the first list, with one line more: "the task". The processor insists on one, and the firmware has none
u64 my_list, my_task;
u64 cr0_was, cr4_was, engine_on;
u64 task_line;
// a page for Golem's big boxes while a room runs; 1 = they're in it; which kinds of them there are (mantle/chips/orders.c), and
// which the firmware had on
u64 my_big, golems_big, kinds_big, kinds_was;
// a page with one bit for each of the processor's own numbers: 0 = the room may read or change it without stopping
u64 free_numbers;
// the timer counts once every so many ticks (2, 4, 8 ...). And: can the processor itself rest inside the room?
u64 timer_step, can_rest;
u64 cr4_in;                                                // the third row of main switches while the engine is on
// one of cpuid's four answers: 0 eax, 1 ebx, 2 ecx, 3 edx
// what_says: ask the processor what it told us about itself before the room began.
u64 what_says(u64 what, u64 more, u64 i) { u8 c[16]; order(DO_TELL, what, more, (u64)c); return get32((u64)c + i * 4); }
// 1 = when a room sends a row of bytes to a port, the processor writes down which place it meant (mantle/chips/row.c)
u64 row_told;
u64 ran;  // the room ran before with this notebook. The first time has an order of its own

// engine_start: switch the room maker on. 0 = it refused.
u64 engine_start()
{
    engine_on = 0; ran = 0; engine = page_new(); notebook = page_new(); my_list = page_new();
    my_task = page_new(); my_big = page_new(); free_numbers = page_new();
    if (no_memory) return 0;
    u64 kind = inside(N_ROOMS); row_told = kind >> 54 & 1; kind = kind & 0x7fffffff; put32(engine, kind); put32(notebook, kind);
    // our copy of the list, with the task behind it
    order(DO_LISTS, (u64)lists_were, 0, 0); u64 n = get16((u64)lists_were) + 1; if (n > 2048) return 0;
    copy((u8 *)my_list, (u8 *)get64((u64)lists_were + 2), n); task_line = (n + 7) / 8 * 8;
    put64(my_list + task_line, 0x67 | (my_task & 0xffffff) << 16 | 0x890000000000 | (my_task >> 24 & 255) << 56);
    put64(my_list + task_line + 8, my_task >> 32);
    u8 t[16]; put16((u64)t, task_line + 15); put64((u64)t + 2, my_list);
    cr0_was = order(DO_GET_CR0, 0, 0, 0); cr4_was = order(DO_GET_CR4, 0, 0, 0);
    order(DO_PUT_GDT, (u64)t, 0, 0); order(DO_PUT_TASK, task_line, 0, 0);
    // the big boxes: 7 = all three kinds that a room may have here
    kinds_big = 0; u64 x = 0; if (what_says(1, 0, 2) >> 26 & 1) { kinds_big = what_says(13, 0, 0) & 7; x = 0x40000; }
    cr4_in = (cr4_was | 0x2000 | x | inside(N_CR4_ON)) & inside(N_CR4_MAY);
    order(DO_PUT_CR0, (cr0_was | inside(N_CR0_ON)) & inside(N_CR0_MAY), 0, 0);
    order(DO_PUT_CR4, cr4_in, 0, 0);
    if (x) { kinds_was = order(DO_GET_X, 0, 0, 0); order(DO_PUT_X, kinds_big, 0, 0); }
    u64 at = engine; if (order(DO_ON, (u64)&at, 0, 0)) return 0;
    engine_on = 1; at = notebook; if (order(DO_CLEAR, (u64)&at, 0, 0) || order(DO_USE, (u64)&at, 0, 0)) return 0;
    return 1;
}
// engine_stop: switch it off, and put everything back as the firmware had it.
void engine_stop()
{
    if (engine_on) { u64 at = notebook; order(DO_CLEAR, (u64)&at, 0, 0); order(DO_OFF, 0, 0, 0); engine_on = 0; }
    if (cr4_was) {
        if (kinds_big) order(DO_PUT_X, kinds_was, 0, 0);
        order(DO_PUT_CR4, cr4_was, 0, 0); order(DO_PUT_CR0, cr0_was, 0, 0);
        order(DO_PUT_GDT, (u64)lists_were, 0, 0); order(DO_PUT_IDT, (u64)lists_were + 16, 0, 0);
        cr4_was = 0;
    }
}

u64 has_timer;
// write_golem: how everything must be when the processor comes back to us: exactly as it is now.
void write_golem()
{
    for (u64 i = 0; i < 6; i++) {
        u64 s = get16((u64)lists_were + 32 + i * 2) & 0xf8;
        if (i == 0) note_(0x0c02, s);
        if (i == 1) note_(0x0c04, s);
        if (i == 2) note_(0x0c06, s);
        if (i == 3) note_(0x0c00, s);
        if (i > 3) note_(0x0c00 + i * 2, s);
    }
    note_(0x0c0c, task_line); note_(0x6c00, order(DO_GET_CR0, 0, 0, 0));
    note_(0x6c02, order(DO_GET_CR3, 0, 0, 0)); note_(0x6c04, order(DO_GET_CR4, 0, 0, 0));
    note_(0x6c06, inside(0xc0000100)); note_(0x6c08, inside(0xc0000101)); note_(0x6c0a, my_task);
    note_(0x6c0c, my_list); note_(0x6c0e, get64((u64)lists_were + 18));
    note_(0x4c00, inside(0x174)); note_(0x6c10, inside(0x175)); note_(0x6c12, inside(0x176)); note_(0x2c02, inside(0xc0000080));
}
// write_part: one of the room's memory parts: which one (0 es, 1 cs, 2 ss, 3 ds, 4 fs, 5 gs, 6 ldt, 7 task), where it begins, how
// long, of which kind.
void write_part(u64 i, u64 from, u64 most, u64 kind)
{
    note_(0x0800 + i * 2, 0); note_(0x6806 + i * 2, from); note_(0x4800 + i * 2, most);
    note_(0x4814 + i * 2, kind);
}
// Which main switches the room can't turn by itself: Mantle is woken, and looks. In the first row: 32, and "leave the fast store
// off" (30 and 29): the processor would keep that one switched off for Golem too, and everything would be a hundred times slower.
// In the third row: the first twelve are the room's, and 16, 17, 18, 20 and 21. The others belong to things the room is told it
// hasn't got. One of them (22) opens a box that nobody empties between two rooms: one room could read there what another one
// left.
// cr4_not_yours: that number. (Not an enum: GitHub's compiler cuts those off at 32 bits.)
u64 cr4_not_yours() { return 0xffffffffffc8f000; }
// write_room: a room as simple as can be: all of its memory in one piece, 32 bits, starting at the place "from".
void write_room(u64 from)
{
    for (u64 i = 0; i < 6; i++) write_part(i, 0, 0xffffffff, 0xc093);
    write_part(1, 0, 0xffffffff, 0xc09b); write_part(6, 0, 0, 0x10000); write_part(7, 0, 0x67, 0x8b); note_(0x0802, 8);
    note_(0x6816, 0); note_(0x4810, 0); note_(0x6818, 0); note_(0x4812, 0);      // no lists yet: the room makes its own
    // The switch NE (32) must be on, and the room maker's own (8192 in cr4) too. The room isn't told: it reads what stands under
    // "what it believes". Two more of the first row are only pretended (60000000 hex, "do without the fast store"): the processor
    // wouldn't turn them back for Golem, and then all of the PC would crawl. And if it switches on the newer way with the big
    // boxes (40000 in cr4), Mantle wants to know.
    note_(R_CR0, 0x31); note_(R_CR3, 0); note_(R_CR4, cr4_ours()); note_(0x6000, 0x60000020);
    note_(0x6002, 0x40000 | cr4_not_yours() | cr4_ours()); note_(0x6004, 0x11); note_(0x6006, 0);
    note_(0x681a, 0x400); note_(R_RSP, 0); note_(R_RIP, from); note_(R_FLAGS, 2); note_(0x4824, 0);
    note_(0x4826, 0); note_(0x6822, 0);
    note_(0x482a, 0); note_(0x6824, 0); note_(0x6826, 0); note_(0x2806, 0); note_(0x2802, 0); note_(0x2800, 0xffffffffffffffff);
}
// Two mistakes (0x4004: number 1 and number 17) can be made so that the processor, while telling the room, makes the same mistake
// again, and again, and never listens to anybody: the whole PC would stand still. So Mantle is woken at each one, and tells the
// room itself.
// And number 18: the processor says that a part of the PC is broken. That's for Golem, not for the room.
void wall_forget(); void fresh_way_in();                   // (the second one further down: mantle/keeping/fresh.c)
// outside_one_step: wake me after the room's next step. 0 = this processor can't.   outside_over: that step is done: the page of
// rubbish is made of ones again, and isn't there any more: so the next time the room reaches for it, everybody is asked again.
u64 outside_one_step() { if (!may(N_STOPS, 27)) return 0; note_(0x4002, noted(0x4002) | 1 << 27); return 1; }
// outside_over: the pages that were lent for a moment are taken away again. What the room wrote onto them is thrown away.
void outside_over()
{
    if (small_side) { hatch(ASK_STEPPED, 0, 0, 0); return; }
    note_(0x4002, noted(0x4002) & 0xf7ffffff); fill((u8 *)rubbish, 255, PAGE);
    while (outside_count) {
        outside_count--; put64(outside_lines[outside_count], 0);
    }
    wall_forget();
}
// free_number: this number the room may read and change by itself. Only ones that are the room's own while it runs, and where the
// processor itself refuses nonsense.
void free_number(u64 n)
{
    u64 at = free_numbers + (n >> 31) * 1024 + (n & 0x1fff) / 8;
    for (u64 i = 0; i < 2; i++) {
        u8 *p = (u8 *)at + i * 2048; p[0] = p[0] & ((1 << (n & 7)) ^ 255);
    }
}
// write_switches: when the room is stopped. Real interruptions of the PC (0), and a timer (6). Then: a count of ticks of its own
// (3), resting (7), two orders for resting deeper that a room hasn't got (10, 29), counters that would tell of Golem (11), every
// port (24), most of the processor's own numbers (28), and a second row (31): the wall (1), a newer order to read the clock (3),
// a name for the room in the processor's memory of pages, so that it needn't forget them at each stop (5), the order that throws
// the fast store away (6), starting as a real PC does (7), and an order to forget pages (12). "How important is what I'm doing"
// (cr8) goes to a pretend page (21), or stops the room (19, 20).
// wall_notes: can the processor write into each line of the wall "the room wrote on this page" (bit 200 hex)? Then nobody has to
// compare everything to find out what changed (mantle/view/card.c).
u64 wall_notes() { return inside(N_WALL) >> 21 & 1; }
// wall_word: how the processor should use our wall: where it is, how many floors it has.
u64 wall_word() { return wall_top | wall_notes() << 6 | 3 << 3 | 6; }
u64 stops2; void wall_forget(); void trees_forget();
// wall_big: does the processor know lines for 2 MB in the wall?
u64 wall_big() { return inside(N_WALL) >> 16 & 1; }
// write_switches: what stops the room, and what it may do alone. Each processor says itself which switches it has.
void write_switches()
{
    has_timer = may(N_WAKE, 6); timer_step = inside(N_MORE) & 31;
    can_rest = has_timer && inside(N_MORE) >> 6 & 1; u64 wake = 1 | 8;
    if (has_timer) wake = wake | 64;
    u64 stops = 0xb1000c88;
    if (may(N_STOPS, 21)) {
        stops = stops | 1 << 21; note_(0x2012, extra(APIC_PAGE)); note_(0x401c, 0);
    } else stops = stops | 3 << 19;
    stops2 = switches(N_STOPS2, 1 << 1 | 1 << 3 | 1 << 6 | 1 << 7 | 1 << 12);
    u64 wall_can = inside(N_WALL);
    if (wall_can >> 32 & 1 && wall_can >> 42 & 1 && may(N_STOPS2, 5)) {
        stops2 = stops2 | 32; note_(0, 1);
    }
    note_(0x4000, switches(N_WAKE, wake)); note_(0x4002, switches(N_STOPS, stops)); note_(0x401e, stops2);
    fill((u8 *)free_numbers, 255, PAGE); note_(0x2004, free_numbers);
    for (u64 i = 0; i < 4; i++) free_number(0xc0000081 + i);
    for (u64 i = 0; i < 3; i++) {
        free_number(0xc0000100 + i); free_number(0x174 + i);
    }
    if (stops2 & 8) free_number(0xc0000103);
    // (which kinds of memory a tree of pages can name: the room has its own list of them)
    if (may(N_ENTER, 14) && may(N_LEAVE, 19)) {
        note_(0x2804, own(OWN_CACHE)); note_(0x2c00, inside(0x277)); has_kinds = 1;
    } else has_kinds = 0;
    // (and the room's own switch for 64 bits comes and goes with it)
    note_(0x400c, switches(N_LEAVE, 1 << 2 | 1 << 9 | 1 << 20 | 1 << 21 | has_kinds << 19));
    note_(0x4012, switches(N_ENTER, 1 << 2 | 1 << 15 | has_kinds << 14));
    note_(0x4004, 1 << 1 | 1 << 17 | 1 << 18); note_(0x4006, 0); note_(0x4008, 0); note_(0x400a, 0);
    note_(0x400e, 0); note_(0x4010, 0); note_(0x4014, 0); fresh_way_in(); note_(PUT_IN, 0);
    note_(0x201a, wall_word()); wall_forget();             // the wall: a tree of four floors, in ordinary memory
}
// wall_forget: the wall was changed: the processor shall forget what it remembers about it.   trees_forget: the same for the
// room's own trees of pages.
void wall_forget()
{
    if (!engine_on) return;
    u64 n[2]; n[0] = wall_word(); n[1] = 0;
    if (inside(N_WALL) >> 26 & 1) order(DO_FORGET, 2, (u64)n, 0);
    trees_forget();
}
// trees_forget: the wall was changed: the processor must forget what it remembered about it.
void trees_forget() { u64 n[2]; n[0] = 1; n[1] = 0; if (stops2 & 32) order(DO_FORGET_ROOM, 2, (u64)n, 0); }
