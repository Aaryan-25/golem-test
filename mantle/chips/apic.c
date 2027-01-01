// mantle/chips/apic.c: the newer chip for lines and beats (APIC)
// (It goes on in mantle/chips/power.c.)
//
// APIC: the newer interrupt chip; and ACPI: the firmware's description of the PC, and the chip that switches it off
//
// THE CHIP IN THE PROCESSOR (its name is local APIC). The old interrupt chips (mantle/chips/chips.c) know 16 lines. Newer
// processors have a chip of their own inside, which knows 256 numbers instead. A number arrives, and waits (asked); when nothing
// more important is going on, the processor is told, and works on it (busy); then the system says "done". It also has a timer of
// its own, a much finer one than the old metronome. A system talks to it as if it were memory, at the place fee00000. So the room
// stops there, and Mantle reads which order it was (mantle/chips/decode.c).
//
// THE CHIP ON THE BOARD (IO-APIC), at fec00000. The parts pull its 24 lines, and for each line it has a note: under which number
// to tell the processor, or not at all.
// The parts of this room pull their lines as before (pull and holds, in mantle/chips/chips.c), and both chips hear it: the old
// one and the new one. The system covers the lines of the one it doesn't use.
//
// ACPI: a system can't know which chips there are, on which lines, and how to switch off this board. So the firmware leaves
// tables in the memory, and a small program in a language of its own (its source is test/rooms/pc.asl). They lie at f0000. To the
// switch-off chip belong a few ports, from 600 on: what happened (the power button), what shall be told, off, and a clock of
// 3579545 beats a second.
//
// Everything lies in the extra memory at X_APIC: one page exactly as the processor's handbook draws the chip's page; the numbers
// of mantle/keeping/notebook.c; and the board's chip on the third page.
// A room of the old kind (mantle linux, the first rooms) hasn't got any of this: has_apic says no.

enum { A_ID = 0x20, A_KIND = 0x30, A_TPR = 0x80, A_PPR = 0xa0, A_DONE = 0xb0, A_GROUP = 0xd0, A_FORM = 0xe0, A_ON = 0xf0, A_BUSY = 0x100, A_HELD = 0x180, A_ASKED = 0x200, A_CALL = 0x300, A_TIMER = 0x320, A_LINE0 = 0x350, A_LINE1 = 0x360,
       A_COUNT = 0x380, A_NOW = 0x390, A_SPLIT = 0x3e0,
       OWN_NEXT = 41, OWN_FROM = 42, OWN_CLOCK0 = 43, OWN_HAPPENED = 44, OWN_TELL = 45, OWN_WAITS = 46, B_WHICH = 8192,
           B_LINES = 8200, B_WAS = 8392, NOBODY = 256
       };
u64 newer_off;                                             // 1 = make rooms without all of this, as PCs were before 1996
// has_apic: does this room have the newer chip? Only rooms that start from a disk have it.
u64 has_apic() { return !newer_off && get64(room_note + NOTE_KIND) == 2; }
// apic_is: read a place of the room's pretend APIC, the part that brings interrupts to the processor.
u64 apic_is(u64 at) { u64 *p = (u64 *)extra(APIC_PAGE + at); return p[0] & 0xffffffff; }
// apic_put: write to it.
void apic_put(u64 at, u64 v) { put32(extra(APIC_PAGE + at), v); }
// board: the same for the board of plugs (the IO-APIC), where disk, card and keys are plugged in. It keeps eight bytes for each.
u64 board(u64 at) { u64 *p = (u64 *)extra(APIC_PAGE + at); return p[0]; }
// board_put: write to that.
void board_put(u64 at, u64 v) { u64 *p = (u64 *)extra(APIC_PAGE + at); p[0] = v; }

// The 256 numbers lie in rows of 32, each row 16 bytes behind the one before.   top_of: the biggest number in such a row of rows.
// 256 = none.
// bit_on: set the mark for this number.   bit_off: take it away.   bit_is: is it set?
void bit_on(u64 rows_, u64 n) { u64 at = rows_ + (n >> 5) * 16; apic_put(at, apic_is(at) | (u64)1 << (n & 31)); }
// bit_off: take interrupt number n off one of the three long rows: asked for, busy, held.
void bit_off(u64 rows_, u64 n)
{
    u64 at = rows_ + (n >> 5) * 16; apic_put(at, apic_is(at) & (((u64)1 << (n & 31)) ^ 0xffffffff));
}
// bit_is: is it on that row?
u64 bit_is(u64 rows_, u64 n) { return apic_is(rows_ + (n >> 5) * 16) >> (n & 31) & 1; }
// top_of: the highest number on a row: high ones are more urgent.
u64 top_of(u64 rows_)
{
    u64 i = 8;
    while (i) {
        i--; u64 v = apic_is(rows_ + i * 16);
        if (v) {
            u64 n = 31;
            while (!(v >> n & 1)) n--;
            return i * 32 + n;
        }
    }
    return NOBODY;
}
// apic_awake: has the room switched its APIC on? There are two switches, and both have to be on.
u64 apic_awake() { return own(OWN_APIC) >> 11 & 1 && apic_is(A_ON) >> 8 & 1; }
// apic_take: a number arrives. "held": from a line that is held until it's looked after.
void apic_take(u64 n, u64 held)
{
    if (n < 16 || n > 255 || !apic_awake()) return;
    bit_on(A_ASKED, n);
    if (held) bit_on(A_HELD, n); else bit_off(A_HELD, n);
    own_put(OWN_WAITS, 1);
}
// old_lines: do the old chips reach the processor? In a PC with both, their one wire goes through the new chip, which can cover
// it.
u64 old_lines()
{
    if (!has_apic() || !(own(OWN_APIC) >> 11 & 1)) return 1;
    return !(apic_is(A_LINE0) >> 16 & 1) || (board(B_LINES) & 0x10700) == 0x700;
}

// apic_due: which number would the processor be told now? NOBODY = none. What it's busy with, and what the system calls "more
// important than" (cr8), hold back the others.
// class_up: the bigger of two.
u64 class_up(u64 a, u64 b) { if (a > b) return a; return b; }
// apic_due: which interrupt may come now? The highest one that was asked for, if nothing more urgent is busy.
u64 apic_due()
{
    if (!own(OWN_WAITS)) return NOBODY; u64 n = top_of(A_ASKED); if (n == NOBODY) { own_put(OWN_WAITS, 0); return n; }
    u64 b = top_of(A_BUSY);
    if (b == NOBODY) b = 0;
    if (n >> 4 > class_up(b >> 4, apic_is(A_TPR) >> 4 & 15)) return n;
    return NOBODY;
}
// apic_holds: held back only by cr8? Then the processor shall stop as soon as the room lowers it.
u64 apic_holds() { if (!own(OWN_WAITS) || apic_due() != NOBODY) return 0; return apic_is(A_TPR) >> 4 & 15; }
// apic_told: the room got this one: from asked for to busy.
void apic_told(u64 n) { bit_off(A_ASKED, n); bit_on(A_BUSY, n); }
// apic_done: the room says it's done with the most urgent one. If that plug is still pulled, it comes again.
void apic_done()
{
    u64 n = top_of(A_BUSY); if (n == NOBODY) return; bit_off(A_BUSY, n); if (!bit_is(A_HELD, n)) return;
    // (a held line may ask again now)
    for (u64 i = 0; i < 24; i++) {
        u64 l = board(B_LINES + i * 8);
        if ((l & 255) == n) board_put(B_LINES + i * 8, l & 0xffffffffffffbfff);
    }
}

// THE BOARD'S CHIP.   board_pull: line n was pulled for a moment.   board_looks: which lines are held, and wait to be told?
void board_pull(u64 n)
{
    if (!has_apic()) return;
    if (n == 0) n = 2;
    u64 l = board(B_LINES + n * 8);
    if (!(l >> 16 & 1) && !(l >> 15 & 1) && (l >> 8 & 7) < 2) apic_take(l & 255, 0);
}
// board_looks: which plugs were pulled or let go since the last time?
void board_looks()
{
    u64 h = chip(C_HELD); u64 was = board(B_WAS); if (!h && !was) return; board_put(B_WAS, h);
    for (u64 i = 1; i < 16; i++) {
        if (!(h >> i & 1)) continue; u64 l = board(B_LINES + i * 8); if (l >> 16 & 1) continue;
        if (l >> 15 & 1) {
            // (only if the chip in the processor takes it. While that one sleeps, the line goes on holding, and is told later)
            if (!(l >> 14 & 1) && (l & 255) > 15 && apic_awake()) {
                board_put(B_LINES + i * 8, l | 0x4000); apic_take(l & 255, 1);
            }
        } else if (!(was >> i & 1)) apic_take(l & 255, 0);
    }
}
// beat_waits: does an old beat of the clock still wait to be taken? Then no second one is asked for.
u64 beat_waits()
{
    u64 l = 0x10000; if (has_apic()) l = board(B_LINES + 16); if (!(l >> 16 & 1)) return bit_is(A_ASKED, l & 255);
    return chip(C_LINES + L_ASKED) & 1 && !(chip(C_LINES + L_DEAF) & 1);
}
// board_says: the room reads from the board: first it said which number, now it gets the answer.
u64 board_says(u64 at)
{
    u64 w = board(B_WHICH) & 255; if (at == 0) return w; if (at != 16) return 0;
    if (w == 0) return 1 << 24; if (w == 1) return 0x170011; if (w == 2) return 1 << 24; if (w < 16 || w > 63) return 0;
    return board(B_LINES + (w - 16) / 2 * 8) >> (w & 1) * 32 & 0xffffffff;
}
// board_told: the room writes to it.
void board_told(u64 at, u64 v)
{
    if (at == 0) { board_put(B_WHICH, v & 255); return; } u64 w = board(B_WHICH) & 255; if (at != 16 || w < 16 || w > 63) return;
    u64 where_ = B_LINES + (w - 16) / 2 * 8; u64 l = board(where_);
    if (w & 1) l = (l & 0xffffffff) | (v & 0xff000000) << 32; else {
        l = (l & 0xffffffff00004000) | (v & 0x1afff);
        if (!(l >> 15 & 1)) l = l & 0xffffffffffffbfff;
    }
    board_put(where_, l); board_put(B_WAS, 0);
}

// THE TIMER. It counts down with the quartz of the PC, divided by 1, 2, 4 ... 128. Three ways: once (0), again and again (1), or
// "when the processor's own count of ticks reaches this" (2).
// (a UEFI for pretend PCs doesn't measure: it believes in 1000 million beats a second)
// quartz_: how fast this quartz beats, as the room was told.
u64 quartz_() { if (is_uefi()) return 1000000; return quartz_ms; }
// timer_way: how the APIC's own clock runs: once, again and again, or until a fixed time.
u64 timer_way() { return apic_is(A_TIMER) >> 17 & 3; }
// timer_split: by how much its speed is divided.
u64 timer_split() { u64 d = apic_is(A_SPLIT); d = (d & 3) | (d >> 1 & 4); if (d == 7) return 1; return 2 << d; }
// timer_long: how many of the processor's ticks so many countings of the timer take.
u64 timer_long(u64 count) { return count * timer_split() * ticks_ms / quartz_() + 1; }
// timer_begin: the clock begins to count.
void timer_begin()
{
    u64 n = apic_is(A_COUNT); u64 now = room_ticks(); own_put(OWN_FROM, now);
    if (n && timer_way() < 2) own_put(OWN_NEXT, now + timer_long(n)); else own_put(OWN_NEXT, 0);
}
// timer_now: how far it has counted down.
u64 timer_now()
{
    u64 n = apic_is(A_COUNT);
    if (!n || timer_way() == 2) return 0;
    u64 one = timer_long(n); u64 gone = room_ticks() - own(OWN_FROM);
    if (timer_way() == 1) gone = gone % one; else if (gone >= one) return 0;
    u64 c = gone * quartz_() / ticks_ms / timer_split(); if (c >= n) return 1; return n - c;
}
// deadline_told: the room says at which tick it wants to be woken.
u64 deadline_told(u64 v)
{
    if (!has_apic()) return 0;
    if (timer_way() != 2) return 1;
    own_put(OWN_DEADLINE, v); own_put(OWN_NEXT, v);
    return 1;
}
// apic_next: when does the timer ring next? 0 = it doesn't.   apic_rings: is it time?
u64 apic_next()
{
    if (!has_apic()) return 0;
    u64 t = apic_is(A_TIMER);
    if (t >> 16 & 1 || bit_is(A_ASKED, t & 255)) return 0;
    return own(OWN_NEXT);
}
// apic_rings: has anything become due by now: a plug, or its clock?
void apic_rings()
{
    if (!has_apic()) return;
    board_looks(); u64 next = own(OWN_NEXT);
    if (!next) return;
    u64 now = room_ticks();
    if ((timer_way() == 2 && now < next) || (timer_way() != 2 && !is_over(now, next))) return;
    u64 t = apic_is(A_TIMER); u64 way = timer_way();
    if (way == 1) {
        if (bit_is(A_ASKED, t & 255)) return;
        u64 one = timer_long(apic_is(A_COUNT)); next = next + one;
        if (now > next + one * 50) next = now + one;
        own_put(OWN_NEXT, next);
    }
    else { own_put(OWN_NEXT, 0); own_put(OWN_DEADLINE, 0); }
    if (!(t >> 16 & 1)) apic_take(t & 255, 0);
}
// clock_moved: the room changed the processor's count of ticks. Everything that waits for a certain count goes with it. (Only the
// timer's third way really means the count.)
void clock_moved(u64 by)
{
    for (u64 i = 0; i < 2; i++) {
        u64 at = C_BEATS + i * B_SIZE; chip_put(at + B_START, chip(at + B_START) + by);
        if (chip(at + B_NEXT) != NEVER_YET) chip_put(at + B_NEXT, chip(at + B_NEXT) + by);
    }
    clock_shifted(by); if (disk_(D_WAIT)) put64(room_note + NOTE_DISK + D_WAIT, disk_(D_WAIT) + by);
    own_put(OWN_CLOCK0, own(OWN_CLOCK0) + by); own_put(OWN_FROM, own(OWN_FROM) + by);
    if (own(OWN_NEXT) && timer_way() != 2) own_put(OWN_NEXT, own(OWN_NEXT) + by);
}
// apic_forgets: the whole chip is switched off: what was asked for, and what it was busy with, is gone. The held lines of the
// board may call again when it's back.
void apic_forgets()
{
    for (u64 i = 0; i < 128; i = i + 16) { apic_put(A_ASKED + i, 0); apic_put(A_BUSY + i, 0); apic_put(A_HELD + i, 0); }
    for (u64 i = 0; i < 24; i++) board_put(B_LINES + i * 8, board(B_LINES + i * 8) & 0xffffffffffffbfff);
    own_put(OWN_WAITS, 0);
}
// apic_base_told: the room wants to move its APIC, or switch it on or off. It may switch, but it always stays at the same place.
u64 apic_base_told(u64 v)
{
    if (v >> place_bits() || v & 0x6ff) {
        if (v & 0x400) return 0;
    }
    if (!(v >> 11 & 1) && own(OWN_APIC) >> 11 & 1) apic_forgets();
    own_put(OWN_APIC, 0xfee00100 | (v & 0x800));
    return 1;
}

// THE CHIP'S PAGE, read and written.
// apic_says: the room reads one of the chip's lines.
u64 apic_says(u64 at)
{
    if (at == A_NOW) return timer_now();
    if (at == A_PPR) {
        u64 b = top_of(A_BUSY);
        if (b == NOBODY) b = 0;
        if (b >> 4 > (apic_is(A_TPR) >> 4 & 15)) return b & 0xf0;
        return apic_is(A_TPR);
    }
    if (at < A_ID || at > A_SPLIT || at == A_DONE) return 0;
    return apic_is(at);
}
// apic_writes: a write of the room to one of the APIC's places. What this APIC doesn't have, is ignored.
void apic_writes(u64 at, u64 v)
{
    if (at == A_DONE) { apic_done(); return; }
    if (at == A_TPR) { apic_put(at, v & 255); return; }
    if (at == A_ID || at == A_GROUP) { apic_put(at, v & 0xff000000); return; }
    if (at == A_FORM) { apic_put(at, v | 0xfffffff); return; }
    // (switched off: all its wires are covered)
    if (at == A_ON) {
        apic_put(at, v & 0x3ff);
        if (!(v >> 8 & 1)) for (u64 i = A_TIMER; i <= 0x370; i = i + 16) apic_put(i, apic_is(i) | 0x10000);
        return;
    }
    if (at == A_CALL) {  // a call to a processor. There's only one: so only calls to itself, or to all
        u64 to = v >> 18 & 3; u64 who = apic_is(A_CALL + 16) >> 24; u64 me_ = to == 1 || to == 2;
        if (!to) {
            if (v >> 11 & 1) me_ = who == 255 || (who & apic_is(A_GROUP) >> 24) != 0;
            else me_ = who == 255 || who == apic_is(A_ID) >> 24;
        }
        apic_put(at, v & 0xccfff); if (me_ && (v >> 8 & 7) < 2) apic_take(v & 255, 0); return;
    }
    if (at == A_CALL + 16) { apic_put(at, v & 0xff000000); return; }
    if (at >= A_TIMER && at <= 0x370) {
        u64 way = timer_way(); if (at == A_TIMER) v = v & 0x710ff; else v = v & 0x1a7ff;
        if (!(apic_is(A_ON) >> 8 & 1)) v = v | 0x10000;
        apic_put(at, v); if (at == A_TIMER && way != timer_way()) { own_put(OWN_NEXT, 0); own_put(OWN_DEADLINE, 0); } return;
    }
    if (at == A_COUNT) { if (timer_way() == 2) return; apic_put(at, v); timer_begin(); return; }
    if (at == A_SPLIT) { apic_put(at, v & 11); if (own(OWN_NEXT) && timer_way() < 2) timer_begin(); return; }
}
// one_place: an order of the room at one of the two pages. The chips' lines are 4 bytes long, every 16 bytes; anything else gets
// nothing.
// apic_place: the room reached for the chip's page: which line is it, and did it read or write?
u64 apic_place(u64 p) { return p >> 12 == 0xfee00; }
// board_place: does this place belong to the board?
u64 board_place(u64 p) { return p >> 12 == 0xfec00; }
// apic_outside: the room touched a place where no memory is: was it the APIC or the board? Then read the order it used, and do
// what it means. 1 = it was ours.
u64 apic_outside(u64 place_, u64 how)
{
    if (!has_apic() || how & 4 || !(apic_place(place_) || board_place(place_))) return 0;
    if (apic_place(place_) && !(own(OWN_APIC) >> 11 & 1)) return 0;
    if (!decode(place_ & 0xfffff000, (place_ & 0xfffff000) + PAGE)) return 0;
    for (u64 i = 0; i < 1024; i++) {  // (one order can touch many places; the rest is done when the room comes back to it)
        if (decode_reads) {
            u64 v = 0;
            if (apic_place(decode_from)) v = apic_says(decode_from & 0xff0);
            if (board_place(decode_from)) v = board_says(decode_from & 0xff0);
            decode_got(v >> (decode_from & 3) * 8);
        }
        if (decode_writes && !(decode_to & 3)) {
            if (apic_place(decode_to)) apic_writes(decode_to & 0xff0, decode_value & 0xffffffff);
            if (board_place(decode_to)) board_told(decode_to & 0xff0, decode_value & 0xffffffff);
        }
        if (!decode_next()) break;
    }
    return 1;
}
