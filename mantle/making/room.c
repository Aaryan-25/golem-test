// mantle/making/room.c: a room: why it stopped, and what it wanted
// (It goes on in mantle/making/run.c.)
//
// Running a room, and answering it
//
// THE ROUND: go into the room. The processor runs its code until something needs an answer. Look why it stopped, answer, go in
// again.
//
// The room's boxes (the processor's registers) lie in its note while it stands still (mantle/keeping/note.c), 8 bytes each:
//   0 rax   8 rcx   16 rdx   24 rbx   40 rbp   48 rsi   56 rdi   64 r8 ... 120 r15   128 cr2   136 which kinds of big boxes (mantle/chips/numbers.c, big_rule)   144 1 = empty the processor's scratch places (mantle/keeping/fresh.c)   1024 the room's big boxes

// fault: tell the room that its order was wrong, as a real processor does. 6 = "there's no such order", 13 = "you may not", 12 =
// the same about the stack's part (those two come with a number, 0; but not while the processor is still as in 1981, with 16
// bits).
void fault(u64 n)
{
    if ((n == 12 || n == 13) && noted(R_CR0) & 1) {
        note_(0x4018, 0); note_(PUT_IN, 0x80000b00 | n);
    } else note_(PUT_IN, 0x80000300 | n);
}

// surprised: the room made one of the two mistakes that Mantle tells it about itself (mantle/keeping/notebook.c says why). 17 =
// "that place isn't at a whole number"; 1 = "you wanted to be told at each step, or at this place". That one comes with a note in
// a debug box, dr6: why it was told.
void surprised(u64 what, u64 more)
{
    if ((what & 255) == 17) { note_(0x4018, 0); note_(PUT_IN, 0x80000b11); return; }
    u8 d[40]; order(DO_GET_DEBUG, (u64)d, 0, 0);
    put32((u64)d + 32, (get32((u64)d + 32) & 0xfffffff0) | (more & 0xe00f)); put32((u64)d + 36, 0);
    order(DO_PUT_DEBUG, (u64)d, 0, 0); note_(0x681a, noted(0x681a) & 0xffffdfff);
    if ((what >> 8 & 7) == 5) { note_(0x401a, noted(ORDER_LENGTH)); note_(PUT_IN, 0x80000501); } else note_(PUT_IN, 0x80000301);
}

// step_over: the order that stopped it is done; go to the next one. (Some orders say "no interrupts during the next one". That
// was this one, so it's over. And a program that wants to be told at each step hears of this one too, as on a real PC.)
void step_over()
{
    note_(R_RIP, noted(R_RIP) + noted(ORDER_LENGTH)); u64 not_now = noted(NOT_NOW);
    if (not_now & 3) note_(NOT_NOW, not_now & 0xfffffffc);
    if (noted(R_FLAGS) >> 8 & 1) note_(0x6822, 0x4000);
}
// room_place: a program in the room has a tree of pages of its own, like the wall's: what it calls place X may lie somewhere else
// in the room's memory. Follow the tree.
// nowhere() = there's nothing at X, or the tree leads out of the room.
// (a number that no room has a place for: the biggest room has 2 GB, so 7fffffff would be its last byte)
// nowhere: that number. (Not an enum: GitHub's compiler cuts those off at 32 bits.)
u64 nowhere() { return 0xffffffffffffff; }
u64 room_place(u64 x)
{
    if (!(noted(R_CR0) >> 31)) { if (x >= room_size) return nowhere(); return x; }
    u64 floors = 4; u64 bits = 9; u64 wide = 8;
    if (!(noted(R_LONG) >> 10 & 1)) {
        x = x & 0xffffffff;
        if (noted(R_CR4) >> 5 & 1) floors = 3; else {
            floors = 2; bits = 10; wide = 4;
        }
    }
    u64 at = noted(R_CR3) & 0xffffffffff000; if (floors == 3) at = noted(R_CR3) & 0xffffffe0;
    while (floors) {
        floors--; u64 low = 12 + floors * bits; u64 p = at + (x >> low & ((1 << bits) - 1)) * wide;
        if (p + wide > room_size) return nowhere();
        u64 l = 0;
        if (wide == 4) l = get32(ram(p)); else l = get64(ram(p));
        if (!(l & 1)) return nowhere();
        at = l & 0xffffffffff000;
        if (!floors || (floors < 3 && l >> 7 & 1)) {
            u64 page = ((u64)1 << low) - 1; at = (at & (page ^ 0xffffffffff000)) + (x & page);
            if (at + 4 > room_size) return nowhere();
            return at;
        }
    }
    return nowhere();
}
// (Each byte's place is looked up by itself: they may lie on two pages, and those may be anywhere. All of them before the first
// is written: that one could change the room's tree of pages.)
// many_bytes: "send all of this to a port", or fetch: one piece each
// time. The order is only over when the count is at 0. 0 = there's no memory where it points.
u64 row_same, row_other;
u64 many_bytes(u64 port, u64 bytes, u64 more)
{
    u64 in_ = more >> 3 & 1; u64 again = more >> 5 & 1;
    // Which place is meant: mantle/chips/row.c. If nobody can know, the room ends: a guess could spoil it without a word.
    if (!row_read(bytes, more)) { ended = E_UNKNOWN; return 1; }
    u64 mask = row_mask; u64 n = get64(boxes + 8); if (again && !(n & mask)) { step_over(); return 1; }
    if (!row_place(bytes, in_)) return 1;
    if (inside(N_ROOMS) >> 54 & 1 && !(noted(0x4814 + row_seg * 2) >> 16 & 1)) { u64 is = noted(0x640a); row_same++; if (is != row_from && row_other < 9) { row_other++; show((u8 *)"ROW DIFFERS: "); show_hex(is, 16); show((u8 *)" ours "); show_hex(row_from, 16); show((u8 *)"\n"); } }
    u64 v = 0; u64 where[8];
    // May the program touch this place at all? The processor stops the room before it asks that itself. So it's asked here: or an
    // ordinary program could let the disk write into its own system's pages. If not, the system hears of it, as on a real PC, and
    // may bring the page; then the order comes again.
    for (u64 i = 0; i < bytes; i++) if (decode_find(row_byte(i), in_) == not_there()) {
        decode_no_page(row_byte(i)); return 1;
    }
    // a disk's sectors and a card's packets go in one piece (mantle/drives/ide.c, mantle/web/net.c)
    if (ide_many(port, bytes, more) || net_many(port, bytes, more)) return 1;
    for (u64 i = 0; i < bytes; i++) {
        where[i] = room_place(row_byte(i));
        if (where[i] >= room_size) return 0;
    }
    if (in_) {
        v = port_in(port, bytes);
        for (u64 i = 0; i < bytes; i++) {
            u8 *to = (u8 *)ram(where[i]); to[0] = (u8)(v >> i * 8);
        }
    }
    else {
        for (u64 i = 0; i < bytes; i++) {
            u8 *from = (u8 *)ram(where[i]); v = v | (u64)from[0] << i * 8;
        }
        port_out(port, v, bytes);
    }
    u64 box = boxes + 48 + in_ * 8; u64 x = get64(box); u64 y = x + bytes;
    if (noted(R_FLAGS) >> 10 & 1) y = x - bytes;
    put64(box, (x & (mask ^ 0xffffffffffffffff)) | (y & mask));
    if (again) { put64(boxes + 8, (n & (mask ^ 0xffffffffffffffff)) | ((n - 1) & mask)); if ((n - 1) & mask) return 1; }
    step_over(); return 1;
}

// further down: mantle/making/lie.c: what an answer took is taken out of the room's own time
void lie_answers(); void lie_goes(); void lie_comes();
u64 bios_called(); u64 bios_again();                       // further down: mantle/bios/bios.c
// broken: the processor says that a part of the PC is broken (its handbook: machine check). It keeps notes about that in a few
// rows, one for each kind of part; the first one with something in it is kept here, to be said. Then its flag "I'm just telling"
// goes back to 0: if that stayed, the next time would stop the whole PC. The notes themselves stay there, for the PC's own BIOS.
// which row (99 = none), and what stands there. And: how often the PC itself called so loudly that nobody can cover it (NMI)
u64 broken_row, broken_says, calls_nmi;
u64 broken()
{
    broken_row = 99; broken_says = 0; u64 d = what_says(1, 0, 3);
    if (d >> 14 & 1) {
        u64 n = inside(0x179) & 255;
        if (n > 32) n = 32;
        for (u64 i = 0; i < n && broken_row == 99; i++) {
            u64 v = inside(0x401 + i * 4);
            if (v >> 63) {
                broken_row = i; broken_says = v;
            }
        }
        order(DO_SET_INSIDE, 0x17a, 0, 0);
    }
    ended = E_BROKEN; return 0;
}
// answer: the room stopped. Why, and what now? 0 = it's over.
u64 stops_for[70];                                         // how often a room stopped for which reason
// answer_room: the room stopped. Find out why, do what it wanted, and say whether it may go on. 0 = it's over.
u64 answer_room()
{
    // Was the processor just telling the room of something, when it had to stop? Then tell it again, or the room never hears of
    // it.
    u64 half = noted(HALF_TOLD);
    if (half >> 31 & 1) {
        note_(PUT_IN, half & 0x80000fff);
        if (half >> 11 & 1) note_(0x4018, noted(0x440a));
        if ((half >> 8 & 7) > 3) note_(0x401a, noted(ORDER_LENGTH));
    }
    // (29 hex: a broken part, at the very moment of going in)
    u64 why = noted(WHY); u64 more = noted(WHY_MORE); ended_why = why; if (why == 0x80000029) return broken();
    if (why >> 31 & 1) { ended = E_REFUSED; return 0; }
    why = why & 0xffff; stops_for[why % 70] = stops_for[why % 70] + 1;
    // the PC itself needed a moment, or the timer, or it can be interrupted now: nothing to answer
    if (why == 1 || why == 52 || why == 7 || why == 43) return 1;
    if (why == 0) {
        if ((noted(0x4404) >> 8 & 7) == 2) {
            calls_nmi++;
            return 1;
        }
        u64 what = noted(0x4404) & 255;
        if (what == 1 || what == 17) {
            surprised(noted(0x4404), more);
            return 1;
        }
        if (what == 18) return broken();
        ended = E_CRASHED;
        return 0;
    }
    if (why == 2) { ended = E_CRASHED; return 0; }         // it fell over its own mistakes. A real PC would restart now
    if (why == 10) { lie_answers(); processor_says(boxes); step_over(); return 1; }
    // it rests until an interrupt comes; and if it doesn't want any, for ever
    if (why == 12) { step_over(); if (noted(R_FLAGS) >> 9 & 1) { chip_put(C_RESTS, 1); return 1; } ended = E_RESTS; return 0; }
    if (why == 30) {  // a port. "more" says which one, how many bytes, and in which direction
        u64 port = more >> 16 & 0xffff; u64 bytes = (more & 7) + 1;
        if (more >> 4 & 1) {
            if (!many_bytes(port, bytes, more)) fault(13);
            return 1;
        }
        u64 mask = 0xffffffff; if (bytes == 1) mask = 0xff; if (bytes == 2) mask = 0xffff; u64 a = get64(boxes);
        if (more >> 3 & 1) {
            a = (a & (0xffffffffffffffff ^ mask)) | (port_in(port, bytes) & mask);
            if (bytes == 4) a = a & 0xffffffff;
            put64(boxes, a);
        } else port_out(port, a & mask, bytes);
        step_over(); return 1;
    }
    if (why == 37) { outside_over(); return 1; }
    if (why == 48) {
        if (plugs_outside(noted(WHY_PLACE), more) || outside(noted(WHY_PLACE), more)) return 1;
        ended = E_CRASHED;
        return 0;
    }
    // its main switches
    if (why == 28) {
        u64 r = switch_told(more);
        if (!r) {
            ended = E_UNKNOWN;
            return 0;
        }
        if (r == 2) fault(13); else step_over();
        return 1;
    }
    if (why == 31 || why == 32) lie_answers();
    // one of the processor's own numbers
    if (why == 31) {
        if (!number_says(get32(boxes + 8))) {
            tried_numbers++; fault(13);
            return 1;
        }
        put64(boxes, number_is & 0xffffffff); put64(boxes + 16, number_is >> 32); step_over();
        return 1;
    }
    if (why == 32) {
        if (!number_told(get32(boxes + 8), get32(boxes) | get32(boxes + 16) << 32)) {
            tried_numbers++; fault(13);
        } else step_over();
        return 1;
    }
    if (why == 18 && bios_called()) return 1;              // a room with a BIOS: it called Golem
    // the room maker's orders: a room hasn't got one
    if ((why >= 18 && why <= 27) || why == 50 || why == 53) { tried_orders++; fault(6); return 1; }
    // (getsec, monitor and mwait, rdpmc)
    if (why == 11 || why == 36 || why == 39) {
        if (why != 11) tried_orders++;
        fault(6);
        return 1;
    }
    if (why == 15) {
        fault(13);
        return 1;
    }
    if (why == 55) { if (kinds_told(get32(boxes) | get32(boxes + 16) << 32)) step_over(); else fault(13); return 1; }
    if (why == 54 || why == 13) { step_over(); return 1; }              // "throw the fast store away": it needn't
    ended = E_UNKNOWN; return 0;
}

// tell_room: does a part want to say something? If the room can listen now, tell it. If not, ask the processor to stop as soon as
// it can. 0 = the room rests, and nothing woke it.
u64 waits_for_it;                                          // 1 = the processor was asked
u64 plugs_last;
// next_told: which number would the processor be told now? NOBODY = none. (First the old chips, if their wire gets through; then
// the newer one: mantle/chips/apic.c.)   take_told: it's told now.
u64 next_told()
{
    if (old_lines()) {
        u64 n = line_next();
        if (n < 16) return n;
    }
    if (has_apic()) {
        u64 n = apic_due();
        if (n != NOBODY) return n + 16;
    }
    return NOBODY;
}
// take_told: the room got its interrupt.
u64 take_told(u64 n)
{
    if (n < 16) {
        if (n == 1) put64(parts + P_FRESH, 0);
        return line_take(n) & 255;
    }
    apic_told(n - 16);
    return n - 16;
}
u64 holds_was;
// tell_room: before the room goes on: is there an interrupt for it, and may it be told now?
u64 tell_room()
{
    beats();
    if (clock_due && is_over(room_ticks(), clock_due)) clock_rings();
    apic_rings(); u64 t = ticks();
    if (t - plugs_last > ticks_ms || chip(C_RESTS)) {
        plugs_last = t; plugs_beat();
    }
    u64 n = next_told(); u64 want = 0;
    // (D_WAIT: it asked the BIOS to wait so long, and that's over)
    if (chip(C_RESTS)) {
        if (n == NOBODY && !(disk_(D_WAIT) && is_over(room_ticks(), disk_(D_WAIT)))) return 0;
        chip_put(C_RESTS, 0);
    }
    if (n != NOBODY) {
        if (!(noted(PUT_IN) >> 31 & 1) && noted(R_FLAGS) >> 9 & 1 && !(noted(NOT_NOW) & 3)) {
            note_(PUT_IN, 0x80000000 | take_told(n)); want = next_told() != NOBODY;
        } else want = 1;
    }
    if (want != waits_for_it) {
        waits_for_it = want; u64 s = noted(0x4002);
        if (want) s = s | 4; else s = s & 0xfffffffb;
        note_(0x4002, s);
    }
    // (stop when the room lowers cr8 below this)
    if (has_apic()) { u64 h = apic_holds(); if (h || holds_was) { note_(0x401c, h); holds_was = h; } }
    return 1;
}
