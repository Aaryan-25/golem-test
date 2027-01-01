// drivers/power/clock.c: a finer clock, so the processor can rest between two pictures
//
// THE TROUBLE: a processor at rest is only woken by a clock. The firmware's clock ticks 18 times a second, but Lantern shows 30
// pictures a second. So Lantern couldn't rest between them: it would sleep through the next one.
//
// HOW: the firmware has an official order for its own clock ("tick so often from now on"), and does the rest itself. It tells
// everybody how much time went by, so timers and the PC's alarm clock stay right.
// With 500 ticks a second Lantern can sleep between its pictures (lantern/start/clock.c, picture_key). It lasts until the PC
// restarts.
//
// NOT TRIED YET. So it only begins when you type "clock on". Then it's kept, and set at every start. A note (golem\clock-trying)
// makes sure that a freeze isn't repeated.
//   clock    how it is        clock on, clock off

enum { CLOCK_FINE = 20000 };                               // counted in ten-millionths of a second: 2 thousandths
u64 clock_usual, clock_on;
// clock_kept: the note that says: you want the finer clock at every start.
u8 *clock_kept() { return (u8 *)"golem\\clock-fine"; }
// clock_note: the file that says "trying".
u8 *clock_note() { return (u8 *)"golem\\clock-trying"; }
// clock_set: ask the firmware for this time between two ticks.
u64 clock_set(u64 each) { u64 c = ticker(); return c && !ask(c, 8, c, each, 0, 0, 0, 0); }
// clock_begin: set it, and look whether time really goes on: in 50 thousandths of a second a timer of 20 has to ring.
u64 clock_begin()
{
    if (clock_on || exists(clock_note()) || !write_file(clock_note(), (u8 *)"trying\n", 7)) return clock_on;
    clock_usual = ticker_each();
    if (clock_usual > CLOCK_FINE && clock_set(CLOCK_FINE)) {
        alarm_set(20); pause(50); clock_on = alarm_rang() && ticker_each() <= CLOCK_FINE * 2;
        if (!clock_on) clock_set(clock_usual);
    }
    delete(clock_note()); return clock_on;
}
// clock_start: at every start: switch the finer clock on, if you kept it.
void clock_start() { if (exists(clock_kept())) clock_begin(); }      // at every start
// clock_coarse: in a long sleep few ticks are better.   clock_again: and back.
void clock_coarse() { if (clock_on) clock_set(clock_usual); }
// clock_again: set it again: some programs put it back.
void clock_again() { if (clock_on) clock_set(CLOCK_FINE); }
// clock_command: clock, clock on, clock off.
void clock_command(u8 *w)
{
    if (same(w, (u8 *)"on")) {
        delete(clock_note());
        if (clock_begin()) write_file(clock_kept(), (u8 *)"on\n", 3);
        else show_line((u8 *)"clock: the firmware doesn't do it, so it stays as it was.");
    }
    if (same(w, (u8 *)"off")) { delete(clock_kept()); if (clock_on) clock_set(clock_usual); clock_on = 0; }
    u64 each = ticker_each(); if (!each) { show_line((u8 *)"clock: this firmware doesn't show its clock."); return; }
    show((u8 *)"The firmware's clock ticks "); show_number(10000000 / each); show((u8 *)" times a second. ");
    if (clock_on) show_line((u8 *)"Lantern rests between its pictures. (It notices at its next start.)");
    else show_line((u8 *)"Too slow to rest between pictures. To try the finer one: clock on");
}
