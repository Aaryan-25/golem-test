// mantle/chips/calendar.c: the room's clock: what the room reads and writes there
// (It belongs to mantle/chips/clock.c, which says what all of it is about.)

// clock_shifted: the room's time was moved: move the clock's plans with it.
void clock_shifted(u64 by)
{
    if (!clk(K_ON)) return;
    clk_put(K_AT, clk(K_AT) + by); clk_put(K_NEXT, clk(K_NEXT) + by); clock_plan();
}

// THE PORTS.   clock_place: which of the parts of a time is this byte? 9 = none.
u64 clock_place(u64 n)
{
    if (n == 0 || n == 2 || n == 4) return n / 2;
    if (n > 6 && n < 10) return n - 4;
    if (n == 6) return 6;
    if (n == 50) return 7;
    return 9;
}
// clock_part: year, month, day, hour, minute or second.
u64 clock_part(u64 n)
{
    u64 p = clock_place(n);
    if (p == 7) return clock_is[5] / 100;
    if (p == 5) return clock_is[5] % 100;
    return clock_is[p & 7];
}
// clock_size: how much memory there is: the battery keeps that too. The room can't change these. 256 = it isn't one of them.
u64 clock_size(u64 n)
{
    u64 above = (room_size - 0x100000) / 1024;
    if (above > 0xffff) above = 0xffff;
    u64 far_above = 0;
    if (room_size > 0x1000000) far_above = (room_size - 0x1000000) / 65536;
    if (n == 0x15) return 0x80;
    if (n == 0x16) return 2;
    if (n == 0x17 || n == 0x30) return above & 255;
    if (n == 0x18 || n == 0x31) return above >> 8;
    if (n == 0x34) return far_above & 255;
    if (n == 0x35) return far_above >> 8 & 255;
    if (n > 0x5a && n < 0x5e) return 0; return 256;        // (memory above 4 GB: none)
}
// clock_says: for Golem as the BIOS (mantle/bios/tools.c): always digits two and two, and 24 hours, however the room set the
// chip.
u64 clock_says(u64 n) { if (clock_place(n) == 9) return 0; clock_apart(clock_now()); return two_digits(clock_part(n)); }
// clock_happenings: the room reads byte 12, "what happened". Windows reads it again and again until no beat stands there any more.
// On a slow PC each such look takes longer than a beat, so the next beat always stood there already, and Windows never got out.
// So after a look that brought a beat, the next look brings none, unless the clock has called in between. No beat is lost by
// that: one that came too early is taken back, and comes again at once.
u64 clock_happenings()
{
    u64 quiet = clk(K_QUIET);
    if (!quiet) clock_beats();
    u64 c = clk(K_C); u64 keep = 0;
    if (quiet && c & 64) {
        if (clk(K_B) & 64) clk_put(K_NEXT, clk(K_NEXT) - clock_one()); else keep = 64;
        c = c & 0x30;
    }
    c = c | ((clk(K_B) & c & 0x70) != 0) << 7;
    clk_put(K_C, keep); clk_put(K_QUIET, c >> 6 & 1); clock_plan(); return c;
}
// clock_reads: the room reads byte n of the clock.
u64 clock_reads(u64 n)
{
    n = n & 127; u64 b = clk(K_B); clock_goes();
    // (the last two thousandths of each second: "wait")
    if (n == 10) {
        u64 left = clk(K_AT) + clock_second() - room_ticks();
        return clk(K_A) | (!(b >> 7 & 1) && left < clock_second() / 1000000 * 2228 + 1) << 7;
    }
    if (n == 11) return b; if (n == 13) return 128;
    if (n == 12) return clock_happenings();
    u64 s = clock_size(n); if (s < 256) return s; if (clock_place(n) == 9 || (b >> 7 & 1 && n != 6)) return clock_byte(n);
    clock_apart(clk(K_SECONDS) + clk(K_SHIFT)); return clock_digits(n, clock_part(n));
}
// clock_holds: put the time as it is now into the bytes, so that the room can change them.   clock_lets_go: the bytes are the
// time now. Only the difference is kept.
void clock_holds()
{
    clock_apart(clock_now());
    for (u64 n = 0; n < 51; n++) if (clock_place(n) != 9) clock_byte_put(n, clock_digits(n, clock_part(n)));
}
// clock_lets_go: the room had stopped the clock to set it. Now it goes on, from the new time.
void clock_lets_go()
{
    u64 h = clock_plain(50, clock_byte(50)); if (h < 19 || h > 22) h = 20;
    u64 t = clock_together(h * 100 + clock_plain(9, clock_byte(9)) % 100, clock_plain(8, clock_byte(8)),
        clock_plain(7, clock_byte(7)), clock_plain(4, clock_byte(4)), clock_plain(2, clock_byte(2)),
        clock_plain(0, clock_byte(0)));
    clk_put(K_SHIFT, t - clk(K_SECONDS)); clk_put(K_SET, 0);
}
// clock_told: the room writes to it.
void clock_told(u64 n, u64 v)
{
    n = n & 127; v = v & 255; u64 b = clk(K_B); clock_goes();
    if (n == 10) {
        u64 was = clock_one(); clk_put(K_A, v & 127); u64 one = clock_one();
        if (one != was) clk_put(K_NEXT, room_ticks() + one);
        clock_plan();
        return;
    }
    if (n == 11) {
        u64 was = clock_calls(); u64 still = v >> 7 & 1;
        if (still) v = v & 0xef;
        if (still && !(b >> 7 & 1)) {
            clock_holds(); clk_put(K_SET, 0);
        }
        if (v & 64 && !(b & 64)) clk_put(K_NEXT, room_ticks() + clock_one());
        clk_put(K_B, v);
        if (!still && b >> 7 & 1 && clk(K_SET)) {
            clk_put(K_AT, room_ticks()); clock_lets_go();
        }
        if (!was && clock_calls()) pull(8);
        clock_plan();
        return;
    }
    if (n == 6 || n == 12 || n == 13 || clock_size(n) < 256) return;
    if (clock_place(n) == 9) { clock_byte_put(n, v); return; }
    if (b >> 7 & 1) { clock_byte_put(n, v); clk_put(K_SET, 1); return; }
    clock_holds(); clock_byte_put(n, v); clock_lets_go();  // (changed while it runs: just this one)
}

// clock_begins: a new time from the PC, or the made-up one.   clock_start: a new room, or it's switched on again: then the time
// and the bytes stay (the battery), but it doesn't call any more.
// clock_wake: a room that stood still goes on, perhaps a save, and perhaps with another promise about the date than before.
void clock_begins()
{
    u64 t = clock_real();
    if (!t) t = clock_together(2020, 1, 1, 12, 0, 0);
    clk_put(K_SECONDS, t); clk_put(K_AT, room_ticks()); clk_put(K_SHIFT, 0);
    clk_put(K_HIDDEN, may_not_date()); clk_put(K_ON, 1); clk_put(K_B, clk(K_B) & 0x7f);
}
// clock_wake: the room goes on after waiting. What would be nonsense by now is put right.
void clock_wake()
{
    if (!clk(K_ON) || clk(K_HIDDEN) != may_not_date()) clock_begins();
    u64 gone = room_ticks() - clk(K_AT);
    if (gone >> 63) clk_put(K_AT, room_ticks());
    u64 far = clk(K_NEXT) - room_ticks();
    if (far >> 63 || far > clock_second()) clk_put(K_NEXT, room_ticks() + clock_one());
    clock_compare(); clock_plan();
}
// (byte 15: "why I restarted". Every BIOS empties it)
void clock_start() { clk_put(K_A, 0x26); clk_put(K_B, 2); clk_put(K_C, 0); clk_put(K_QUIET, 0); clock_byte_put(15, 0); clock_wake(); }
