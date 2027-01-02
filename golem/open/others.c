// golem/open/others.c: Eye and Spider are open
// (It belongs to golem/open/program.c, which says what all of it is about.)

// eye_asks: Eye is open, and nobody typed for a while: look on GitHub now. Eye stays open, and the firmware's timer lets it draw
// (busy_draw, eye/start.c): what Golem does here flies through its ring at the same moment. Tasks run too, if they only look and
// read (task_calm, carapace/updates/auto.c). The answer, added up: 1 = done, 4 = Eye has to close now: there's something that
// needs the whole screen, or a newer Eye is there. Then eye_round does it.
u64 eye_asks()
{
    if (pulled()) return 5;                                // (the pendrive is out: Eye has to close)
    u64 out = 1; u8 *was = auto_note; stay_free = 0; wishes_read(); diary_sometimes();
    auto_note = desk + DESK_NOTE; looks++; idle_wait = idle_again; if (looks > 30 && net_there) idle_wait = idle_long;
    page_silent = 1; tell_about(EYE); nested = NEST_CALM; nested_waits = 0; auto_now(); nested = 0; page_silent = 0;
    if (nested_waits) out = 5;
    nested_waits = 0; u64 w = idle_wait; if (w < 30000) w = 30000;
    put64((u64)desk + DESK_WAIT, w * !exists((u8 *)"golem\\auto-off"));
    if (!open_eye || open_spider || is_new[EYE]) out = out | 4;
    auto_note = was; auto_line = 0; stay_free = 1; return out;
}
// eye_round: open Eye (Where is my eye), and do what it wants, until you leave it. Then you're back where you came from.
void eye_round(u8 *line)
{
    u64 w = idle_wait; if (w < 30000) w = 30000;
    diary_sometimes(); put64((u64)desk + DESK_WAIT, w * !exists((u8 *)"golem\\auto-off"));
    put64((u64)desk + DESK_UNDER, my_entry()); line[0] = 0; u64 wants = open_program(EYE);
    if (wants == WANTS_NOTHING) {
        clear(); show_line((u8 *)"Eye can't be opened now. update can bring another one.");
        open_eye = 0;
    }
    // ("health test"; and "mantle watch sums", the page WATCH looks anew: after that one Eye comes back, and shows it)
    if (wants == WANTS_RUN) {
        clear(); u64 back_ = starts(line, (u8 *)"mantle watch"); open_eye = 0;
        if (back_) show_line((u8 *)"Looking at the room's disk ...");
        run(line); line[0] = 0; if (back_) open_eye = 1;
    }
    if (wants == WANTS_NEEDLE) {
        clear(); open_eye = 0; looks = 0; idle_wait = idle_first;
        if (line[0]) {
            open_lantern = 0; put64((u64)desk + DESK_DO, 1);
        }
    }
    if (wants == WANTS_LOOK && !play) {
        looks++; idle_wait = idle_again;
        if (looks > 30) idle_wait = idle_long;
        auto_note = desk + DESK_NOTE; tell_about(EYE); auto_now(); auto_note = 0; auto_line = 0;
    }
}

// spider_round: open Spider, until you leave it. Then you're back where you came from.
void spider_round(u8 *line)
{
    u64 w = idle_wait; if (w < 30000) w = 30000;
    put64((u64)desk + DESK_WAIT, w * !exists((u8 *)"golem\\auto-off")); line[0] = 0; u64 wants = open_program(SPIDER);
    if (wants == WANTS_NOTHING) {
        clear(); show_line((u8 *)"Spider can't be opened now. update can bring another one.");
        open_spider = 0;
    }
    if (wants == WANTS_NEEDLE) { clear(); open_spider = 0; looks = 0; idle_wait = idle_first; }
    if (wants == WANTS_LOOK && !play) {
        looks++; idle_wait = idle_again;
        if (looks > 30) idle_wait = idle_long;
        auto_note = desk + DESK_NOTE; tell_about(SPIDER); auto_now(); auto_note = 0; auto_line = 0;
    }
}
