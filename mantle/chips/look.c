// mantle/chips/look.c: can this PC make rooms?
//
// Three things are needed. The processor must have a room maker (Intel's; AMD has another one, which isn't here yet). It must be
// able to put a wall around memory, and to run a room from the very first order on, as a real PC starts. And the PC's BIOS must
// not have locked it.

// The processor's own numbers that matter here (its handbook calls them MSRs).
enum { N_LOCK = 0x3a, N_ROOMS = 0x480, N_WAKE = 0x481, N_STOPS = 0x482, N_LEAVE = 0x483, N_ENTER = 0x484, N_MORE = 0x485, N_CR0_ON = 0x486, N_CR0_MAY = 0x487,
       N_CR4_ON = 0x488, N_CR4_MAY = 0x489, N_STOPS2 = 0x48b, N_WALL = 0x48c, N_TRUE = 0x48d };
// inside: read one of the processor's own numbers (rdmsr).
u64 inside(u64 n) { return order(DO_INSIDE, n, 0, 0); }
// Which numbers tell about the switches: newer processors have a second, more exact row of them.
// exact: the more exact number for these switches, if the processor has it.
u64 exact(u64 n) { if (inside(N_ROOMS) >> 55 & 1 && n >= N_WAKE && n <= N_ENTER) return n + N_TRUE - N_WAKE; return n; }
// may: may this switch be on? (The upper half of the number says which may be on, the lower half which must be.)
u64 may(u64 n, u64 bit) { return inside(exact(n)) >> (32 + bit) & 1; }

// line: one line of the look at the processor.
void line(u8 *how, u8 *what) { show((u8 *)"  "); show(how); show((u8 *)"  "); show_line(what); }
// good: this is fine.
void good(u8 *what) { line((u8 *)"ok  ", what); }
// bad: this isn't: without it there are no rooms.
void bad(u8 *what) { line((u8 *)"NO  ", what); }

// look: say what is there. 1 = rooms can be made.
u64 look()
{
    // Whose processor is it? Only Intel's way is known.
    u8 c[16]; u8 t[64]; fill(t, 0, 64); order(DO_TELL, 0, 0, (u64)c); u64 most = get32((u64)c);
    put32((u64)t, get32((u64)c + 4)); put32((u64)t + 4, get32((u64)c + 12));
    put32((u64)t + 8, get32((u64)c + 8));
    if (!same(t, (u8 *)"GenuineIntel")) {
        show((u8 *)"  The processor is by "); show(t); show_line((u8 *)".");
        bad((u8 *)"Mantle only knows Intel's room maker so far");
        return 0;
    }
    // Can it make rooms at all, and did the BIOS switch that on?
    order(DO_TELL, 1, 0, (u64)c);
    if (most < 1 || !(c[8] >> 5 & 1)) { bad((u8 *)"this processor has no room maker (VT-x), or the PC hides it"); return 0; }
    good((u8 *)"the processor has a room maker (VT-x)");
    u64 lock = inside(N_LOCK);
    if (lock & 1 && !(lock & 4)) {
        bad((u8 *)"the BIOS has it switched off, and locked. Dell: restart, F2, Virtualization Support, Virtualization: on. Then Apply");
        return 0;
    }
    if (!(lock & 1)) {
        good((u8 *)"the BIOS left it open; Mantle switches it on until the next restart");
        order(DO_SET_INSIDE, N_LOCK, lock | 5, 0);
        if ((inside(N_LOCK) & 5) != 5) {
            bad((u8 *)"but the processor didn't take it");
            return 0;
        }
    }
    else good((u8 *)"the BIOS allows it");
    // What Mantle needs from it: a wall around memory, and rooms that begin like a real PC.
    if (!may(N_STOPS, 31) || !may(N_STOPS2, 1)) { bad((u8 *)"it can't put a wall around memory (EPT)"); return 0; }
    u64 wall = inside(N_WALL);
    if (!(wall >> 6 & 1) || !(wall >> 14 & 1)) {
        bad((u8 *)"its wall around memory is of a kind Mantle doesn't know");
        return 0;
    }
    good((u8 *)"it can put a wall around memory (EPT)");
    if (!may(N_STOPS2, 7)) { bad((u8 *)"a room can't start as a real PC does (unrestricted guest)"); return 0; }
    good((u8 *)"a room can start as a real PC does");
    // This one is only nice to have.
    if (may(N_WAKE, 6)) good((u8 *)"it has a timer that wakes Mantle while a room runs");
    else line((u8 *)"--  ", (u8 *)"no timer of its own for rooms: the PC's clock has to do");
    return 1;
}

// memory_look: how big can a room be on this PC? The firmware has a list of its memory: from where, how many pages, and what it's
// used for (7 = free). A room needs one piece without a gap. Pieces that lie next to each other count as one, wherever they stand
// in the list.
void memory_look()
{
    u8 size[8]; u8 key_[8]; u8 each_[8]; u8 version_[8]; u8 *map = take(65536);
    if (!map) return;
    put64((u64)size, 65536); put64((u64)each_, 0);
    if (ask(boot, 56, (u64)size, (u64)map, (u64)key_, (u64)each_, (u64)version_, 0)) put64((u64)size, 0);
    u64 each = get64((u64)each_); u64 all = get64((u64)size); if (each < 40 || all > 65536) all = 0;
    u64 free_ = 0; u64 most = 0; u64 most_at = 0;
    for (u64 i = 0; i + 40 <= all; i = i + each) {
        if (get32((u64)map + i) != 7) continue;
        u64 from = get64((u64)map + i + 8); u64 end = from + get64((u64)map + i + 24) * 4096;
        free_ = free_ + end - from; u64 grew = 1;
        while (grew) {
            grew = 0;
            for (u64 k = 0; k + 40 <= all; k = k + each) if (get32((u64)map + k) == 7 && get64((u64)map + k + 8) == end
                && get64((u64)map + k + 24)) {
                end = end + get64((u64)map + k + 24) * 4096; grew = 1;
            }
        }
        if (end - from > most) { most = end - from; most_at = from; }
    }
    give(map); if (!free_) return;
    show((u8 *)"  memory: "); show_number(free_ / 1048576);
    show((u8 *)" MB are free now, the biggest piece has "); show_number(most / 1048576);
    show((u8 *)" MB (from "); show_number(most_at / 1048576);
    show_line((u8 *)" MB on). A room may lie in several pieces. A disk up to 64 MB lies in memory too; a bigger one takes 32 MB and a little more");
}
