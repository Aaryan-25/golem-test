// mantle/chips/parts.c: the pretend parts: what the room finds when it looks around
//
// A program finds the parts of a PC through ports: numbered doors, where it puts a byte in, or takes one out. The room never
// reaches a real port. Every try stops it, and lands here. The parts so far:
//   3f8 to 3ff   the serial port: the oldest way for a PC to say something, and every system knows it (mantle/chips/chips.c)
//   20, 21, a0, a1  the interrupt chips      40 to 43, 61  the metronome (both: mantle/chips/chips.c)
//   60, 64       the keyboard: 64 says if a key is waiting, 60 gives it. Every key has a number, and says it again plus 128 when it's let go
//   3d4, 3d5     the text screen: only where the cursor is. The letters themselves lie in the room's memory, at b8000 (mantle/view/screen.c shows them)
//   70, 71       the clock: put into 70 what you want to know, take it from 71 (mantle/chips/clock.c)
// At every other port there's nothing, and nothing answers as it does in a real PC: with all ones.

// How a room ended (mantle/making/room.c):
enum { E_NONE = 0, E_RESTS = 1, E_HUNG = 2, E_CRASHED = 3, E_YOU = 4, E_REFUSED = 5, E_UNKNOWN = 6, E_AGAIN = 7, E_BROKEN = 8,
    E_WALL = 9, E_KINDS = 10 };
u64 ended, ended_why, rounds;

u8 *said; u64 said_size; enum { SAID_ROOM = 16384 };       // what the room said through its serial port

// What the parts remember. It lies in the room's note (mantle/keeping/note.c), so it's kept and saved along with the room.
enum { P_KEYS = 0, P_FIRST = 64, P_COUNT = 72, P_ASKED = 80, P_SCREEN_LINE = 88, P_CLOCK_LINE = 96, P_SCREEN = 104, P_LAST = 136,
    P_FRESH = 144, P_SIZE = 200 };
u64 resting_;                                              // the room looked for a key and there was none: a good moment to rest
// (P_LAST: the byte that door 60 gave last: it stays there until the next one comes. P_FRESH: 1 = the room's own program fetched
// it, and the BIOS hasn't seen it: old programs look at a key first, and then call the BIOS's piece, which fetches the same byte
// once more.)
// key_put: put a key's number in the row of waiting ones.
void key_put(u64 n)
{
    u64 c = get64(parts + P_COUNT);
    if (c >= 60) return;
    u8 *k = (u8 *)parts; k[(get64(parts + P_FIRST) + c) % 64] = (u8)n;
    put64(parts + P_COUNT, c + 1);
    if (chip(C_KEYS) & 1) pull(1);
}
// key_take: the room fetches a key's number. (Nothing new: the last byte once more, as a real one does.)
u64 key_take()
{
    u64 c = get64(parts + P_COUNT);
    if (!c) return get64(parts + P_LAST) & 255;
    u8 *k = (u8 *)parts; u64 f = get64(parts + P_FIRST) % 64; u64 n = k[f];
    // (more are waiting: pull the line again)
    put64(parts + P_FIRST, (f + 1) % 64); put64(parts + P_COUNT, c - 1); put64(parts + P_LAST, n);
    if (c > 1 && chip(C_KEYS) & 1) pull(1);
    return n;
}
// keyboard_told: the room says something to the keyboard. It answers what a real one does.
void keyboard_told(u64 port, u64 value)
{
    if (port == 0x64) {
        put64(parts + P_ASKED, value);
        if (value == 0xaa) key_put(0x55);
        if (value == 0xab) key_put(0);
        if (value == 0xd0) key_put(3);
        // (fe: the oldest way to restart a PC)
        if (value == 0x20) { u64 is = chip(C_KEYS); if (!is) is = 0x45; key_put(is); } if (value == 0xfe) ended = E_AGAIN; return;
    }
    u64 a = get64(parts + P_ASKED); put64(parts + P_ASKED, 0);
    // its settings. 1 = pull line 1 when there's a key
    if (a == 0x60) { chip_put(C_KEYS, value); if (value & 1 && get64(parts + P_COUNT)) pull(1); return; }
    if (a == 0xd1 || a == 0xd3 || a == 0xd4) return;       // (for a mouse, and there is none)
    key_put(0xfa); if (value == 0xff) key_put(0xaa); if (value != 0xf2) return;
    // ("what are you?" 83. But the chip turns the keyboard's own numbers into the old ones, if its settings say so (64), and then
    // 83 becomes 41: ReactOS's starter wants exactly that)
    key_put(0xab); u64 is = chip(C_KEYS); if (!is || is & 64) key_put(0x41); else key_put(0x83);
}
// two_digits: the clock keeps its digits two and two, each with its own four bits: 45 is 4 * 16 + 5. (The clock:
// mantle/chips/clock.c)
u64 two_digits(u64 n) { return n / 10 * 16 + n % 10; }
u64 clock_reads(u64 n); void clock_told(u64 n, u64 v);     // further down: mantle/chips/calendar.c

// serial_say: a letter from the room. When the paper is full, the first half goes.
void serial_say(u64 letter)
{
    if (said_size + 1 >= SAID_ROOM) { copy(said, said + SAID_ROOM / 2, SAID_ROOM / 2); said_size = said_size - SAID_ROOM / 2; }
    said[said_size] = (u8)letter; said_size++;
}

// further down: mantle/chips/plugs.c, the bigger parts
u64 plugs_in(u64 port, u64 bytes, u64 *v); u64 plugs_out(u64 port, u64 value, u64 bytes);
// port_in: the room reads from a port: which of the pretend parts answers, and what?
u64 port_in(u64 port, u64 bytes)
{
    u64 v = 0; if (plugs_in(port, bytes, &v)) return v;
    if (port == 0x64) { if (get64(parts + P_COUNT)) return 0x15; if (!chip(C_KEYS)) resting_ = 1; return 0x14; }
    if (port == 0x60) return key_take();
    if (port == 0x71) return clock_reads(get64(parts + P_CLOCK_LINE));
    if (port == 0x3d5) { u8 *s = (u8 *)parts + P_SCREEN; return s[get64(parts + P_SCREEN_LINE) & 31]; }
    if (port >= 0x3f8 && port <= 0x3ff) return serial_says(port - 0x3f8);
    if (port == 0x20 || port == 0x21) return lines_say(0, port & 1);
    if (port == 0xa0 || port == 0xa1) return lines_say(1, port & 1);
    if (port >= 0x40 && port <= 0x43) return beats_say(port); if (port == 0x61) return gate_says();
    if (port == 0x92) return 2;                            // ("the memory above 1 MB is reachable")
    ports_refused++; tried_door(port); if (bytes == 1) return 0xff; if (bytes == 2) return 0xffff; return 0xffffffff;
}
// port_out: a room writes to a door. First our plugs are asked, then the oldest parts of a PC. What nobody has, disappears.
void port_out(u64 port, u64 value, u64 bytes)
{
    if (plugs_out(port, value, bytes)) return;
    // (two doors of the screen at once: which number, and what goes in)
    if (bytes == 2 && port == 0x3d4) { port_out(port, value & 255, 1); port_out(port + 1, value >> 8 & 255, 1); return; }
    if (port >= 0x3f8 && port <= 0x3ff) { serial_told(port - 0x3f8, value & 255); return; }
    if (port == 0x20 || port == 0x21) {
        lines_told(0, port & 1, value & 255);
        return;
    }
    if (port == 0xa0 || port == 0xa1) {
        lines_told(1, port & 1, value & 255);
        return;
    }
    if (port >= 0x40 && port <= 0x43) { beats_told(port, value & 255); return; } if (port == 0x61) { gate_told(value); return; }
    if (port == 0x60 || port == 0x64) { keyboard_told(port, value); return; }
    // two more ways to restart a PC
    if ((port == 0x92 && value & 1) || (port == 0xcf9 && value & 4)) { ended = E_AGAIN; return; }
    if (port == 0x70) { put64(parts + P_CLOCK_LINE, value & 127); if (bytes == 2) clock_told(value, value >> 8); return; }
    if (port == 0x71) { clock_told(get64(parts + P_CLOCK_LINE), value); return; }
    if (port == 0x3d4) { put64(parts + P_SCREEN_LINE, value & 31); return; }
    if (port == 0x3d5) { u8 *s = (u8 *)parts + P_SCREEN; s[get64(parts + P_SCREEN_LINE) & 31] = (u8)value; return; }
    ports_refused++; tried_door(port);
}

// processor_says: the room asks the processor what it is (cpuid). It gets the real answer, minus what a room can't have: a room
// maker of its own, several cores, and parts that aren't made yet. (In the answers each part is one bit; so these numbers say
// which bits may stay.) The bit that says "you're in a pretend PC" (31) stays off.
// What is promised here must work: each bit that stays is either something the processor does by itself inside the room, or
// something Mantle answers.
u64 is_uefi(); u64 has_apic();                                            // further down: mantle/making/uefi.c
void processor_says(u64 boxes)
{
    u8 c[16]; u64 what = get32(boxes); u64 more = get32(boxes + 8);
    // Which question is the highest? A real one answers every higher one like that one, also at 40000000, where pretend PCs like
    // to say who made them.
    u64 top = what_says(0, 0, 0); if (top > 0x16) top = 0x16;
    if (what > top && (what < 0x80000000 || what > what_says(0x80000000, 0, 0))) what = top;
    order(DO_TELL, what, more, (u64)c); u64 ax = get32((u64)c); u64 bx = get32((u64)c + 4);
    u64 cx = get32((u64)c + 8); u64 dx = get32((u64)c + 12);
    u64 avx = kinds_big >> 2 & 1; u64 xs = kinds_big != 0; u64 apic = has_apic(); u64 on = noted(0x6006) >> 18 & 1;
    if (what == 1) {
        // the main list. Only if the room can use the big boxes, the parts that need them (xsave, AVX, FMA, F16C) stay
        cx = cx & (0x42da2203 | xs << 26 | avx << 12 | avx << 28 | avx << 29 | apic << 24) & 0xf7ffffff;
        if (xs && on) cx = cx | 1 << 27;
        dx = dx & (0x78bfbff ^ (1 ^ apic) << 9); bx = (bx & 0xffff) | 0x10000;
    }
    if (!what) ax = top;
    if (what == 4) ax = ax & 0x3fff;                       // (one core, which shares nothing with others)
    if (what == 6) { ax = apic << 2; bx = 0; cx = 0; dx = 0; }      // (the timer inside the processor goes on while it rests)
    if (what == 7) {                                       // the second list
        if (more) {
            ax = 0; bx = 0; cx = 0; dx = 0;
        } else {
            bx = bx & (0x219c028b | avx << 5 | (stops2 >> 12 & 1) << 10);
            cx = cx & (4 | (stops2 >> 3 & 1) << 22); dx = dx & 0x410; ax = 0;
        }
    }
    if (what == 13) {
        // the big boxes: which kinds, and how much memory they need. Mantle doesn't have the newest way to put them away (xsaves)
        if (!xs || (more > 1 && (more > 2 || !avx))) { ax = 0; bx = 0; cx = 0; dx = 0; }
        else if (!more) { ax = kinds_big; cx = 576 + avx * 256; bx = 576; if (on && own(OWN_KINDS) & 4) bx = cx; dx = 0; }
        else if (more == 1) { ax = ax & 7; bx = 0; cx = 0; dx = 0; }
    }
    if (what == 0x80000001 && !(stops2 >> 3 & 1)) dx = dx & 0xf7ffffff;
    // (that would name the real quartz: mantle/chips/apic.c, quartz_)
    if (what == 0x80000008) bx = 0; if ((what == 0x15 || what == 0x16) && is_uefi()) { ax = 0; bx = 0; cx = 0; dx = 0; }
    if (what == 5 || (what > 7 && what < 0x15 && what != 13)) { ax = 0; bx = 0; cx = 0; dx = 0; }
    put64(boxes, ax); put64(boxes + 24, bx); put64(boxes + 8, cx); put64(boxes + 16, dx);
}
