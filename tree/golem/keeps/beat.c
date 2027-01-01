// golem/keeps/beat.c: the part of Eye that never closes: once a second, whatever program is open
//
// Golem stays in memory while Needle, Lantern, Mantle or Eye is open. The firmware's timer calls it here every second. So what is
// too old is wiped in time (golem/ears.c), also when nobody has Eye open. It takes a few millionths of a second.
// It also notices when a pendrive of Golem's own is pulled out (golem/keeps/pulled.c).
// A timer may not touch the pendrive. What stands in the files goes later, when Golem itself has a moment (golem/keeps/diary.c).

enum { BEAT_EACH = 10000000 };                             // a second, in the firmware's units
u64 beat_timer;
// beat_begin: set the timer, once. Without it the old goes only when a program closes.
void beat_begin()
{
    if (beat_timer || !ears) return;
    if (ask(boot, 80, 0x80000200, 8, my_entry(), 0, (u64)&beat_timer, 0)) { beat_timer = 0; return; }
    ask(boot, 88, beat_timer, 1, BEAT_EACH, 0, 0, 0);
}
void pulled_look();                                        // further down: golem/keeps/pulled.c
// beat: the timer rang.
void beat() { ears_tidy(); pulled_look(); }
