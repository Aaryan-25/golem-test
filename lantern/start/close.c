// lantern/start/close.c: closing for a moment, and drawing while Golem works
// (It belongs to lantern/start/words.c, which says what all of it is about.)

// word_mark: a fingerprint of what the word you're on does.
u64 word_mark() { if (!menu_row(menu_now, on)) return 0; return fingerprint(row_does, length(row_does)); }
// word_again: Lantern was closed for a moment, and is back. The menu ROOMS may have more or fewer words now (a room waits, or
// was thrown away), so find the word you were on by what it does. It's gone: the one in its place, or the last one.
void word_again()
{
    u64 mark = get64(room + ROOM_DOES); u64 n = menu_count(menu_now); if (!n) return;
    if (on >= n) on = n - 1;
    if (!mark || word_mark() == mark) return;
    u64 was = on; for (on = 0; on < n; on++) if (word_mark() == mark) return;
    on = was;
}

u64 busy_timer;                                            // see "WHILE GOLEM WORKS" further down
// lantern_says: write on the desk what we want from Golem, keep the sand, and tidy up.
u64 lantern_says(u64 wants)
{
    look_keep(); pointer_end();
    put64((u64)desk + DESK_WANTS, wants); put64((u64)desk + DESK_TYPED, typed);
    put64(room + ROOM_MENU, menu_now); put64(room + ROOM_ON, on); put64(room + ROOM_STILL, still);
    put64(room + ROOM_KEYS, keys_seen); put64(room + ROOM_DOES, word_mark() * !panel);
    put64(room + ROOM_PANEL, panel); put64(room + ROOM_LINE, line_on); put64(room + ROOM_TAB, set_tab);
    put64(room + ROOM_IDLE, asleep); put64(room + ROOM_EYE, eye_on);
    put64((u64)desk + DESK_FACE, face_now());
    put64(room + ROOM_FROM, from_panel); put64(room + ROOM_FROM + 8, from_menu);
    put64(room + ROOM_FROM + 16, from_on); put64(room + ROOM_FROM + 24, from_line);
    put64(room + ROOM_TOP, read_top); sand_keep();
    if (turn_left) set_face(face_now());
    color(NORMAL);
    cursor(0, 0);                                          // (from the top: where a text ended, a piece of the cursor stayed)
    ask(screen, 64, screen, 1, 0, 0, 0, 0);                // the text cursor may blink again
    edges_clear(wants == WANTS_NEEDLE);
    give(cells); give(shown); give(wall); give(solid); give(darkness); give((u8 *)word_cell);
    if (dial_sheet) give(dial_sheet);
    if (sheet) give(sheet);
    koi_end();
    pig_end(); give(blue_all);
    give((u8 *)new_x); give((u8 *)new_y); give(new_word); give(new_deep); give(pool); give(tips);
    give((u8 *)spider_x); give((u8 *)spider_y); give(grid); give((u8 *)row_left);
    give((u8 *)row_right); give(menu_text); give(peek); give((u8 *)to_pixels);
    give((u8 *)watch); give(saved_all);
    if (busy_timer) ask(boot, 112, busy_timer, 0, 0, 0, 0, 0);
    if (key_timer) ask(boot, 112, key_timer, 0, 0, 0, 0, 0);
    rest_end();
    files_end();                                          // (both parts of the pendrive)
    return 0;
}

// speed_note: how many pictures a second does this PC manage? Counted once, over about 4 seconds, and written to the pendrive.
u64 speed_state, speed_from, speed_at, speed_last;
// second_now: the second within this hour, from the PC's own clock.
u64 second_now() { u8 t[16]; if (ask(runtime, 24, (u64)t, 0, 0, 0, 0, 0)) return 0; return t[5] * 60 + t[6]; }
// speed_note: measure once how many pictures a second Lantern really draws, and write it down for reports.
void speed_note()
{
    if (speed_state == 2) return;
    u64 s = second_now();
    if (speed_state == 0) {
        if (speed_last && s != speed_last - 1) {
            speed_state = 1; speed_from = s; speed_at = now_;
        }
        speed_last = s + 1;
        return;
    }
    u64 gone = (s + 3600 - speed_from) % 3600; if (gone < 4) return;
    u8 t[200]; t[0] = 0; add(t, (u8 *)"Lantern draws "); add_number(t, (now_ - speed_at) / gone, 0);
    add(t, (u8 *)" pictures a second (30 is the most), with "); add_number(t, grains, 0);
    add(t, (u8 *)" grains on "); add_number(t, fine_wide, 0); add(t, (u8 *)" by ");
    add_number(t, fine_high, 0); add(t, (u8 *)" dots.\n");
    write_file((u8 *)"lantern\\speed.txt", t, length(t)); speed_state = 2;
}

// leave: to Needle, with a line for it to do or without. The hit throws the sand first.
u64 leave(u8 *what)
{
    u8 *line = desk + DESK_LINE; copy(line, what, length(what) + 1);
    // it comes back here, so everything stays as it is
    if (what[0]) { put64(room + ROOM_LEFT, 0); return lantern_says(WANTS_NEEDLE); }
    if (motion) { eye_part = 0; let_words_go(0); for (u64 i = 0; i < 12; i++) { draw(); pause(20); } }
    put64(room + ROOM_LEFT, 1); panel = 0; return lantern_says(WANTS_NEEDLE);
}

// busy: Lantern closes, Golem does this line, and the picture stays. So say at the bottom what is going on. (Not in a photo of
// Lantern itself.)
void busy(u8 *line)
{
    if (same(line, (u8 *)"photo") || same(line, (u8 *)"eye")) return;
    u8 t[80]; put_text(t, line, 60); add(t, (u8 *)" ..."); say(rows - 2, (u8 *)"", ink_plain());
    say(rows - 1, t, ink_plain());
}

// WHILE GOLEM WORKS. Lantern stays open and calls Golem, at the place where Golem begins (lantern_asks, golem/open/lantern.c).
// Meanwhile the firmware's timer comes by again and again, interrupts Golem for a moment, and calls us at our own beginning: then
// we draw one picture. So the sand goes on, and the spider too.
// Drawing never gets more than half of the time, so Golem isn't slowed down too much. (On the Dell this timer comes 18 times a
// second.)
u64 busy_now, busy_next;  // 1 = Golem is working; not before this moment. (busy_in: lantern/eye/dial.c)
u64 him_works;  // 1 = it does what you asked for, so Matsya may show it (not only a look on GitHub)
// busy_draw: the timer rang while Golem works: draw one more picture.
void busy_draw()
{
    if (!busy_now || busy_in || ticks() < busy_next || still > rest_after()) return;
    busy_in = 1; u64 t = ticks(); if (him_works) matsya_work(1, 55); draw(); busy_next = ticks() + (ticks() - t); busy_in = 0;
}
// golem_call: let Golem do something: 1 = the line on the desk, 2 = look on GitHub. The answer is Golem's: see lantern_asks.
u64 golem_call(u64 what)
{
    pointer_hide();
    if (!busy_timer) {
        if (ask(boot, 80, 0x80000200, 8, my_entry(), 0, (u64)&busy_timer, 0)) busy_timer = 0;
        else ask(boot, 88, busy_timer, 1, 300000, 0, 0, 0);
    }
    put64((u64)desk + DESK_FACE, face_now()); put64((u64)desk + DESK_LANTERN, my_entry());
    busy_next = 0; busy_now = motion != 0; him_works = what == 1;
    u64 r = call_other(get64((u64)desk + DESK_CALL), what); busy_now = 0; matsya_work(0, 0);
    put64((u64)desk + DESK_LANTERN, 0);
    last_draw = ticks(); next_picture = last_draw; still = 0; return r;
}
// golem_look: nobody typed for a while: look on GitHub. 1 = there's something to do, and Lantern has to close for it.
// (While a task presses keys, nothing is looked for: Lantern stays open, as it does when you leave it alone.)
u64 golem_look()
{
    if (play) return 0; if (!get64((u64)desk + DESK_CALL)) return 1;
    u64 was = still; u64 r = golem_call(2); still = was; wait_long = get64((u64)desk + DESK_WAIT); if (r & 4) return 1;
    news(); say_all(); if (still > rest_after()) draw();  // (the texts wiped a bit of the sand, and at rest nobody else draws)
    return 0;
}
