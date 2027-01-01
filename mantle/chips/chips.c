// mantle/chips/chips.c: the chips every room has: lines, beats, the serial door
// (It goes on in mantle/chips/numbers.c.)
//
// The chips that make a whole PC: interrupts, the metronome, the serial port, and the processor's own numbers
//
// A system like Linux isn't content with memory and a screen. It wants to be told when something happens, and it wants to know
// how time goes by. In a PC, old chips do that:
//   THE INTERRUPT CHIP (two of them, 8 lines each; their name is 8259). A part of the PC pulls a line: "look at me". The chip decides who goes first, and taps the processor
//       on the shoulder. The system says "done" when it has looked. Line 0 is the metronome, 1 the keyboard, 4 the serial port. The second chip hangs on line 2 of the first.
//   THE METRONOME (8254). It counts down 1193182 times a second from a number the system chose, pulls line 0, and begins again. Linux sets it to 100 beats a second.
//   THE SERIAL PORT, with everything a driver looks for.
//   THE PROCESSOR'S OWN NUMBERS (its handbook calls them MSRs): hundreds of settings, each with a number. A room gets the few it needs, and never touches one of Golem's.
//
// THE ROOM'S OWN TIME: the processor counts its ticks. The room sees that count shifted, so that it began at 0 with the room, and
// stood still whenever the room did. So a room that waited, or came from a save, doesn't notice.
//
// Everything a chip must remember lies in the room's note, from 1024 on (mantle/keeping/note.c), so it's saved with the room.

// ("chips" says where that is.)
// the room's time: what to add to the processor's count; and what the count was when the room last stood still
enum { C_SHIFT = 0, C_TICKS = 8,
       // the two interrupt chips
       C_LINES = 16, L_ASKED = 0, L_BUSY = 8, L_DEAF = 16, L_FIRST = 24, L_STEP = 32, L_LOOK = 40, L_AUTO = 48, L_SIZE = 56,
       // two counters of the metronome
       C_BEATS = 128, B_COUNT = 0, B_START = 8, B_MODE = 16, B_NEXT = 24, B_WAY = 32, B_HALF = 40, B_FIRST = 48, B_KEPT = 56,
           B_READ = 64, B_SIZE = 72,
       C_GATE = 272, C_SERIAL = 280, C_KEYS = 344, C_FAST = 360, C_RESTS = 416, C_PUT = 424, C_TREES = 448, C_HELD = 480,
           C_STAND = 488, C_SIZE = 512
       };
// chip: read a number of a pretend chip. (All eight bytes at once: chip and chip_put are used thousands of times a second.)
u64 chip(u64 at) { u64 *p = (u64 *)(chips + at); return p[0]; }
// chip_put: write one of the numbers that make up the room's chips.
void chip_put(u64 at, u64 v) { u64 *p = (u64 *)(chips + at); p[0] = v; }

// THE TIME
u64 quartz_ms = 25000;  // how many times the PC's quartz beats in it: the timer of the newer interrupt chip counts with it
u64 ticks_ms;                                              // how many ticks in a thousandth of a second
// ticks: how many ticks the processor has counted since it was switched on.
u64 ticks() { return order(DO_TICKS, 0, 0, 0); }
// watch_start: how fast does the processor count? Measure it for a fiftieth of a second. Newer processors also say it themselves,
// exactly: a quartz of 19.2 or 24 or 25 million beats, times one number, divided by another. (Some don't say how fast the quartz
// is: then try the three.) If one fits what was measured, take it.
void watch_start()
{
    u64 t = ticks(); pause(20); ticks_ms = (ticks() - t) / 20; if (what_says(0, 0, 0) < 0x15) return;
    u64 below = what_says(0x15, 0, 0); u64 above = what_says(0x15, 0, 1);
    u64 quartz = what_says(0x15, 0, 2);
    if (!below || !above) return;
    for (u64 i = 0; i < 4; i++) {
        u64 q = quartz;
        if (i == 1) q = 19200000;
        if (i == 2) q = 24000000;
        if (i == 3) q = 25000000;
        u64 e = q / 1000 * above / below;
        if (e * 50 > ticks_ms * 49 && e * 50 < ticks_ms * 51) {
            ticks_ms = e; quartz_ms = q / 1000;
            return;
        }
    }
}
// is_over: is it that time already? (A room can write any number into its count, also one that soon begins at 0 again. So it's
// the distance that counts, not which number is bigger.)
u64 is_over(u64 now, u64 until) { return !((now - until) >> 63); }
// room_ticks: the room's own time. It stands still while the room waits.
u64 room_ticks() { return ticks() + chip(C_SHIFT); }
// time_stops: the room waits: remember what time it was.
void time_stops() { chip_put(C_TICKS, room_ticks()); }
// time_goes_on: it goes on: from the same moment.
void time_goes_on() { chip_put(C_SHIFT, chip(C_TICKS) - ticks()); }

// THE INTERRUPT CHIP
// pull: a part pulls its line. The chip remembers it until the processor has been told.
void board_pull(u64 n);                                    // the newer chip on the board hears it too (mantle/chips/apic.c)
void pull(u64 n) { board_pull(n); u64 at = C_LINES + n / 8 * L_SIZE + L_ASKED; chip_put(at, chip(at) | 1 << (n & 7)); }
// holds: the newer parts don't pull shortly, they hold the line until they've been looked after (then: on = 0). So several of
// them can share one.
void holds(u64 n, u64 on)
{
    u64 h = chip(C_HELD); u64 bit = 1 << (n & 15);
    if (on) h = h | bit; else h = h & (bit ^ 0xffff);
    chip_put(C_HELD, h);
}
// line_first: which line of this chip goes first? 8 = none. A line only gets through if it isn't covered, and nothing more
// important is being looked at.
u64 line_first(u64 which, u64 more)
{
    u64 at = C_LINES + which * L_SIZE;
    u64 asked = (chip(at + L_ASKED) | more | (chip(C_HELD) >> which * 8 & 255)) & (chip(at + L_DEAF) ^ 255);
    u64 busy = chip(at + L_BUSY);
    if (!asked) return 8;                                  // (nearly always: this is looked at each time the room stops)
    for (u64 i = 0; i < 8; i++) { if (busy >> i & 1) return 8; if (asked >> i & 1) return i; }
    return 8;
}
// line_next: which of the 16 goes first? 16 = none.   line_take: the processor is told now. The answer is the number under which
// the system wants to hear of it.
u64 line_next()
{
    if (!(chip(C_LINES + L_ASKED) | chip(C_LINES + L_SIZE + L_ASKED) | chip(C_HELD))) return 16;
    u64 second = line_first(1, 0); u64 more = 0; if (second < 8) more = 4;
    u64 first = line_first(0, more); if (first == 8) return 16; if (first == 2 && more) return 8 + second; return first;
}
// line_take: the processor takes interrupt n from the old chip for that.
u64 line_take(u64 n)
{
    u64 at = C_LINES + n / 8 * L_SIZE; u64 bit = 1 << (n & 7);
    chip_put(at + L_ASKED, chip(at + L_ASKED) & (bit ^ 255));
    if (!chip(at + L_AUTO)) chip_put(at + L_BUSY, chip(at + L_BUSY) | bit);
    if (n > 7 && !chip(C_LINES + L_AUTO)) chip_put(C_LINES + L_BUSY, chip(C_LINES + L_BUSY) | 4);
    return chip(at + L_FIRST) + (n & 7);
}
// lines_told: the system says something to a chip. Setting it up takes three or four steps; after that, one port is for "done",
// and the other for "cover these lines".
void lines_told(u64 which, u64 second, u64 v)
{
    u64 at = C_LINES + which * L_SIZE; u64 step = chip(at + L_STEP);
    if (!second) {
        if (v & 16) {
            chip_put(at + L_STEP, 1 | (v & 2) << 3); chip_put(at + L_ASKED, 0);
            chip_put(at + L_BUSY, 0); chip_put(at + L_DEAF, 0); chip_put(at + L_LOOK, 0);
            chip_put(at + L_AUTO, 0);
            return;
        }
        if (v & 8) { if (v & 2) chip_put(at + L_LOOK, v & 1); return; }
        if (v & 32) {                                      // done: with this one, or with the most important one
            u64 busy = chip(at + L_BUSY); u64 i = v & 7; if (!(v & 64)) { i = 0; while (i < 8 && !(busy >> i & 1)) i++; }
            if (i < 8) chip_put(at + L_BUSY, busy & ((1 << i) ^ 255));
        }
        return;
    }
    if ((step & 15) == 1) {
        chip_put(at + L_FIRST, v & 0xf8);
        if (step & 16) chip_put(at + L_STEP, 3); else chip_put(at + L_STEP, 2);
        return;
    }
    if (step == 2) { chip_put(at + L_STEP, 3); return; }
    if (step == 3) { chip_put(at + L_AUTO, v >> 1 & 1); chip_put(at + L_STEP, 0); return; }
    chip_put(at + L_DEAF, v & 255);
}
// lines_say: what that chip answers when the room reads it.
u64 lines_say(u64 which, u64 second)
{
    u64 at = C_LINES + which * L_SIZE;
    if (second) return chip(at + L_DEAF);
    if (chip(at + L_LOOK)) return chip(at + L_BUSY);
    return chip(at + L_ASKED);
}

// THE METRONOME. It has three counters. The first one beats, the third one is for the loudspeaker, and systems use it to measure
// time. (The second does nothing in a PC of today.)
enum { NEVER_YET = 0 };
// so many countings are so many ticks. (Never 0: others divide by it)
// beat_ticks: how many of the processor's ticks this many beats last.
u64 beat_ticks(u64 count) { u64 t = (count & 0xfffff) * ticks_ms * 1000 / 1193182; if (!t) t = 1; return t; }
// beat_counts: so many ticks as beats of the old clock, which has 1193182 a second.
u64 beat_counts(u64 t) { return t * 1193182 / (ticks_ms * 1000); }
// beat_again: does this beat begin again by itself?
u64 beat_again(u64 at) { u64 m = chip(at + B_MODE); return m == 2 || m == 3; }
// beat_start: one of its counters begins.
void beat_start(u64 at, u64 count)
{
    if (!count) count = 65536;
    u64 now = room_ticks(); chip_put(at + B_COUNT, count); chip_put(at + B_START, now);
    chip_put(at + B_NEXT, now + beat_ticks(count));
}
// beat_now: where the counter is now.
u64 beat_now(u64 at)
{
    u64 count = chip(at + B_COUNT); if (!count) return 0; u64 gone = room_ticks() - chip(at + B_START);
    if (!beat_again(at)) { gone = beat_counts(gone % beat_ticks(65536)); return (count - gone) & 0xffff; }
    gone = beat_counts(gone % beat_ticks(count)); if (chip(at + B_MODE) == 3) gone = gone * 2; return count - gone % count;
}
// beat_out: is this counter's wire up?
u64 beat_out(u64 at)
{
    u64 count = chip(at + B_COUNT);
    if (!count) return 0;
    u64 gone = room_ticks() - chip(at + B_START);
    if (!beat_again(at)) return gone >= beat_ticks(count);
    return gone % beat_ticks(count) < beat_ticks(count) / 2;
}
// beat_waits: was the last beat not heard yet? (With the old chip: it's still asked for, and the system wants to hear of it. With
// the new one: the same, there.)
u64 beat_waits();                                          // further down: mantle/chips/apic.c
// beats: has the first one run out? Then pull line 0. If the room missed many beats (it had to wait for something of Golem's), it
// gets some of them, one after the other.
void beats()
{
    u64 at = C_BEATS; u64 next = chip(at + B_NEXT); if (next == NEVER_YET || beat_waits()) return;
    u64 now = room_ticks(); if (!is_over(now, next)) return;
    pull(0); if (!beat_again(at)) { chip_put(at + B_NEXT, NEVER_YET); return; }
    u64 one = beat_ticks(chip(at + B_COUNT));
    if (one < 1) one = 1;
    next = next + one;
    if (is_over(now, next + one * 50)) next = now + one;
    chip_put(at + B_NEXT, next);
}
// beat_place: which counter is meant?
u64 beat_place(u64 n) { if (n == 0) return C_BEATS; if (n == 2) return C_BEATS + B_SIZE; return 0; }
// beat_keep: "remember where you are now, I'll read it slowly".
void beat_keep(u64 at)
{
    if (!(chip(at + B_KEPT) >> 16)) {
        chip_put(at + B_KEPT, 65536 | (beat_now(at) & 0xffff)); chip_put(at + B_READ, 0);
    }
}
// "HOW DO YOU STAND?" The answer waits for the next reading of this counter: its wire (128), nothing counts yet (64), how it's
// written (16, 32), and its way (2, 4, 8).
// beat_stand_at: where the answer of this counter waits. 0 there = none.
u64 beat_stand_at(u64 at) { return C_STAND + (at != C_BEATS) * 8; }
// beat_stand: put the answer there (256 = there is one). Asked twice, the first answer stays.
void beat_stand(u64 at)
{
    if (chip(beat_stand_at(at))) return;
    chip_put(beat_stand_at(at), 256 | beat_out(at) << 7 | (u64)(!chip(at + B_COUNT)) << 6 | (chip(at + B_WAY) & 3) << 4
        | (chip(at + B_MODE) & 7) << 1);
}
// beats_told: the room sets a counter.
void beats_told(u64 port, u64 v)
{
    if (port == 0x43) {
        // (one order for several counters: remember where you are (not 32), and how do you stand (not 16))
        if (v >> 6 == 3) {
            if (!(v & 32)) { if (v & 2) beat_keep(C_BEATS); if (v & 8) beat_keep(C_BEATS + B_SIZE); }
            if (!(v & 16)) { if (v & 2) beat_stand(C_BEATS); if (v & 8) beat_stand(C_BEATS + B_SIZE); }
            return;
        }
        u64 at = beat_place(v >> 6); if (!at) return; u64 way = v >> 4 & 3; if (!way) { beat_keep(at); return; }
        u64 m = v >> 1 & 7;
        if (m > 5) m = m - 4;
        chip_put(at + B_MODE, m); chip_put(at + B_WAY, way); chip_put(at + B_HALF, 0);
        chip_put(at + B_KEPT, 0); chip_put(at + B_READ, 0); chip_put(at + B_COUNT, 0); chip_put(beat_stand_at(at), 0);
        chip_put(at + B_NEXT, NEVER_YET);
        return;
    }
    u64 at = beat_place(port - 0x40); if (!at) return; u64 way = chip(at + B_WAY);
    if (way == 1) { beat_start(at, v); return; } if (way == 2) { beat_start(at, v << 8); return; }
    if (!chip(at + B_HALF)) { chip_put(at + B_FIRST, v); chip_put(at + B_HALF, 1); return; }  // both halves, the small one first
    chip_put(at + B_HALF, 0); beat_start(at, v << 8 | chip(at + B_FIRST));
}
// beats_say: the room reads one.
u64 beats_say(u64 port)
{
    u64 at = beat_place(port - 0x40); if (port == 0x43 || !at) return 255;
    u64 stands = chip(beat_stand_at(at)); if (stands) { chip_put(beat_stand_at(at), 0); return stands & 255; }
    u64 kept = chip(at + B_KEPT); u64 n = kept & 0xffff; if (!(kept >> 16)) n = beat_now(at); u64 way = chip(at + B_WAY);
    if (way == 1) { chip_put(at + B_KEPT, 0); return n & 255; } if (way == 2) { chip_put(at + B_KEPT, 0); return n >> 8 & 255; }
    if (!chip(at + B_READ)) { chip_put(at + B_READ, 1); return n & 255; }
    chip_put(at + B_READ, 0); chip_put(at + B_KEPT, 0); return n >> 8 & 255;
}
// Port 61: is the third counter let go (1), does the loudspeaker hear it (2); and back: its wire (32), and a bit that changes all
// the time (16).
// gate_told: the room writes to port 61.   gate_says: it reads it.
void gate_told(u64 v)
{
    if (v & 1 && !(chip(C_GATE) & 1)) chip_put(C_BEATS + B_SIZE + B_START, room_ticks());
    chip_put(C_GATE, v & 15);
}
// gate_says: door 0x61: is the beeper on, and has its counter run out?
u64 gate_says() { return chip(C_GATE) | (room_ticks() / (ticks_ms * 15 / 1000 + 1) & 1) << 4 | beat_out(C_BEATS + B_SIZE) << 5; }

// THE SERIAL PORT. Eight doors. The first two get another meaning (its speed) when bit 128 of the fourth is on. What the room
// says goes to "said" (mantle/chips/parts.c).
enum { S_WISH = 0, S_FORM = 8, S_WIRES = 16, S_FREE = 24, S_SPEED = 32, S_SPEED2 = 40, S_EMPTY = 48, S_ROWS = 56 };
void serial_say(u64 letter);                               // further down: mantle/chips/parts.c
// serial: one of the numbers this port remembers.
u64 serial(u64 at) { return chip(C_SERIAL + at); }
// serial_empty: the letter is gone, and the serial port tells the room that it can take the next one.
void serial_empty() { chip_put(C_SERIAL + S_EMPTY, 1); if (serial(S_WISH) & 2) pull(4); }
// serial_told: the room writes to its serial line. What it says there can be read in a test.
void serial_told(u64 door, u64 v)
{
    u64 speed = serial(S_FORM) >> 7 & 1;
    if (door == 0) {
        if (speed) {
            chip_put(C_SERIAL + S_SPEED, v);
            return;
        }
        if (!(serial(S_WIRES) & 16)) serial_say(v);
        serial_empty();
    }
    if (door == 1) {
        if (speed) {
            chip_put(C_SERIAL + S_SPEED2, v);
            return;
        }
        u64 had = serial(S_WISH); chip_put(C_SERIAL + S_WISH, v & 15);
        if (v & 2 && !(had & 2)) serial_empty();
    }
    if (door == 2) chip_put(C_SERIAL + S_ROWS, v & 1);
    if (door == 3) chip_put(C_SERIAL + S_FORM, v);
    if (door == 4) chip_put(C_SERIAL + S_WIRES, v & 31);
    if (door == 7) chip_put(C_SERIAL + S_FREE, v);
}
// serial_says: the room reads from it. Nobody ever says anything.
u64 serial_says(u64 door)
{
    u64 speed = serial(S_FORM) >> 7 & 1;
    if (door == 0) { if (speed) return serial(S_SPEED); return 0; }
    if (door == 1) { if (speed) return serial(S_SPEED2); return serial(S_WISH); }
    // why did you pull the line?
    if (door == 2) {
        u64 r = serial(S_ROWS) * 0xc0;
        if (serial(S_EMPTY) && serial(S_WISH) & 2) {
            chip_put(C_SERIAL + S_EMPTY, 0);
            return r | 2;
        }
        return r | 1;
    }
    if (door == 3) return serial(S_FORM);
    if (door == 4) return serial(S_WIRES);
    if (door == 5) return 0x60;
    if (door == 7) return serial(S_FREE);
    u64 w = serial(S_WIRES); if (!(w & 16)) return 0xb0;   // (a wire from the port back into itself: how drivers test it)
    return (w & 2) << 3 | (w & 1) << 5 | (w & 12) << 4;
}
