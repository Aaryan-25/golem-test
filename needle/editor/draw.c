// needle/editor/draw.c: the notepad: how it looks, and waiting for a key
// (It belongs to needle/editor/lines.c, which says what all of it is about.)

// draw_row: one row of the text on line y of the screen: the letters from p up to r. "start" and e are the start and end of its
// line, number is the line's number (0 = it's not the first row of its line). p = NO_LINE: an empty row.
u8 row[600]; u8 row_look[600]; u64 look_there;             // look_there: did an extension say how this line looks?
void draw_row(u64 y, u64 p, u64 r, u64 start, u64 e, u64 number)
{
    u64 wide_ = columns - 1 - left_wide - right_wide; if (wide_ > 590) wide_ = 590;
    fill(row, ' ', wide_); fill(row_look, 0, wide_);
    if (p != NO_LINE) {
        if (margin_all) { margin_of(number, 0); copy(row + pad, margin_now, margin_all); }
        u64 x = pad + margin_all;
        while (x < wide_ && p <= r) {
            // the end of a line can be marked too
            if (p == e && p <= text_length) { if (!live_peeks && is_marked(p)) row_look[x] = TURNED_ROUND; break; }
            if (p == r) break;
            u64 c = text[p]; if (c >= 32 && c < 127) row[x] = (u8)c;
            if (look_there && p - start < 1000) row_look[x] = note[NOTE_LOOK + p - start];
            if (!live_peeks && is_marked(p)) row_look[x] = TURNED_ROUND;
            p++; x++;
        }
    }
    cursor(left_wide, y); u64 x = 0;
    while (x < wide_) {
        u64 n = 1; while (x + n < wide_ && row_look[x + n] == row_look[x]) n++; draw_piece(row + x, n, row_look[x]); x = x + n;
    }
}
// panel_owner and draw_panel: the panels beside the text.
// Several extensions may have a panel on the same side (beside and live): the first one that wants to be there now gets the
// place.
u64 owner_left, owner_right;
u64 panel_owner(u64 when) { if (when == WHEN_LEFT) return owner_left; return owner_right; }
// panel_wide: does an extension want a strip of the screen beside the text, and how wide? At most half of the screen.
u64 panel_wide(u64 when)
{
    u64 who = 0; u64 n = 0;
    for (u64 i = 1; i < ext_count && !who && !live_plain; i++) if (live_go[i] && ext_instead[i] >> when & 1) {
        live_call(i, when, 0, 0); n = get64((u64)note + NOTE_WIDE); if (n > columns / 2) n = columns / 2;
        if (n >= 4) who = i;                               // (its edge alone takes two letters)
    }
    if (when == WHEN_LEFT) owner_left = who; else owner_right = who;
    if (!who) return 0; return n;
}
// draw_panel: draw that strip: the extension is asked for each row.
void draw_panel(u64 when, u64 from, u64 wide_)
{
    u64 i = panel_owner(when); if (!i || !wide_) return;
    for (u64 y = 0; y < text_lines; y++) {
        live_call(i, when, y + 1, 0); u8 b[320]; put_short(b, note + NOTE_ROW, wide_ - 2);
        u64 how = get64((u64)note + NOTE_ROW_LOOK); u64 n = length(b); while (n < wide_ - 2) { b[n] = ' '; n++; }
        b[n] = 0; if (when == WHEN_LEFT) cursor(from, y); else { cursor(from, y); show((u8 *)"| "); }
        draw_piece(b, n, how); if (when == WHEN_LEFT) show((u8 *)" |");
    }
}

// type_in: Needle's own changes: take "remove" letters away at the cursor, put one letter in "times" times. Then tell the
// extensions.
void type_in(u64 remove, u64 letter, u64 times)
{
    u8 old[8]; if (remove) old[0] = text[at];
    if (remove) { copy(text + at, text + at + 1, text_length - at - 1); text_length--; }
    if (times) {
        copy(text + at + times, text + at, text_length - at); fill(text + at, letter, times); text_length = text_length + times;
    }
    u64 was_at = at; at = at + times; live_change(0, was_at, old, remove, times, 0);
}

// read_text: put a file into the open text. Files from Windows end their lines with two signs; one is enough.
u64 read_text(u8 *name)
{
    u8 *old = read_file(name); u64 n = 0; if (old) n = file_size;
    if (!old && exists(name)) { show_line((u8 *)"edit: this can't be read, so it isn't opened"); return 0; }
    text_room = n + 1048576; text = take(text_room);
    if (!text) { show_line((u8 *)"edit: not enough memory"); give(old); return 0; }
    text_length = 0; for (u64 i = 0; i < n; i++) if (old[i] != 13) { text[text_length] = old[i]; text_length++; }
    give(old); return 1;
}

// draw_bottom: the bottom line: the name, the line number, what the extensions add, the keys, and what one of them just told.
void draw_bottom(u64 number)
{
    u8 b[900]; b[0] = 0; u8 w[40];
    if (live_plain) {
        if (live_said[0]) draw_bar(rows - 1, live_said, NORMAL); else draw_bar(rows - 1, b, NORMAL); live_said[0] = 0; return;
    }
    if (same(needle_set((u8 *)"bar"), (u8 *)"on")) {
        add(b, (u8 *)" "); put_short(b + 1, live_file, 100); if (live_changed) add(b, (u8 *)" (changed)");
        add(b, (u8 *)"  line "); add_number(b, number, 0);
        for (u64 i = 1; i < ext_count; i++) if (live_go[i] && (ext_after[i] | ext_before[i]) >> WHEN_BAR & 1) {
            live_call(i, WHEN_BAR, 0, 0); if (length(b) < 400) { add(b, (u8 *)"  "); add(b, note + NOTE_BAR); }
        }
        add(b, (u8 *)"   "); key_text(w, key_of(0, 1)); add(b, w); add(b, (u8 *)": menu  Esc: leave");
    }
    if (live_said[0]) {  // what one of them told always fits: if the line is too long, the rest of it is cut
        u64 most = columns - 1; if (most > 290) most = 290;
        u64 n = length(live_said) + 3; if (n < most && length(b) + n > most) b[most - n] = 0;
        add(b, (u8 *)"   "); add(b, live_said); live_said[0] = 0;
    }
    draw_bar(rows - 1, b, NORMAL);
}

// leave_text: may we go? First the extensions are asked (save does it). If the text is still not saved then, and nobody saw to
// it, Needle asks.
u64 leave_text()
{
    if (!live_changed) return 1;
    live_leaves = 0; u64 r = live_before(WHEN_LEAVE, 0); live_all = 1; if (!live_changed || live_leaves) return 1;
    if (r) return 0;
    draw_bar(rows - 1, (u8 *)" This text isn't saved.  n: leave, and lose what you changed   any other key: stay ", BRIGHT);
    return lower(key()) == 'n';
}

// draw_text: put the text on the screen:
//   1. how much room is there beside the panels and the margin?
//   2. is the cursor still on the screen? If not, move the screen ("top")
//   3. draw: only the line you are on, or where marks changed, or everything if more changed ("live_all")
//   4. the bar at the bottom
u64 shift;                                                 // without wrapping: how far long lines are moved left
u64 cursor_x;                                              // how far the cursor is into its line
// how many rows the cursor's line had last time, and which line that was
u64 drawn_rows, drawn_line;
void draw_text()
{
    u64 lines = text_lines; if (top > text_length) top = text_length;
    // the cursor is never in a hidden line
    top = line_start(top); u64 start = line_start(at); if (hidden(start)) { live_hides = 0; live_all = 1; }
    if (hidden(top)) { top = line_before(top); if (top == NO_LINE) top = 0; }
    u64 number = 1; for (u64 i = 0; i < start; i++) if (text[i] == '\n') number++;
    if (live_all) {
        left_wide = panel_wide(WHEN_LEFT); right_wide = panel_wide(WHEN_RIGHT);
        if (live_plain) margin_all = 0; else margin_of(number + lines, 1);
        // The text always keeps room for so many letters. On a narrow screen the right panel goes first, then the left one, then
        // the margin.
        u64 most = columns - 1 - TEXT_LEAST;
        if (left_wide + right_wide + margin_all > most) right_wide = 0;
        if (left_wide + margin_all > most) left_wide = 0;
        if (margin_all > most) margin_all = 0;
    }
    u64 all = columns - 1 - left_wide - right_wide - margin_all; row_room = all; pad = 0;
    u64 thin = live_narrow; if (thin && thin < TEXT_LEAST) thin = TEXT_LEAST;
    if (thin && thin < all) { row_room = thin; pad = (all - row_room) / 2; }
    u64 its = rows_of(start); if (drawn_line == start && drawn_rows != its) live_all = 1;
    drawn_line = start; drawn_rows = its;
    if (start < top) { top = start; live_all = 1; }
    // On which row of the screen is the cursor?
    u64 y = 0; u64 p = top; while (p < start && p != NO_LINE) { y = y + rows_of(p); p = next_line(p); }
    u64 e = line_end(start); u64 r = start; while (row_end(r, e) < e && row_end(r, e) <= at) { r = row_end(r, e); y++; }
    while (y >= lines && top != start) { y = y - rows_of(top); top = next_line(top); live_all = 1; }
    if (y >= lines) y = lines - 1;
    u64 x = at - r; u64 now = 0; if (!live_wrap && x > row_room - 9) now = x - (row_room - 9);
    if (now != shift) { shift = now; live_all = 1; }
    u64 looks_ = 0; for (u64 i = 1; i < ext_count; i++) if (live_go[i] && ext_after[i] >> WHEN_LOOK & 1) looks_ = i;
    u64 at_line = 1; for (u64 i = 0; i < top; i++) if (text[i] == '\n') at_line++;
    // (which rows are drawn now: for who wants to know, WHEN_DRAWN)
    p = top; u64 row_y = 0; u64 new_from = lines; u64 new_to = 0;
    while (row_y < lines) {
        if (p == NO_LINE) { if (!live_all) break; draw_row(row_y, NO_LINE, 0, 0, 0, 0); row_y++; continue; }
        e = line_end(p); u64 draw_it = live_all || p == start || (p < dirty_to && e >= dirty_from);
        if (draw_it && looks_) { fill(note + NOTE_LOOK, 0, 1000); live_call(looks_, WHEN_LOOK, p, 0); look_there = 1; }
        else look_there = 0;
        u64 a = p; u64 n = at_line; if (draw_it && row_y < new_from) new_from = row_y;
        while (row_y < lines) {
            u64 z = row_end(a, e); u64 from = a; if (!live_wrap) { from = a + shift; if (from > e) from = e; }
            if (draw_it) draw_row(row_y, from, z, p, e, n);
            row_y++; if (draw_it) new_to = row_y; n = 0; if (z >= e) break;
            a = z;
        }
        u64 q = next_line(p); if (q != NO_LINE) for (u64 i = p; i < q; i++) if (text[i] == '\n') at_line++;
        p = q;
    }
    if (live_all) {
        draw_panel(WHEN_LEFT, 0, left_wide); draw_panel(WHEN_RIGHT, columns - 1 - right_wide, right_wide);
        draw_bar(rows - 2, (u8 *)"", NORMAL);              // the line where questions are asked is empty again
    }
    u64 all_new = live_all; live_all = 0; dirty_from = 0; dirty_to = 0; draw_bottom(number);
    if (all_new) {
        new_from = 0; new_to = lines;
    }
    // Somebody puts something over the letters (crt)? The blinking cursor goes away meanwhile, or it would leave a hole.
    u64 wide_what = 65536; if (new_to > new_from) wide_what = wide_what + new_from + new_to * 256;
    for (u64 i = 1; i < ext_count; i++) if (live_go[i] && ext_after[i] >> WHEN_DRAWN & 1) {
        ask(screen, 64, screen, 0, 0, 0, 0, 0); live_call(i, WHEN_DRAWN, wide_what, 0);
        ask(screen, 64, screen, 1, 0, 0, 0, 0);
    }
    cursor(left_wide + pad + margin_all + x - shift, y);
    cursor_x = at - start;
}

// text_wait: as pointer_wait (drivers/pointer/moves.c), but one of the extensions may draw the pointer, and more with it (the big
// spider). As long as it does, it's told all the time where the pointer is; and before we go back it's told "away", so that it is
// gone before anything else is drawn.
u64 pointer_owner, pointer_busy;
// pointer_tell: tell the extension that draws the pointer where it is, or that it's away.
void pointer_tell(u64 what)
{
    note_write(); put64((u64)note + NOTE_WHEN, WHEN_POINTER); put64((u64)note + NOTE_WHAT, what);
    put64((u64)note + NOTE_SETTINGS, (u64)live_settings[pointer_owner]);
    put64((u64)note + NOTE_PLAY, play);
    put64((u64)note + NOTE_SKIP, 0); note[NOTE_TELL] = 0; live_call_raw(pointer_owner);
    pointer_busy = get64((u64)note + NOTE_SKIP);
    if (note[NOTE_TELL]) put_short(live_said, note + NOTE_TELL, 200);
}
// text_wait: wait for a key, or for time to pass. If an extension looks after the pointer (bigspider), it's called again and
// again meanwhile.
u64 text_wait(u64 most)
{
    pointer_owner = 0; for (u64 i = 1; i < ext_count; i++) if (live_go[i] && ext_after[i] >> WHEN_POINTER & 1) pointer_owner = i;
    if (!pointer_owner || play || !pointer_begin()) return pointer_wait(most);
    u64 k = 0; u64 time = 0; u64 told = 0; pointer_busy = 0; p_own = 1; pointer_hide();
    while (!k) {
        u64 moves = pointer_here() || pointer_busy; if (!moves && most && time >= most) break;
        u64 step = 60; if (moves) { step = 8; k = key_now(); if (!k) pause(4); } else k = key_within(60);
        if (k) { p_still = p_goes; break; }                // you type: it goes
        k = pointer_look(step); if (k == P_MOVE) k = 0; time = time + step; if (k) break;
        if (pointer_here() || pointer_busy) {
            pointer_tell(pointer_x | pointer_y << 16 | pointer_here() << 32); told = 1;
            // (it is switched off, or can't: then it's the small one)
            if (!pointer_busy && pointer_here()) { p_own = 0; pointer_show(); p_own = 1; }
        }
    }
    if (told) pointer_tell(0); p_own = 0; pointer_hide(); return k;
}

// next_key: wait for a key (or take one that an extension wants to be pressed). Meanwhile, every second, those that want to know
// are told how long it has been quiet.
u64 next_key()
{
    if (live_key_at < live_key_count) { live_key_at++; return live_keys[live_key_at - 1]; }
    u64 wants = 0;
    for (u64 i = 1; i < ext_count; i++) if (live_go[i] && (ext_after[i] | ext_before[i]) >> WHEN_TICK & 1) wants = 1;
    if (!wants) return text_wait(0);
    for (u64 seconds = 1; 1; seconds++) {
        u64 k = text_wait(1000); if (k) return k;
        u64 was = live_changed; live_moment(WHEN_TICK, seconds, 0, 0);
        if (live_said[0] || live_all || was != live_changed) draw_text();
    }
}
