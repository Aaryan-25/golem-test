// eye/rename/page.c: another name for something: what you see
// (It belongs to eye/rename/find.c, which says what all of it is about.)

// ---- What you see
u64 wrapped(u64 x, u64 y, u8 *t, u64 most, u64 lines);     // further down: eye/pages/strings.c
void top_line();                                           // further down: eye/pages/top.c
void bottom_line(u8 *t);
void panel_title(u64 x, u64 y, u8 *t, u8 *more, u64 w);
// rename_rows: how many places in the code fit on the page.
u64 rename_rows() { return (high - 240) / 16; }
// rename_draw: the page: what will change, and where.
void rename_draw()
{
    hide_w = 0; empty_page(); ink = 255; top_line(); u8 t[400]; u8 old[100]; def_name(old, chosen); u64 *d = def_at(chosen);
    u64 m = length(new_name_);
    gaze_place(wide_ - 210, 128, 170); gaze_at(200, 100); words(16, 60, (u8 *)"ANOTHER NAME FOR", 40); words_big(16, 82, old, 34);
    words(16, 122, (u8 *)"WILL BE", 20); words_big(16, 142, new_name_, 34);
    if (rename_now == 1 && m < 34) box(16 + m * 16, 144, 12, 28);        // the cursor
    line(16, 182, wide_ - 420, 182, 128); u64 y = 194; u64 most = (wide_ - 40) / 8; if (most > 190) most = 190;
    if (rename_now == 1) {
        wrapped(16, y, (u8 *)"Type the new name, and Enter. Nothing changes yet: first you see every place.", most, 3);
        bottom_line((u8 *)"Enter: show every place   Esc: back"); return;
    }
    if (rename_now > 2) {
        // (the eye is at the right, down to about here: the first lines stop before it)
        u64 less = most; if (wide_ > 900 && less > (wide_ - 440) / 8) less = (wide_ - 440) / 8;
        u64 k = wrapped(16, y, rename_says, less, 9);
        if (rename_now == 5) { bottom_line((u8 *)"Esc: go on   d: it's in order, don't tell me again"); return; }
        if (rename_now == 4) { bottom_line((u8 *)"Enter: another name   Esc: back"); return; }
        wrapped(16, y + k * 16 + 16, (u8 *)"All programs were built with it once, in memory, and they are fine. Extensions were changed too where the name stands in them, but not built: Needle does that when it opens a text, and says so if one doesn't work. The programs that are running still have the old name in them, until you build.\nThe scripts are your own work now. So updates don't come by themselves any more, until you type update. An update brings the old name back; yours is then kept in the folder mine.", most, 8);
        bottom_line((u8 *)"Enter: build now   u: undo it   Esc: back, and build later"); return;
    }
    t[0] = 0; add_number(t, rename_places, 0); add(t, (u8 *)" places in the code and "); add_number(t, rename_notes, 0);
    add(t, (u8 *)" in notes and texts, in "); add_number(t, rename_scripts, 0);
    if (rename_scripts == 1) add(t, (u8 *)" script."); else add(t, (u8 *)" scripts.");
    if (rename_left) {
        add(t, (u8 *)" The same word stands "); add_number(t, rename_left, 0);
        add(t, (u8 *)" times more in notes and texts; those stay as they are.");
    }
    words(16, y, t, most); u64 at_ = 0; y = y + 22; u64 rows_ = rename_rows();
    for (u64 s = 0; s < script_count; s++) {
        u64 p = get64(script_at(s) + S_AT); u64 end = p + get64(script_at(s) + S_SIZE); u64 on = 1; u64 start = p;
        while (p < end) {
            if (code[p] == '\n') { on++; start = p + 1; }
            if (hunt_map[p]) {
                // the script, the line, and the line itself, with the name turned round
                if (at_ >= rename_top && at_ < rename_top + rows_) {
                    u64 h = y + (at_ - rename_top) * 16; t[0] = 0; add(t, (u8 *)script_at(s)); add(t, (u8 *)" ");
                    add_number(t, on, 0); words(16, h, t, 34); u64 b = start; while (code[b] == ' ') b++;
                    if (p - b > most - 80) b = p - (most - 80);
                    u64 n = 0; while (n < most - 38 && code[b + n] && code[b + n] != '\n') { t[n] = code[b + n]; n++; } t[n] = 0;
                    words(16 + 36 * 8, h, t, most - 36);
                    u64 x = 16 + (36 + p - b) * 8; box_empty(x, h, d[D_LONG] * 8, 16);
                    words_turned(x - 4, h, old, 99, d[D_LONG] * 8 + 8);
                }
                at_++;
            }
            p++;
        }
    }
    bottom_line((u8 *)"y: change them all   up, down, page up, page down: look at the places   Esc: no");
}
// rename_key: 0 = it was for us.   1 = build now.
u64 rename_key(u64 k)
{
    u64 m = length(new_name_); u64 all = rename_places + rename_notes; u64 rows_ = rename_rows();
    // 1: you are typing the new name.
    if (rename_now == 1) {
        if (k == ESC) rename_end(); else if (k == 13) rename_find(); else if (k == 8) { if (m) new_name_[m - 1] = 0; }
        else if (k < 127 && ((name_letter(k) && m < 40) || (rename_moved && path_letter(k) && m < 90))) {
            new_name_[m] = (u8)k; new_name_[m + 1] = 0;
        }
        return 0;
    }
    // 2: the list of all places is shown. y does it.
    if (rename_now == 2) {
        if (k == UP && rename_top) rename_top--;
        if (k == DOWN && rename_top + rows_ < all) rename_top++;
        if (k == PAGE_UP) { if (rename_top > rows_) rename_top = rename_top - rows_; else rename_top = 0; }
        if (k == PAGE_DOWN && rename_top + rows_ < all) rename_top = rename_top + rows_;
        if (k == ESC || k == 'n') rename_end();
        if (k == 'y') rename_do();
        return 0;
    }
    // 4: it didn't work. Esc leaves, Enter tries another name.
    if (rename_now == 4) {
        if (k == ESC) rename_end(); if (k == 13) { rename_start(); if (rename_now == 4) rename_end(); } return 0;
    }
    // 5: the PC stopped in the middle of it. The note stays, unless you say that all is well.
    if (rename_now == 5) {
        if (k == 'd') {
            delete(rename_note()); rename_end();
        }
        if (k == ESC || k == 13) rename_end();
        return 0;
    }
    // 3: it's done. u takes it back.
    if (k == 'u') {
        write_file(rename_note(), rename_told, length(rename_told));
        if (rename_back(script_count) && guides_back()) {
            // (and nobody needs to be told any more: Golem leaves out a report that isn't there)
            delete(told_file); delete(rename_note());
            rename_no((u8 *)"It's undone: everything has its old name again.", (u8 *)"");
        }
        else rename_no((u8 *)"COULDN'T write all of them back. The old ones are in the folder mine.", (u8 *)"");
        return 0;
    }
    if (k == 13) { rename_end(); return 1; }
    if (k == ESC) rename_end();
    return 0;
}
