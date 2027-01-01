// golem/open/round.c: round and round: open a program, do what it wants; and pressing keys in a task
// (It belongs to golem/open/program.c, which says what all of it is about.)

// round_: one round: open Needle (or Lantern), do what it wants. Without Needle: ask here.
u64 with_needle, have_files;
void round_()
{
    u8 *line = desk + DESK_LINE; wishes_read();            // (Lantern may just have written new ones)
    diary_sometimes(); if (open_spider) { spider_round(line); return; }
    if (open_eye) { eye_round(line); return; }
    if (open_lantern) { lantern_round(line); return; }
    u64 wants = WANTS_NOTHING; u64 on = have_files && !exists((u8 *)"golem\\auto-off");
    if (with_needle) {
        put64((u64)desk + DESK_WAIT, idle_wait * on);       // 0 = wait for ever
        wants = open_program(NEEDLE); put64((u64)desk + DESK_DO, 0);
        if (!wants) {
            with_needle = 0;
            show_line((u8 *)"Needle can't be opened, so this is Golem's own small command line.");
            show_line((u8 *)"The commands work, except edit and build. update can bring a new Needle.");
        }
        if (get64((u64)desk + DESK_TYPED)) auto_line = 0;
        // what Needle showed, for Lantern
        if (get64((u64)desk + DESK_HAND)) {
            page_forget(); kept_page = (u8 *)get64((u64)desk + DESK_PAGE);
            kept_size = get64((u64)desk + DESK_PAGE_SIZE); kept_new = 1;
            put64((u64)desk + DESK_HAND, 0);
        }
        if (get64((u64)desk + DESK_BACK) == 2) { open_lantern = 1; clear(); }
        put64((u64)desk + DESK_BACK, 0);
    }
    if (!with_needle) {
        prompt(); typed = 0; if (read_line(line, 256, idle_wait * on)) wants = WANTS_RUN; else wants = WANTS_LOOK;
        if (typed) auto_line = 0;
    }
    if (wants == WANTS_RUN) {
        looks = 0; idle_wait = idle_first;
        if (have_files || same(line, (u8 *)"restart") || same(line, (u8 *)"off") || same(line, (u8 *)"help")) run(line);
        else if (line[0]) show_line((u8 *)"no pendrive");
        line[0] = 0;
    }
    // so many minutes without a key (lantern_after): back to Lantern
    if (wants == WANTS_LOOK && !play) {
        looks++; idle_wait = idle_again;
        if (looks > 30 && net_there) idle_wait = idle_long;      // (offline: it goes on trying to join)
        if (with_needle) tell_about(NEEDLE);
        auto_now();
        // (how many looks that is depends on how often it looks; and only once, so you can stay when you come back to it)
        u64 due = lantern_after * 60000;
        if (looked_for(looks) >= due && looked_for(looks - 1) < due && with_needle && !line[0]
            && !exists((u8 *)"golem\\stay")) open_lantern = 1;
    }
    if (wants == WANTS_NEW) { is_new[NEEDLE] = 1; is_new[LANTERN] = 1; is_new[EYE] = 1; is_new[SPIDER] = 1; is_new[MANTLE] = 1; }
    if (is_new[NEEDLE]) with_needle = 1;
}

// screen_back: put a copy of the screen (screen_copy) back, dot for dot. dots 0: make all of it black, the edges too, where the
// firmware's own "clear" doesn't reach.
void screen_back(u8 *dots, u64 w, u64 h)
{
    u64 p = 0; if (ask(boot, 320, (u64)name_screen, 0, (u64)&p, 0, 0, 0)) return;
    u64 about = get64(get64(p + 24) + 8); u64 black = 0; firmware_function go = (firmware_function)get64(p + 16);
    if (dots) { if (w == get32(about + 4) && h == get32(about + 8)) go(p, (u64)dots, 2, 0, 0, 0, 0, w, h, 0); }
    else go(p, (u64)&black, 0, 0, 0, 0, 0, get32(about + 4), get32(about + 8), 0);
}
// play_task: press the keys of this line, one after the other, then send the photos (see golem/play.c). What Golem was doing is
// put aside, and taken up again afterwards.
void play_task(u8 *script)
{
    if (!record || play || !desk) { show_line((u8 *)"play: only from inside a task"); return; }
    u8 *kept = take(DESK_SIZE); u64 timer = 0;
    if (!kept || ask(boot, 80, 0x80000000, 0, 0, 0, (u64)&timer, 0)) {
        give(kept); show_line((u8 *)"play: not enough memory");
        return;
    }
    copy(kept, desk, DESK_SIZE); u64 was = open_lantern; u64 was_eye = open_eye;
    u64 was_spider = open_spider; u8 *was_note = auto_note; u8 *was_page = page_text;
    u64 was_length = page_length; u64 was_on = page_on; u8 *was_kept = kept_page;
    u64 was_size = kept_size; u64 was_token = kept_token; u64 note = (u64)desk + DESK_PLAY;
    // (Lantern's last picture stays on the screen while a task works. The keys will draw over it, so keep a copy)
    u8 *under = 0; if (was_page) under = screen_copy();
    u64 under_wide = copy_wide; u64 under_high = copy_high;
    fill((u8 *)note, 0, 200);
    put64(note + PLAY_TEXT, (u64)script); put64(note + PLAY_TIMER, timer);
    put64(note + PLAY_STATE, 1); play = note; play_wait(500); page_text = 0; page_on = 0;
    kept_page = 0; kept_token = 0; token_under = 0;
    open_lantern = 0; open_eye = 0; open_spider = 0; auto_note = 0; put64((u64)desk + DESK_DO, 0);
    desk[DESK_LINE] = 0; clear(); token_shown = 0;
    for (u64 i = 0; i < 500 && !play_over(); i++) round_();
    play = 0; alarm_clock(1800); ask(boot, 112, timer, 0, 0, 0, 0, 0);
    screen_back(0, 0, 0); clear(); if (under) screen_back(under, under_wide, under_high);
    give(under); open_lantern = was;
    open_eye = was_eye; open_spider = was_spider; auto_note = was_note;
    page_forget(); kept_page = was_kept; kept_size = was_size; kept_token = was_token;
    page_text = was_page; page_length = was_length; page_on = was_on;
    if (page_text) page_tell((u8 *)"a task pressed some keys; sending the photos ...");
    u64 n = get64(note + PLAY_SHOTS); u64 w = get64(note + PLAY_WIDE);
    u64 h = get64(note + PLAY_HIGH);
    if (get64(note + PLAY_YOU)) show_line((u8 *)"play: you pressed a key, so it stopped there");
    show((u8 *)"play: done, photos: "); show_number(n); show((u8 *)"\n");
    for (u64 i = 0; i < n; i++) {
        u8 name[100]; name[0] = 0; add(name, (u8 *)"reports\\"); add_date(name);
        add(name, (u8 *)"_play-"); add_number(name, i + 1, 2); add(name, (u8 *)".png");
        if (!make_png((u8 *)get64(note + PLAY_FIRST + i * 8), w, h)) {
            show_line((u8 *)"play: not enough memory for a photo"); continue;
        }
        if (send_file(name + 8, png, png_size)) {
            show((u8 *)"play: sent "); show_line(name + 8);
        } else if (write_file(name, png, png_size)) {
            show((u8 *)"play: not sent, it's on the pendrive: "); show_line(name);
        }
        give(png);
    }
    u64 room_now = get64((u64)desk + DESK_ROOM); u64 waiting = get64((u64)desk + DESK_WAITING);
    u64 behind_ = get64((u64)desk + DESK_BEHIND); copy(desk, kept, DESK_SIZE);
    put64((u64)desk + DESK_BEHIND, behind_); put64((u64)desk + DESK_ROOM, room_now);
    put64((u64)desk + DESK_WAITING, waiting); give(kept);
}

// command_screen: from here on Golem goes round and round. It begins in Lantern. If something went wrong at the start, Lantern
// shows that on a page.
void command_screen(u64 files)
{
    alarm_clock(0); desk = take(DESK_SIZE); copy(desk, (u8 *)"NEEDLE-1", 8); history = desk + DESK_HISTORY;
    if (!files) {
        ask(screen, 64, screen, 1, 0, 0, 0, 0);            // (the cursor, that golem/start.c put out)
        color(BRIGHT); show_line((u8 *)"\nGolem 6"); color(NORMAL);
        show_line((u8 *)"The pendrive can't be opened, so there are no files.");
        show_line((u8 *)"Type help.\n");
    }
    // Coming from an older Golem? Then a program may not be there yet: get it now, not in a minute.
    if (files) for (u64 i = 1; i < PROGRAMS; i++) if (!exists(in_folder(program(i), (u8 *)"newest.efi"))) {
        show(program(i)); show_line((u8 *)" isn't here yet, so I'm getting it."); bring_update(0);
        break;
    }
    if (files) {
        old_away();                                        // (scripts that no program has any more)
        open_lantern = 1; page_title((u8 *)"start"); page_begin();
        if (exists((u8 *)"golem\\failed")) {
            show((u8 *)"The newest Golem didn't finish starting, so it's set aside until the next update. This is ");
            show_line(who_started());
        }
        home_tell(); u64 n = page_length; if (!auto_tell()) page_length = n;  // a check where everything is fine needn't be shown
        old_tell(); page_keep();
    }
    with_needle = files; have_files = files; looks = 0; idle_wait = idle_first;
    while (1) round_();
}
