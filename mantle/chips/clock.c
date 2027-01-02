// mantle/chips/clock.c: the room's clock: what time it is, and what it plans
// (It goes on in mantle/chips/calendar.c.)
//
// The clock chip: the date, an alarm, and a beat of its own
//
// Every PC has a small chip with a battery (its name is MC146818, or "the RTC"). It knows the time while the PC is off, and keeps
// 128 bytes. A program puts into port 70 which byte it wants, and reads or writes it at port 71:
//   0, 2, 4    seconds, minutes, hours      6 the day of the week (1 = Sunday)      7, 8, 9, 50  day, month, year, and the hundreds of the year      1, 3, 5  the alarm: seconds, minutes, hours (c0 and more = "any")
//   10 (A)     how fast it beats (the lowest four bits), and "I'm just changing the time, wait" (128)
//   11 (B)     what it shall tell: 64 each beat, 32 the alarm, 16 each second. 128 = "stand still, I'm setting you". 4 = plain numbers instead of digits two and two. 2 = 24 hours, not twice 12
//   12 (C)     what happened: the same three bits, and 128 = "that's why I called". Reading it empties it. Until then the chip doesn't call again
//   13 (D)     128 = the battery is good
// It calls on line 8. Older Windows gets its time from its beat.
//
// THE ROOM NEVER CHANGES THE PC'S CLOCK. If it sets the time, only the difference is remembered. Its seconds are counted with the
// room's own ticks; once a minute, and after it stood still, Mantle looks at the
// PC's clock whether that's still right. A room that may not know the date ("hide the date") never gets anything from the PC's
// clock: its time began on 1 January 2020.
//
// Everything lies in the extra memory at X_CLOCK, so it's saved with the room. A save could have been written by hand: so no
// number from there is used as a place, and none makes a loop long.
enum { K_ON = 0, K_SECONDS = 8, K_AT = 16, K_SHIFT = 24, K_HIDDEN = 32, K_A = 40, K_B = 48, K_C = 56, K_NEXT = 64, K_SET = 72, K_QUIET = 80, K_BATTERY = 256,      // K_SECONDS: the time when the room's count of ticks was K_AT. K_SHIFT: what the room made of it. K_SET: 1 = it wrote a new time while the clock stands still. K_QUIET: 1 = it has just read of a beat (clock_happenings, in mantle/chips/calendar.c)
       DAY_SECONDS = 86400, CLOCK_DAYS = 146097 };
// clk: one of the numbers the clock remembers.   clk_put: change it.
u64 clk(u64 at) { return get64(extra(X_CLOCK + at)); }
// clk_put: write one of the clock's numbers.
void clk_put(u64 at, u64 v) { put64(extra(X_CLOCK + at), v); }
// clock_byte: a byte that is kept with the battery.
u64 clock_byte(u64 n) { u8 *p = (u8 *)extra(X_CLOCK + K_BATTERY); return p[n & 127]; }
// clock_byte_put: write it.
void clock_byte_put(u64 n, u64 v) { u8 *p = (u8 *)extra(X_CLOCK + K_BATTERY); p[n & 127] = (u8)v; }
u64 clock_due;  // when the chip wants to do something next, in the room's ticks. 0 = nothing to wait for
u64 clock_looked;                                          // when Mantle last looked at the PC's clock
// clock_second: how many ticks a second has (never 0: others divide by it)
u64 clock_second() { return ticks_ms * 1000 + 1 - (ticks_ms != 0); }

// THE CALENDAR. A time is so many seconds since 1 January 1900 (a Monday). After 400 years it begins again.
// clock_leap: has this year a 29th of February?
u64 clock_leap(u64 y) { return y % 4 == 0 && (y % 100 != 0 || y % 400 == 0); }
// clock_month: how many days this month has.
u64 clock_month(u64 y, u64 m)
{
    if (m == 2) return 28 + clock_leap(y);
    if (m == 4 || m == 6 || m == 9 || m == 11) return 30;
    return 31;
}
u64 clock_is[8];                                           // seconds, minutes, hours, day, month, year, day of the week
// clock_apart: take a number of seconds since 1 January 2000 apart into clock_is.
void clock_apart(u64 t)
{
    t = t % ((u64)CLOCK_DAYS * DAY_SECONDS); u64 d = t / DAY_SECONDS; t = t % DAY_SECONDS;
    clock_is[0] = t % 60; clock_is[1] = t / 60 % 60; clock_is[2] = t / 3600;
    clock_is[6] = (d + 1) % 7 + 1;
    u64 y = 1900;
    while (d >= 365 + clock_leap(y)) {
        d = d - 365 - clock_leap(y); y++;
    }
    u64 m = 1;
    while (d >= clock_month(y, m)) {
        d = d - clock_month(y, m); m++;
    }
    clock_is[3] = d + 1; clock_is[4] = m; clock_is[5] = y;
}
// clock_together: a date and a time as one number of seconds. (A date that doesn't exist becomes one that does.)
u64 clock_together(u64 y, u64 m, u64 d, u64 hours, u64 minutes, u64 seconds)
{
    if (y < 1900 || y > 2299) y = 2000;
    if (m < 1 || m > 12) m = 1;
    if (d < 1) d = 1;
    if (d > clock_month(y, m)) d = clock_month(y, m);
    d--;
    for (u64 i = 1900; i < y; i++) d = d + 365 + clock_leap(i); for (u64 i = 1; i < m; i++) d = d + clock_month(y, i);
    return d * DAY_SECONDS + hours % 24 * 3600 + minutes % 60 * 60 + seconds % 60;
}
// clock_real: what the PC's own clock says. 0 = the room may not know, or the PC has no clock that says something sensible.
u64 clock_real()
{
    if (may_not_date()) return 0;
    u8 t[16]; fill(t, 0, 16); clock_looked = ticks();
    if (!time_reads(t)) return 0;
    u64 y = get16((u64)t);
    if (y < 1998 || y > 2200 || t[2] < 1 || t[2] > 12 || t[3] < 1) return 0;
    return clock_together(y, t[2], t[3], t[4], t[5], t[6]);
}

// WHAT IT TELLS.   clock_calls: does it hold line 8 now?   clock_happened: something happened. It pulls the line only if it
// didn't already.
u64 clock_calls() { return (clk(K_B) & clk(K_C) & 0x70) != 0; }
// clock_happened: a second, a beat or the alarm: note it, and pull the plug if the room wants to know.
void clock_happened(u64 what)
{
    u64 was = clock_calls(); clk_put(K_C, (clk(K_C) | what) & 0x70);
    if (!was && clock_calls()) pull(8);
}
// clock_one: how many ticks between two beats. 0 = it doesn't beat. (32768 a second, halved again and again; the two fastest are
// strange, that's how the chip is.)
u64 clock_one()
{
    u64 a = clk(K_A); u64 r = a & 15;
    if (!r || (a >> 4 & 7) != 2) return 0;
    if (r < 3) r = r + 7;
    return (clock_second() << (r - 1)) / 32768 + 1;
}
// clock_plan: when must Mantle look here again? As long as the room hasn't read what happened, there's nothing to wait for: so a
// fast beat never comes faster than the room listens.
void clock_plan()
{
    clock_due = 0; u64 b = clk(K_B); if (clock_calls()) return; if (b & 64 && clock_one()) clock_due = clk(K_NEXT) | 1;
    if (b & 48 && !(b >> 7 & 1)) {
        u64 e = (clk(K_AT) + clock_second()) | 1;
        if (!clock_due || is_over(clock_due, e)) clock_due = e;
    }
}
// clock_plain: digits as the room wants them back into a number.   clock_digits: the other way round.   n: which byte it is,
// because of the hours.
u64 clock_plain(u64 n, u64 v)
{
    u64 b = clk(K_B); u64 late = 0; u64 half = (n == 4 || n == 5) && !(b & 2);
    if (half) {
        late = v >> 7 & 1; v = v & 127;
    }
    if (!(b & 4)) v = (v >> 4) * 10 + (v & 15);
    if (half) v = v % 12 + late * 12;
    return v;
}
// clock_digits: a number as this clock is set to say it: two digits in one byte or not, 12 hours or 24.
u64 clock_digits(u64 n, u64 v)
{
    u64 b = clk(K_B); u64 late = 0; if (n == 4 && !(b & 2)) { if (v > 11) late = 128; v = v % 12; if (!v) v = 12; }
    if (!(b & 4)) v = two_digits(v); return (v | late) & 255;
}
// (ALARM_ANY: "at any second", or minute, or hour. No number out of two digits gets that big)
enum { ALARM_ANY = 1000 };
// clock_passed: so many seconds went by, and now it's this time. Did the alarm's time lie in between? (At most a day is looked
// through: in one day every alarm rings.)
void clock_passed(u64 many)
{
    if (!many || clk(K_B) >> 7 & 1) return;
    u64 what = 16; u64 a[3];
    for (u64 i = 0; i < 3; i++) {
        a[i] = clock_byte(i * 2 + 1);
        if (a[i] >= 0xc0) a[i] = ALARM_ANY; else a[i] = clock_plain(i * 2 + 1, a[i]);
    }
    if (many > DAY_SECONDS) many = DAY_SECONDS;
    u64 t = (clk(K_SECONDS) + clk(K_SHIFT)) % ((u64)CLOCK_DAYS * DAY_SECONDS) % DAY_SECONDS + DAY_SECONDS;
    for (u64 i = 0; i < many; i++) {
        u64 s = (t - i) % DAY_SECONDS;
        if ((a[0] == ALARM_ANY || a[0] == s % 60) && (a[1] == ALARM_ANY || a[1] == s / 60 % 60)
            && (a[2] == ALARM_ANY || a[2] == s / 3600)) {
            what = 48; break;
        }
    }
    clock_happened(what);
}
// clock_goes: whole seconds that went by, from the ticks into the time.
void clock_goes()
{
    u64 gone = room_ticks() - clk(K_AT);
    if (gone >> 63 || gone < clock_second()) return;
    u64 n = gone / clock_second(); clk_put(K_AT, clk(K_AT) + n * clock_second());
    clk_put(K_SECONDS, clk(K_SECONDS) + n); clock_passed(n);
}
// clock_compare: is it still what the PC's clock says? A second more or less doesn't matter.
void clock_compare()
{
    clock_goes(); u64 t = clock_real();
    if (!t) return;
    u64 by = t - clk(K_SECONDS);
    if (by + 1 < 3) return;
    clk_put(K_SECONDS, t); clk_put(K_AT, room_ticks());
    if (!(by >> 63)) clock_passed(by);
}
// clock_now: the room's date and time, in seconds.
u64 clock_now() { clock_goes(); return clk(K_SECONDS) + clk(K_SHIFT); }
// clock_beats: the beat. If the room missed some, it gets them one after the other, 50 at most, as with the metronome. If it
// doesn't want to be told, nobody waits: only "there was one" is remembered.
void clock_beats()
{
    u64 one = clock_one(); if (!one) return; u64 now = room_ticks(); u64 next = clk(K_NEXT); if (!is_over(now, next)) return;
    if (!(clk(K_B) & 64)) { clk_put(K_NEXT, next + ((now - next) / one + 1) * one); clock_happened(64); return; }
    if (clk(K_C) & 64) return;
    next = next + one;
    if (is_over(now, next + one * 50)) next = now + one;
    clk_put(K_NEXT, next); clock_happened(64);
}
// clock_rings: something is due: go on, and work out what comes next.
void clock_rings() { clock_goes(); clock_beats(); clock_plan(); }
// clock_beat: a thousand times a second.   clock_shifted: the room changed its count of ticks (mantle/chips/apic.c), so
// everything that counts with it moves along.
void clock_beat()
{
    if (!clk(K_ON)) return;
    if (ticks() - clock_looked > clock_second() * 60) {
        clock_looked = ticks(); clock_compare();
    }
    clock_rings();
}
