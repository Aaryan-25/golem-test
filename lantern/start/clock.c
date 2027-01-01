// lantern/start/clock.c: the stopwatch, and waiting for the next picture or a key
// (It belongs to lantern/start/words.c, which says what all of it is about.)

// THE STOPWATCH: the processor counts its own ticks, about a thousand million a second. One order (rdtsc) reads the count; our C
// has no word for it, so it's written here the way the processor reads it, in memory that may be run. (The firmware's timer isn't
// good enough: on the Dell it only rings 18 times a second.)
u8 order_ticks[10] = { 0x0f, 0x31, 0x48, 0xc1, 0xe2, 0x20, 0x48, 0x09, 0xd0, 0xc3 };
// how many of the processor's ticks lie between two ticks of the firmware's clock (a little more than that, to be sure). 0 = it
// doesn't say
u64 tick_long;
u64 rests;  // 1 = the firmware's clock is fine enough to rest between two pictures (drivers/power/clock.c)
// where the order is, and when the next picture is due (ticks_picture, how many ticks one lasts, is in lantern/look/light.c)
u64 watch, next_picture;
// ticks: how many ticks the processor has counted since it was switched on.
u64 ticks() { firmware_function go = (firmware_function)watch; return go(0, 0, 0, 0, 0, 0, 0, 0, 0, 0); }
// watch_start: get the stopwatch ready, and measure how many ticks of the processor one picture lasts. 0 = there's no stopwatch,
// and nothing can move.
u64 watch_start()
{
    if (ask(boot, 64, 1, 16, (u64)&watch, 0, 0, 0)) return 0;
    u64 each = ticker_each(); rests = each && each <= 40000; copy((u8 *)watch, order_ticks, 10);
    u64 t = ticks(); pause(20); ticks_picture = (ticks() - t) * 33 / 20; next_picture = ticks();
    tick_long = each * ticks_picture / 310000;
    return ticks_picture > 0;
}
// picture_key: wait for the next picture, or a key. 0 = it's time for the next picture. (At rest only the eye moves: then half as
// many pictures do, and the laptop stays cooler.)
u64 pointer_at;                                            // when we last looked at the pointer
u64 picture_key()
{
    while (1) {
        u64 k = key_now(); if (k) { p_still = p_goes; pointer_hide(); return k; }
        // The pointer: every 8 thousandths while the arrow is there, else about 12 times a second.
        u64 t = ticks(); u64 gone = (t - pointer_at) * 33 / ticks_picture; u64 each = 80;
        if (p_ready == 1 && p_still < p_goes) each = 8;
        if (gone >= each) { pointer_at = t; if (gone > 1000) gone = 1000; k = pointer_look(gone); if (k) return k; t = ticks(); }
        if (t >= next_picture) {
            next_picture = next_picture + ticks_picture * (1 + (still > rest_after()));
            if (t > next_picture + ticks_picture * 2) next_picture = t;
            return 0;
        }
        // Until the next picture: does at least one whole tick of the firmware's clock fit in? Then the processor may sleep, that
        // tick wakes it in time. On the Dell a tick lasts 55 thousandths of a second. Between 30 pictures a second it doesn't
        // fit, but at rest there are only 15, and there it does. So the eye goes on looking around, and the laptop still gets its
        // rest.
        if (rests || (each == 80 && tick_long && next_picture - t > tick_long)) rest_now(); else pause(1);
    }
}

// menu_form: all sand forms what is open now: the words, and the picture or a look at the word you're on.
u64 lamp_held;  // 1 = the lantern is in your hand (it's the pointer), so it doesn't stand beside the word
// mark_now: does the diamond stand beside the word now?
u64 mark_now() { return look_mark && !lamp_held; }
