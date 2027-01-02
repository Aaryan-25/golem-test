// mantle/making/run.c: a room: running it, opening it, and closing it
// (It belongs to mantle/making/room.c, which says what all of it is about.)

// nap_: how long until Mantle has to look again: a hundredth of a second, or until the next beat. But never no time at all: then
// the room would only be stopped, again and again, and get nothing done. And if a beat is waiting already (the room can't listen
// now), the next one can't come anyway. While the room talks to somebody on the internet: only a thousandth of a second if
// something was just there, because more may come (mantle/web/door.c, door_nap). (Any other room has nothing to wait for but its
// own timer, and your keys, which are looked at 30 times a second. So the processor sleeps ten times as long.)
u64 nap_(u64 rests)
{
    u64 t = ticks_ms * 10; u64 door_ = door_nap(); if (door_ == 1 && !rests) door_ = 2;
    if (door_) t = ticks_ms * door_;
    // (the disk chip is in the middle of something long: it goes on a thousandth of a second later)
    if (quick_flies()) t = ticks_ms;
    u64 voice = voice_nap(); if (voice && voice < t) t = voice;
    u64 now = room_ticks(); u64 least = ticks_ms / 50; u64 next = chip(C_BEATS + B_NEXT);
    if (beat_waits()) next = 0;
    u64 other = apic_next();
    if (other && (!next || !is_over(other, next))) next = other;
    if (clock_due && (!next || !is_over(clock_due, next))) next = clock_due;
    if (next) {
        if (is_over(now + least, next)) t = least; else if (next - now < t) t = next - now;
    }
    return (t >> timer_step) + 1;
}
// go_in: into the room, until it stops. Each way in goes through here (fresh_read: mantle/keeping/fresh.c). 0 = it ran.
u64 go_in() { fresh_read(); return order(DO_GO, boxes, ran, kinds_big); }
// rest_inside: the room rests. Let the processor rest too, inside the room: it wakes when the timer runs out, or when the PC
// itself is interrupted. 0 = it can't be done now.
u64 rest_ticks;                                            // how long it rested, for mantle/trials/measure.c
u64 rest_inside()
{
    if (!can_rest || noted(0x4818) >> 5 & 3 || noted(NOT_NOW) & 3 || noted(PUT_IN) >> 31 & 1) return 0;
    note_(0x4826, 1); note_(TIMER_, nap_(1)); u64 t = ticks();
    u64 r = go_in(); note_(0x4826, 0);
    if (r) return 0;
    rest_ticks = rest_ticks + ticks() - t;
    ran = 1; stops_for[69] = stops_for[69] + 1;
    // (a part of the PC can break while the room rests, too: as in answer_room)
    u64 why = noted(WHY);
    if (why == 0x80000029 || (!why && (noted(0x4404) & 0x7ff) == 0x312)) { ended_why = why; broken(); }
    return 1;
}

u64 with_screen;                                           // 1 = the room has a screen and keys now
u64 room_key;                                              // the key of Mantle's own that ended it: Esc, F5, F7, F9 or F10
void screen_draw(u64 all);                                 // further down: mantle/view/screen.c
u64 screen_keys();                                         // the same: 1 = it was a key for Mantle

// rounds_go: THE ROUNDS: into the room, out of it, answer, and in again, until something ends it. "from": when it began, for
// "most".
void rounds_go(u64 most, u64 from)
{
    u64 looked_ = ticks(); u64 draw_next = looked_ + ticks_ms * 33;
    while (!ended) {
        if (tell_room()) {
            if (has_timer) note_(TIMER_, nap_(0));
            lie_goes(); u64 no = go_in(); lie_comes();
            if (no) { ended = E_REFUSED; ended_why = noted(WHY_FAILED); break; }
            ran = 1; rounds++; u64 on = answer_room();
            if (!on || ended == E_AGAIN || ended == E_CRASHED) break;
        } else if (!rest_inside()) lets_wait(1);
        u64 t = ticks(); speaker_look(t); if (most && t - from > most * ticks_ms) { ended = E_HUNG; break; }
        if (with_screen) {
            // 30 times a second: keys in, picture out. And when the room only waits for a key, the processor may rest a little
            // (a big picture can take long to look through. The room then gets at least as much time as that took, or it would
            // stand nearly still)
            if (t >= draw_next) {
                if (screen_keys()) {
                    if (!ended) ended = E_YOU;
                } else screen_draw(0);
                u64 now = ticks(); u64 took = now - t;
                if (took * 2 < ticks_ms * 33) took = ticks_ms * 33 - took;
                draw_next = now + took;
            }
            if (resting_) { resting_ = 0; lets_wait(1); }
        }
        else if (t - looked_ > ticks_ms * 20) { looked_ = t; if (key_looks() == ESC) ended = E_YOU; }
    }
}
// (further down: mantle/walls/second.c)
u64 second_start(); void second_stop(); void second_hangs(); void second_says();
void second_goes(u64 job, u64 most, u64 from);
// room_run: let it run, at most so many thousandths of a second (0 = no end). Esc stops it.
// (hatch_test: only for tests: the rounds ask through the hatch, but without a small room: mantle/walls/hatch.c)
void room_run(u64 most)
{
    put64(boxes + 144, !fresh_off); ended = E_NONE; ended_why = 0; rounds = 0; u64 from = ticks(); u64 looked = from; big_clean();
    tune_opens();
    order(DO_BIG_OUT, my_big, kinds_big, 0);
    while (1) {
        // (with the second wall: the same rounds, in the small room)
        if (second_at) second_goes(1, most, from); else { small_side = hatch_test; rounds_go(most, from); small_side = 0; }
        // (the room wants to restart, or fell over its own mistakes: a real PC restarts then)
        if (ended != E_AGAIN && ended != E_CRASHED) break;
        second_hangs(); if (ended == E_WALL || !bios_again()) break;
        ended = E_NONE; second_fresh = 1;
        // (a room that restarts again and again within thousandths of a second: the rounds never get as far as your keys, or the
        // time. So both are looked at here too)
        u64 t = ticks(); if (most && t - from > most * ticks_ms) { ended = E_HUNG; break; }
        if (with_screen && t - looked > ticks_ms * 33) { looked = t; if (screen_keys()) { ended = E_YOU; break; } }
    }
    // (E_HUNG: only the time was over, and mostly it goes on at once)
    order(DO_BIG_IN, my_big, kinds_big, 0); if (ended != E_HUNG) { speaker_stops(); tune_stops(); }
}

// watch_golem: the boxes that watch a place in memory (mantle/chips/orders.c): the room's away, and Golem's back in.
u64 watch_in;
void watch_golem()
{
    if (!watch_in) return;
    order(DO_GET_DEBUG, my_big + 2048, 0, 0);
    for (u64 i = 0; i < 5; i++) own_put(OWN_WATCH + i, get64(my_big + 2048 + i * 8));
    order(DO_PUT_DEBUG, my_big + 2560, 0, 0); watch_in = 0;
}
// chips_go_on: before the room runs (again): its time, and its own numbers, in.   chips_stop: before it stands still: back out.
void chips_go_on()
{
    for (u64 i = 0; i < 5; i++) put64(my_big + 2048 + i * 8, own(OWN_WATCH + i));
    put64(my_big + 2048 + 32, own(OWN_WATCH + 4) & 0xffffffff);
    order(DO_GET_DEBUG, my_big + 2560, 0, 0); order(DO_PUT_DEBUG, my_big + 2048, 0, 0);
    watch_in = 1; fresh_edge();
    holds_was = 0; big_rule(); waits_for_it = 0; time_goes_on(); note_(0x2010, chip(C_SHIFT));
    fast_room();
    if (noted(R_LONG) >> 10 & 1) note_(ENTER_, noted(ENTER_) | 512);
    note_(PUT_IN, chip(C_PUT)); note_(0x4018, chip(C_PUT + 8)); note_(0x401a, chip(C_PUT + 16));
    for (u64 i = 0; i < 4; i++) note_(0x280a + i * 2, chip(C_TREES + i * 8));
}
// chips_stop: the room waits: remember what the processor holds of it, and stop its time.
void chips_stop()
{
    fresh_edge(); watch_golem(); time_stops(); fast_golem(); chip_put(C_PUT, noted(PUT_IN));
    chip_put(C_PUT + 8, noted(0x4018)); chip_put(C_PUT + 16, noted(0x401a));
    for (u64 i = 0; i < 4; i++) chip_put(C_TREES + i * 8, noted(0x280a + i * 2));
}

u64 room_lives;                                            // 1 = a room began, and hasn't ended (for Eye: mantle/keeping/heard.c)
// room_make: a new room: so much memory, and a small program at place 1000 (hex).   room_end: throw it away.
u64 room_make(u64 size, u8 *program_, u64 n)
{
    spoiled = 0; refused = 0; refused_at = 0; ports_refused = 0; said_size = 0; cr4_was = 0;
    engine_on = 0; with_screen = 0; pages_taken = 0;
    if (!note_new() || !extra_take() || !may_put() || !memory_take(size) || !wall_start() || !engine_start()
        || !second_start()) return 0;
    copy((u8 *)room_at + PAGE, program_, n);
    put16(boxes + 1024, 0x37f); put32(boxes + 1024 + 24, 0x1f80);      // the big boxes, as they are in a PC just switched on
    numbers_start(); write_golem(); write_room(PAGE); write_switches(); chips_go_on(); plugs_start();
    room_lives = 1; heard_room((u8 *)"began"); return 1;
}
// room_wake: a room that stands still (its note is there) can go on.   room_pause: it stands still: write down how it is, and
// switch the engine off.
u64 room_wake()
{
    cr4_was = 0; engine_on = 0; pages_taken = 0;
    if (spoiled || !wall_start() || !engine_start() || !second_start()) return 0;
    write_golem(); write_room(PAGE); write_switches(); note_to_book(); chips_go_on(); plugs_wake();
    put64(room_note + NOTE_KEPT, 0); room_lives = 1; heard_room((u8 *)"went on with"); return 1;
}
// room_pause: the room waits. Everything of it stays in memory, and Golem goes on.
void room_pause()
{
    speaker_stops(); tune_stops(); picture_close();
    if (engine_on) {
        second_hangs(); book_to_note(); chips_stop(); heard_room((u8 *)"stopped");
    }
    second_stop(); engine_stop(); wall_stop(); door_stops();
    if (room_note) shared_back();
}
void disk_goes_back();                                     // further down: mantle/drives/back.c
void room_end()
{
    speaker_stops(); tune_stops(); picture_close();
    if (engine_on) {
        second_hangs(); fresh_edge(); watch_golem(); fast_golem();
    }
    if (room_lives) heard_room((u8 *)"ended");
    room_lives = 0; second_stop(); engine_stop(); wall_stop(); door_stops(); may_farewell(); disk_goes_back(); memory_wipe();
    note_wipe();
}

// how_it_ended: why a room ended, in words.
void how_it_ended()
{
    show((u8 *)"        (it ended: ");
    if (ended == E_RESTS) show((u8 *)"finished, and rests");
    if (ended == E_HUNG) show((u8 *)"thrown out, its time was over");
    if (ended == E_CRASHED) show((u8 *)"it crashed");
    if (ended == E_YOU) show((u8 *)"you pressed Esc");
    if (ended == E_REFUSED) show((u8 *)"the processor refused it");
    if (ended == E_UNKNOWN) show((u8 *)"it wanted something Mantle doesn't know yet");
    if (ended == E_AGAIN) show((u8 *)"it wanted to restart");
    if (ended == E_WALL) show((u8 *)"Mantle was stopped at the second wall");
    if (ended == E_BROKEN) show((u8 *)"THE PROCESSOR SAYS THAT A PART OF THIS PC IS BROKEN. It isn't the room's fault");
    show((u8 *)"; reason "); show_number(ended_why & 0xffff); show((u8 *)", stopped and answered ");
    show_number(rounds); show_line((u8 *)" times)");
    if (ended == E_WALL) { show((u8 *)"        "); second_says(); }
    if (ended == E_BROKEN && broken_row < 99) {
        show((u8 *)"        (which part: row "); show_number(broken_row);
        show((u8 *)" of its notes says "); show_hex(broken_says, 16); show((u8 *)")\n");
    }
    if (calls_nmi) {
        show((u8 *)"        (the PC itself called, so that nobody can cover it (NMI): ");
        show_number(calls_nmi); show((u8 *)" times. The room didn't hear of it)\n"); calls_nmi = 0;
    }
    show((u8 *)"        (reasons: ");
    for (u64 i = 0; i < 70; i++) if (stops_for[i]) {
        show_number(i); show((u8 *)" x "); show_number(stops_for[i]); show((u8 *)"  ");
        stops_for[i] = 0;
    }
    show_line((u8 *)")");
}
