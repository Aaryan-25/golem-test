// mantle/chips/numbers.c: the processor's own numbers, as the room sees them
// (It belongs to mantle/chips/chips.c, which says what all of it is about.)

// THE PROCESSOR'S OWN NUMBERS
// Six of them the processor uses directly while the room runs: where a program's calls to its system go, and a name for the
// processor. So while a room runs, the room's are really in the processor, and Golem's are kept here. Everything put into them is
// looked at first: a wrong one would stop the whole PC, not just the room.
// fast_number: which of the processor's numbers is number i of these six.
u64 fast_number(u64 i) { if (i > 3) return 0xc0000102 + i - 4; return 0xc0000081 + i; }
// fast_many: how many of these numbers there are. (The sixth only where the processor knows the order
// rdtscp.)
u64 fast_many() { return 5 + (stops2 >> 3 & 1); }
u64 golems_fast[6];
u64 fast_in;                                               // 1 = the room's are in the processor
// real_place: could this be a place in memory at all? The processor insists
u64 real_place(u64 p) { u64 top = p >> 47; return !top || top == 0x1ffff; }
// fast_ok: may this number go into the processor? One that it would refuse could stop the whole PC, so it's checked before.
u64 fast_ok(u64 i, u64 v) { if (i == 0) return 1; if (i == 3 || i == 5) return !(v >> 32); return real_place(v); }
// fast_room: put in the room's settings for quick calls, just before it runs.
void fast_room()
{
    if (fast_in) return;
    for (u64 i = 0; i < fast_many(); i++) {
        golems_fast[i] = inside(fast_number(i)); u64 v = chip(C_FAST + i * 8);
        if (!fast_ok(i, v)) v = 0;
        order(DO_SET_INSIDE, fast_number(i), v, 0);
    }
    fast_in = 1;
}
// fast_golem: and Golem's own ones, when it comes back.
void fast_golem()
{
    if (!fast_in) return;
    for (u64 i = 0; i < fast_many(); i++) {
        chip_put(C_FAST + i * 8, inside(fast_number(i)));
        order(DO_SET_INSIDE, fast_number(i), golems_fast[i], 0);
    }
    fast_in = 0;
}

enum { R_LONG = 0x2806, ENTER_ = 0x4012 };                 // the lines for 64 bits: the room's switch, and whether it's on

// WHICH MEMORY MAY BE KEPT IN THE FAST STORE. The BIOS of a PC writes that down in the processor (the handbook calls the lines
// MTRRs): the ordinary memory may (6), and everything else, where parts of the PC answer, may not (0). Newer systems have a
// second list, for their trees of pages (PAT): eight kinds. The room's wall says "ordinary" everywhere, so the first list is only
// remembered.
// cache_kind: is this one of the kinds of keeping that exist?
u64 cache_kind(u64 k) { return k < 2 || (k > 3 && k < 8); }
// cache_list_ok: does each of the eight kinds of memory in this list exist?
u64 cache_list_ok(u64 v) { for (u64 i = 0; i < 8; i++) if (!cache_kind(v >> i * 8 & 255)) return 0; return 1; }
// place_bits: how long the number of a place in memory can be
u64 place_bits()
{
    u64 b = 36;
    if (what_says(0x80000000, 0, 0) >= 0x80000008) b = what_says(0x80000008, 0, 0) & 255;
    if (b < 32 || b > 52) b = 36;
    return b;
}
void big_rule();
// numbers_start: as the BIOS leaves them.
void numbers_start()
{
    for (u64 i = 0; i < 64; i++) own_put(i, 0);
    own_put(OWN_CACHE, 0x0007040600070406); own_put(OWN_KINDS, 1); own_put(OWN_SWITCH, 0x1801);
    own_put(OWN_APIC, 0xfee00900); own_put(OWN_WATCH + 4, 0xffff0ff0); big_rule();
    if (has_kinds) note_(0x2804, own(OWN_CACHE));
    u64 all = 0x100000; while (all < room_size) all = all * 2;
    own_put(OWN_RANGES, 6);
    own_put(OWN_RANGES + 1, ((((u64)1 << place_bits()) - 1) ^ (all - 1)) | 0x800);
    own_put(OWN_REST, 0xc00);
    own_put(OWN_FIXED, 0x0606060606060606); own_put(OWN_FIXED + 1, 0x0606060606060606);
    for (u64 i = 3; i < 11; i++) own_put(OWN_FIXED + i, 0x0505050505050505);
}
// big_rule: has the room switched on only some of the kinds of big boxes? Then the order that goes into the room must switch the
// others off (mantle/chips/orders.c).
void big_rule() { u64 k = own(OWN_KINDS); if (k == kinds_big || !(noted(0x6006) >> 18 & 1)) k = 0; put64(boxes + 136, k); }
// kinds_told: the room switches kinds of big boxes on. 0 = it may not.
u64 kinds_told(u64 v)
{
    if (get32(boxes + 8) || !(v & 1) || v & (kinds_big ^ 0xffffffffffffffff) || (v & 6) == 4) return 0;
    own_put(OWN_KINDS, v); big_rule();
    return 1;
}

void clock_moved(u64 by); u64 deadline_told(u64 v); u64 apic_base_told(u64 v);       // further down: mantle/chips/apic.c
// range_line: where is this line of the processor's list of memory kinds kept?
u64 range_line(u64 n)                                      // where a line of the first list is kept. NOWHERE_ = that isn't one
{
    if (n >= 0x200 && n < 0x210) return OWN_RANGES + n - 0x200;
    if (n == 0x250) return OWN_FIXED;
    if (n == 0x258 || n == 0x259) return OWN_FIXED + 1 + n - 0x258;
    if (n >= 0x268 && n < 0x270) return OWN_FIXED + 3 + n - 0x268;
    if (n == 0x2ff) return OWN_REST;
    return 99;
}
// number_told: the room changes one of its numbers. 0 = it may not: a real processor would complain too.
u64 number_told(u64 n, u64 v)
{
    if (n >= 0xc0000081 && n <= 0xc0000084) {
        if (!fast_ok(n - 0xc0000081, v)) return 0;
        order(DO_SET_INSIDE, n, v, 0);
        return 1;
    }
    if (n == 0xc0000102 || (n == 0xc0000103 && fast_many() == 6)) {
        if (!fast_ok(n - 0xc0000102 + 4, v)) return 0;
        order(DO_SET_INSIDE, n, v, 0);
        return 1;
    }
    // where fs and gs begin
    if (n == 0xc0000100 || n == 0xc0000101) { if (!real_place(v)) return 0; note_(0x680e + (n & 1) * 2, v); return 1; }
    if (n == 0xc0000080) {
        // 64 bits: calls (1), "I want it" (256), pages that may not be run (2048). Bit 1024, "it's on", is the processor's
        u64 is = noted(R_LONG); if (v & 0xfffffffffffff2fe) return 0; if ((v ^ is) & 256 && noted(R_CR0) >> 31) return 0;
        note_(R_LONG, (v & 0x901) | (is & 1024)); trees_forget(); return 1;
    }
    if (n == 0x174) {
        note_(0x482a, v & 0xffffffff);
        return 1;
    }
    if (n == 0x175) {
        if (!real_place(v)) return 0;
        note_(0x6824, v);
        return 1;
    }
    if (n == 0x176) {
        if (!real_place(v)) return 0;
        note_(0x6826, v);
        return 1;
    }
    if (n == 0x277) { if (!cache_list_ok(v)) return 0; own_put(OWN_CACHE, v); if (has_kinds) note_(0x2804, v); return 1; }
    u64 r = range_line(n);
    if (r < 99) {
        if (r >= OWN_FIXED && r < OWN_REST && !cache_list_ok(v)) return 0;
        if ((r < OWN_FIXED && !(r & 1)) || r == OWN_REST) if (!cache_kind(v & 255)) return 0;
        own_put(r, v);
        return 1;
    }
    if (n == 0x10) {
        u64 is = room_ticks(); chip_put(C_SHIFT, chip(C_SHIFT) + v - is); clock_moved(v - is);
        own_put(OWN_SHIFTED, own(OWN_SHIFTED) + v - is); note_(0x2010, chip(C_SHIFT));
        return 1;
    }
    // (the same, said the other way: how far the count was shifted)
    if (n == 0x3b) {
        chip_put(C_SHIFT, chip(C_SHIFT) + v - own(OWN_SHIFTED)); clock_moved(v - own(OWN_SHIFTED));
        own_put(OWN_SHIFTED, v); note_(0x2010, chip(C_SHIFT));
        return 1;
    }
    if (n == 0x1a0) { own_put(OWN_SWITCH, (v & 0x450001) | 0x1800); return 1; }
    if (n == 0x1b) return apic_base_told(v);
    if (n == 0x6e0) return deadline_told(v);
    // (counters that this processor hasn't got: "off" is fine, "on" isn't)
    if (n == 0xc1 || n == 0xc2 || n == 0x186 || n == 0x187 || n == 0x140) return !v;
    // (places that watch for broken parts: "watch everything" and "forget it")
    if (n >= 0x400 && n < 0x414) return !v || (!(n & 3) && v == 0xffffffffffffffff);
    // (its speed, its heat, how deep it may rest: that's Golem's business. Nothing in the room depends on it)
    if (n == 0x199 || n == 0x19a || n == 0x19b || n == 0x19c || n == 0xe2 || n == 0x1a4 || n == 0x1aa || n == 0x1fc) return 1;
    return n == 0x8b || n == 0x79 || n == 0x1d9 || n == 0x17a;      // (taken, and forgotten)
}
u64 number_is;                                             // the answer of number_says
// number_says: the room asks for one of the processor's own numbers (rdmsr). 1 = it may know it, and it's in number_is. 0 =
// there's no such number here.
u64 number_says(u64 n)
{
    number_is = 0;
    if ((n >= 0xc0000081 && n <= 0xc0000084) || n == 0xc0000102 || (n == 0xc0000103 && fast_many() == 6)) {
        number_is = inside(n);
        return 1;
    }
    if (n == 0xc0000100 || n == 0xc0000101) { number_is = noted(0x680e + (n & 1) * 2); return 1; }
    if (n == 0xc0000080) { number_is = noted(R_LONG); return 1; }
    if (n == 0x174) {
        number_is = noted(0x482a);
        return 1;
    }
    if (n == 0x175) {
        number_is = noted(0x6824);
        return 1;
    }
    if (n == 0x176) {
        number_is = noted(0x6826);
        return 1;
    }
    if (n == 0x277) { number_is = own(OWN_CACHE); return 1; } u64 r = range_line(n); if (r < 99) { number_is = own(r); return 1; }
    // the first list has 8 lines, fixed ones for the first megabyte, and knows "put together" (1)
    if (n == 0xfe) { number_is = 0x508; return 1; }
    if (n == 0x10) { number_is = room_ticks(); return 1; } if (n == 0x3b) { number_is = own(OWN_SHIFTED); return 1; }
    if (n == 0x3a) {
        number_is = 1;
        return 1;
    }
    if (n == 0x1a0) {
        number_is = own(OWN_SWITCH);
        return 1;
    }
    if (n == 0x1b) {
        number_is = own(OWN_APIC);
        return 1;
    }
    if (n == 0x8b) { number_is = inside(0x8b); return 1; }      // the version of the processor's own little program
    // What Windows and Linux look at when they start, though this processor hasn't got much of it: the answers of a plain old
    // one, which has one core, one speed, and is cool.
    // its speed, in hundreds of MHz: always the same
    u64 times = ticks_ms / 100000 & 255;
    if (!times) times = 1;
    if (n == 0xce || n == 0x198) {
        number_is = times << 8 | times << 40;
        return 1;
    }
    if (n == 0x199) {
        number_is = times << 8;
        return 1;
    }
    if (n == 0x1ad) { number_is = times; return 1; }       // the fastest it goes with one core
    if (n == 0x35) { number_is = 0x10001; return 1; }      // one core, one thread
    if (n == 0xcd) { number_is = 3; return 1; }            // how fast its wires to the memory are
    if (n == 0xe2) { number_is = 0x8000; return 1; }       // how deep it may rest: fixed by the BIOS
    if (n == 0x11e) { number_is = 0x101; return 1; }       // its second fast store is there, and on
    if (n == 0x1a2) { number_is = 100 << 16; return 1; }   // too hot begins at 100 degrees
    // 0: no counters, no heat, no list of the last jumps
    if (n < 2 || n == 0x34 || n == 0xc1 || n == 0xc2 || n == 0x186 || n == 0x187 || n == 0x140 || (n >= 0x19a && n < 0x19e)
        || n == 0x1a4 || n == 0x1aa || n == 0x1c9 || (n > 0x1da && n < 0x1df) || n == 0x1fc) return 1;
    // 0: no broken part was seen; and it doesn't measure how much power it takes
    if ((n >= 0x400 && n < 0x414) || n == 0x606 || n == 0x611 || n == 0x619 || n == 0x639 || n == 0x641) return 1;
    if (n == 0x6e0) { number_is = own(OWN_DEADLINE); return 1; }
    // (they're 0. The last two: "how many places watch for broken parts?" None)
    return n == 0x17 || n == 0x2a || n == 0x1d9 || n == 0x179 || n == 0x17a;
}

// THE MAIN SWITCHES. Nearly all of them the room turns by itself. Two the room maker needs for itself (32 in the first row, 8192
// in the third): if the room touches those, it's stopped, and Mantle turns the others for it.
// trees_note: an old way of using memory (32 bits, more than 4 GB) has four numbers which the processor reads only once. So they
// must be in the notebook.
u64 trees_note()                                           // 0 = one of them is nonsense, and the processor would refuse it
{
    u64 at = noted(R_CR3) & 0xffffffe0; if (at + 32 > room_size) return 0;
    for (u64 i = 0; i < 4; i++) { u64 t = get64(ram(at + i * 8)); if (t & 1 && t & 0xffffff80000001e6) return 0; }
    for (u64 i = 0; i < 4; i++) note_(0x280a + i * 2, get64(ram(at + i * 8)));
    return 1;
}
// box_offset: where the room's boxes lie: the processor counts them rax, rcx, rdx, rbx, rsp, rbp, rsi, rdi, r8 ...
// (mantle/making/room.c)
u64 box_offset(u64 i) { return i * 8; }
// switch_told: the room changed one of the processor's own switches: may it, and what follows?
u64 switch_told(u64 more)                                  // 0 = Mantle doesn't know this one. 2 = the room may not
{
    u64 row = more & 15; u64 how = more >> 4 & 3; u64 box = more >> 8 & 15; u64 v = 0; u64 is = noted(R_CR0);
    // clts, and lmsw: old short ways to turn the first few of the first row
    if (how == 2) { note_(R_CR0, is & 0xfffffff7); return 1; }
    if (how == 3) {
        v = more >> 16 & 15; note_(0x6004, (noted(0x6004) & 0xfffffff1) | v);
        note_(R_CR0, (is & 0xfffffff1) | v);
        return 1;
    }
    if (how == 1) {
        if (row == 3) v = noted(R_CR3); else if (row != 8) return 0;
        else v = get32(extra(APIC_PAGE + 0x80)) >> 4 & 15;
        if (box == 4) note_(R_RSP, v); else put64(boxes + box_offset(box), v);
        return 1;
    }
    if (box == 4) v = noted(R_RSP); else v = get64(boxes + box_offset(box));
    if (row == 3) { note_(R_CR3, v & 0x7fffffffffffffff); trees_forget(); return 1; }
    if (row == 8) { if (v >> 4) return 2; put32(extra(APIC_PAGE + 0x80), v << 4); return 1; }
    if (row == 4) {
        // (a switch that this processor hasn't got)
        u64 longs = noted(R_LONG) >> 10 & 1; u64 more_ = cr4_ours();
        if (v & cr4_not_yours() || v & (inside(N_CR4_MAY) ^ 0xffffffffffffffff)) return 2;
        if ((v >> 17 & 1 && !longs) || (longs && !(v & 32)) || (v >> 18 & 1 && !kinds_big)) return 2;
        if (is >> 31 && !longs && v & 32 && !trees_note()) return 2;
        note_(0x6006, v); note_(R_CR4, v | more_); big_rule(); trees_forget(); return 1;
    }
    if (row) return 0; if (v >> 32) return 2;
    if (v >> 31 && !(v & 1)) return 2; if (v >> 29 & 1 && !(v >> 30 & 1)) return 2;      // (switches that don't go together)
    u64 long_ = noted(R_LONG);
    if (v >> 31 && !(is >> 31) && long_ & 256 && !(noted(R_CR4) & 32)) return 2;
    if (!(v >> 31) && is >> 31 && noted(0x4816) >> 13 & 1) return 2;
    // (the other switches of this row don't exist)
    v = v & 0xe005003f; if (v >> 31 && !(is >> 31) && !(long_ & 256) && noted(R_CR4) & 32 && !trees_note()) return 2;
    note_(0x6004, v); note_(R_CR0, (v & 0x9fffffff) | 0x20); if ((v ^ is) >> 31 & 1) trees_forget();
    if (v >> 31 && !(is >> 31)) { if (long_ & 256) { note_(R_LONG, long_ | 1024); note_(ENTER_, noted(ENTER_) | 512); } }
    if (!(v >> 31) && is >> 31 && long_ & 1024) { note_(R_LONG, long_ & 0xbff); note_(ENTER_, noted(ENTER_) & 0xfffffdff); }
    return 1;
}
