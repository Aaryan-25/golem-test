// needle/editor/edit.c: the notepad: the pointer, the keys, and the command edit
// (It belongs to needle/editor/lines.c, which says what all of it is about.)

// ---- The pointer in a text
// place_under: which place of the text is under the arrow? It goes through the rows as draw_text does. NO_LINE = it isn't over
// the text.
u64 place_under()
{
    u64 y = pointer_row(); u64 x = pointer_column(); if (y >= text_lines) return NO_LINE;
    u64 from = left_wide + pad + margin_all; if (x < left_wide || x >= columns - 1 - right_wide) return NO_LINE;
    if (x < from) x = 0; else x = x - from + shift;
    u64 p = top; u64 row_y = 0;
    while (p != NO_LINE) {
        u64 e = line_end(p); u64 a = p;
        while (1) {
            u64 z = row_end(a, e);
            if (row_y == y) {
                u64 most = z;
                if (z < e && z > a) most = z - 1;
                if (a + x > most) return most;
                return a + x;
            }
            row_y++;
            if (z >= e) break;
            a = z;
        }
        p = next_line(p);
    }
    return text_length;                                    // under the last line: the end
}
// point_at: the button went down (or moved while it was held). A click puts the cursor there. Holding and moving marks the
// letters in between: the extension "select" does that, as if you had pressed its key at the first place, and gone to the last
// one. (Is it off? Then only the cursor moves.)
u64 point_from, point_marks;
u64 point_at(u64 k)                                        // 1 = the cursor moved
{
    u64 p = place_under(); u64 sel = ext_find((u8 *)"select"); if (sel && !live_go[sel]) sel = 0; if (p == NO_LINE) return 0;
    if (k == P_CLICK) {
        if (sel && any_marked()) live_call(sel, WHEN_KEY, ESC, 0);
        point_from = p; point_marks = 0; at = p;
        return 1;
    }
    if (p == at) return 0;
    if (sel && !point_marks) {
        at = point_from;
        if (at > text_length) at = text_length;
        live_call(sel, WHEN_ACTION, 1, 0); live_said[0] = 0; point_marks = 1;
    }
    at = p; return 1;
}

// open_already: is this text open, here or in a text that was put aside? Opening it twice would mean two copies, and the one
// saved last would wipe out the other. (open_names: the names of all that are open, the newest last.)
u8 *open_names[8]; u64 open_deep;
u64 open_already(u8 *name)
{
    while (*name == '\\' || *name == '/') name++;
    for (u64 i = 0; i < open_deep; i++) {
        u8 *t = open_names[i];
        while (*t == '\\' || *t == '/') t++;
        if (same_path(t, name)) return 1;
    }
    return 0;
}

// edit: the whole notepad. The file is one long text in memory, and the cursor is a place in it ("at"). It goes round and round:
// draw, wait for a key, do it. A key goes first to the extensions that listen to all keys, then to the one it belongs to, then to
// Needle itself.
// It can be opened while another text is open (from the Extensions page): that one is put aside, and comes back afterwards.
// edit_one: open this text, and stay in it until it's closed.
void edit_one(u8 *name, u64 line)                          // line: start there (0 = at the top)
{
    if (open_already(name)) { say_note((u8 *)"that text is open already, under this one: ", name); return; }
    if (open_deep == 8) { say_note((u8 *)"too many texts are open: first leave one", (u8 *)""); return; }
    u8 *o_text = text; u64 o_length = text_length; u64 o_room = text_room; u64 o_at = at; u64 o_top = top;
    u64 o_editing = editing; u8 *o_file = live_file; u64 o_changed = live_changed; u8 file[400];
    put_short(file, name, 390); live_end(); show((u8 *)"\n");
    if (read_text(file)) {
        open_names[open_deep] = file; open_deep++; editing = 1; live_file = file; live_changed = 0;
        live_leaves = 0; live_going = 0; at = 0; top = 0;
        while (line > 1 && line_end(at) < text_length) { at = line_end(at) + 1; line--; }
        text_lines = rows - 2; shift = 0; drawn_line = NO_LINE; live_begin(); live_moment(WHEN_OPEN, 0, 0, 0); live_all = 1;
        u64 want = 0; u64 keep = 0; u64 pressed = 0; u64 lines = text_lines; clear();
        while (note) {
            if (live_going) { if (leave_text()) break; live_going = 0; go_name[0] = 0; }      // to another text
            if (live_reload) { live_end(); live_begin(); live_moment(WHEN_OPEN, 0, 0, 0); live_reload = 0; live_all = 1; }
            // whatever the last key did, it is done now
            if (pressed) { u64 k = pressed; pressed = 0; live_after(WHEN_KEY, k); }
            draw_text(); u64 start = line_start(at);
            u64 k = next_key(); if (play_over()) break;    // a test has ended: leave, and save nothing
            if (k == P_RIGHT) continue;
            if (k == P_CLICK || k == P_DRAG) { if (point_at(k)) pressed = k; keep = 0; continue; }
            if (!keep) want = cursor_x;
            keep = 0; live_leaves = 0; pressed = k; if (live_before(WHEN_KEY, k)) { if (live_leaves) break; continue; }
            if (k == P_UP || k == P_DOWN) {                // the wheel: three lines
                for (u64 i = 0; i < 3; i++) {
                    u64 q = NO_LINE;
                    if (k == P_UP) q = line_before(line_start(at));
                    else q = next_line(line_start(at));
                    if (q != NO_LINE) at = q;
                }
                continue;
            }
            if (live_key(k)) { if (live_leaves && leave_text()) break; continue; }
            if (k == ESC) { if (leave_text()) break; continue; }
            if (k == key_of(0, 1) || k == 270) {           // F4 always works too
                u8 *was = take(text_length + 1); u64 was_size = text_length; if (was) copy(was, text, was_size);
                live_leaves = 0; pick_drawn = 0; open_tabs(0, 0); clear(); live_all = 1;
                if (place_restart) {
                    live_begin(); live_moment(WHEN_OPEN, 0, 0, 0); place_restart = 0;
                    if (was && (was_size != text_length || !same_bytes(was, text, was_size))) live_changed = 1;
                }
                give(was); if (live_leaves && leave_text()) break;
                continue;
            }
            // The keys that only move you.
            if (k == LEFT && at > 0) at--;
            if (k == RIGHT && at < text_length) at++;
            if (k == HOME) at = start;
            if (k == END) at = line_end(at);
            // Up and down, over what is folded away. The column stays, if the new line is long enough.
            if (k == UP || k == DOWN || k == PAGE_UP || k == PAGE_DOWN) {
                u64 steps = 1; if (k == PAGE_UP || k == PAGE_DOWN) steps = lines - 1;
                while (steps > 0) {
                    start = line_start(at);
                    if (k == UP || k == PAGE_UP) { u64 q = line_before(start); if (q == NO_LINE) break; at = q; }
                    else { u64 q = next_line(start); if (q == NO_LINE) break; at = q; }
                    steps--;
                }
                start = line_start(at); at = start + want; if (at > line_end(start)) at = line_end(start);
                keep = 1;
            }
            // The keys that change the text.
            if (k == 13) k = '\n';
            if (k == 8 && at > 0) { at--; k = DELETE; }
            if (k == DELETE && at < text_length) { if (text[at] == '\n') live_all = 1; type_in(1, 0, 0); }
            if (((k >= 32 && k < 127) || k == '\n' || k == 9) && text_length + 20 < text_room) {
                u64 times = 1; if (k == 9) { k = ' '; times = number_in(needle_set((u8 *)"tab")); }
                type_in(0, k, times); if (k == '\n') live_all = 1;
            }
        }
        // Closing: the extensions hear of it, and the text that was open before this one comes back.
        if (note) live_moment(WHEN_CLOSE, 0, 0, 0);
        live_end(); give(text); clear(); open_deep--;
    }
    text = o_text; text_length = o_length; text_room = o_room; at = o_at; top = o_top; editing = o_editing; live_file = o_file;
    live_changed = o_changed; if (o_editing) place_restart = 1;
}
// edit: open a text. When you leave it for another one (an extension can do that), that one is opened, and so on.
void edit(u8 *name, u64 line)
{
    u8 to[210]; go_name[0] = 0; edit_one(name, line);
    while (go_name[0] && live_going && !play_over()) {
        put_short(to, go_name, 200); u64 l = go_line; go_name[0] = 0; live_going = 0; edit_one(to, l);
    }
    live_going = 0; go_name[0] = 0;
}
