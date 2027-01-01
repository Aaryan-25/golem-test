// golem/keeps/pulled.c: the pendrive is pulled out: save, and switch off
//
// Only for a pendrive of Golem's own (golem/keeps/home.c). Golem is in memory, and your files are on the PC, so both go on
// working without it. The PC is Golem's as long as the pendrive is in; without it, it switches off.
//
// WHO DOES WHAT:
//   1. Every second the firmware's timer asks: is the pendrive still there (pulled_look)? Two times no, and it's out.
//   2. If a room is open, Mantle finds a 1 on the desk (DESK_PULLED). It writes a 2 there ("I heard it"), saves the room, and closes.
//   3. If a room only waits, the program that is open has to close first. Then Golem opens Mantle with the word "pulled": it saves the room.
//   4. Then the PC goes off. If nobody answers for too long, the timer switches it off by itself: nothing may keep it on.
// A text that you have open is saved by the extension autosave, 10 seconds after your last key. The first wait is for that.
// Mantle's half: hurry_heard (mantle/view/screen.c), and the word "pulled" (mantle/start.c).

enum { DESK_PULLED = 5568 };
// so many seconds until it goes off: nothing to save; an open room whose Mantle doesn't answer; a room waits, and another program
// is still open; somebody is saving
enum { PULLED_CALM = 20, PULLED_DEAF = 5, PULLED_WAITS = 100, PULLED_SAVES = 600 };
u64 pulled_missed, pulled_for, pulled_busy;  // how often it wasn't there; since how many seconds; 1 = Golem is at it
// pulled: is it out?
u64 pulled() { return ears && get64(ears + EAR_PULLED); }
// pulled_look: once a second, from the timer (golem/keeps/beat.c). It touches no file: a timer may come in the middle of one.
void pulled_look()
{
    u64 it = 0; if (!root_pc) return;
    if (!pulled_for) {
        if (!ask(boot, 152, get64(me + 24), (u64)name_file_system, (u64)&it, 0, 0, 0)) { pulled_missed = 0; return; }
        pulled_missed++; if (pulled_missed < 2) return;
        put64(ears + EAR_PULLED, 1); if (desk) { put64((u64)desk + DESK_PULLED, 1); put64((u64)desk + DESK_WAIT, 1000); }
    }
    pulled_for++; u64 most = PULLED_CALM;
    if (desk && get64((u64)desk + DESK_WAITING)) most = PULLED_WAITS;
    if (open_now == MANTLE + 1) most = PULLED_DEAF;
    if (pulled_busy || (desk && get64((u64)desk + DESK_PULLED) == 2)) most = PULLED_SAVES;
    if (pulled_for > most) ask(runtime, 104, 2, 0, 0, 0, 0, 0);
}
void mantle_open(u8 *words);                               // further down: golem/open/mantle.c
void stop(u64 how);
// pulled_now: a program has just closed, and the pendrive is out: save the room that waits, write down what isn't written yet,
// off.
void pulled_now()
{
    if (!pulled() || pulled_busy) return;
    pulled_busy = 1; record = 0; play = 0; quiet = 0; page_text = 0; page_on = 0; clear();
    show_line((u8 *)"The pendrive is out. Saving, and then switching off ...");
    if (get64((u64)desk + DESK_WAITING)) mantle_open((u8 *)"pulled");
    stop(2);
}
