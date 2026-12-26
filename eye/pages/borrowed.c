// eye/pages/borrowed.c: the page BORROWED: the pieces that somebody else made
// At the left all of them (eye/known/borrowed.c): what it is, whether its source is open, and whether it's on this disk. At the
// right everything about the one you're on, and which of our functions name its files: that comes from the same strings as on the
// page STRINGS, so it's always as the code is now.

enum { S_BORROWED = 9 };                                   // (the other kinds of places to point at: eye/look/point.c)
u64 borrowed_on, borrowed_many;
// borrowed_start: the page opens.
void borrowed_start()
{
    borrowed_many = 0; while (borrowed_row(borrowed_many)) borrowed_many++;
    if (borrowed_on >= borrowed_many) borrowed_on = 0;
    if (!file_count) read_files();
    // The eye lies under the list: as big as there's room for it on this screen.
    u64 top_ = 78 + borrowed_many * 20; u64 w = 30; if (high > top_ + 56) w = (high - top_ - 30) * 100 / 90;
    if (w > 130) w = 130;
    gaze_place(8 + 180, high - 24 - w / 2, w);
}
// borrowed_end: Eye closes. (There's no memory of its own to give back.)
void borrowed_end() { borrowed_many = 0; }
// borrowed_script: our script that has to do with it: F2 opens it.
u8 borrowed_t[100];
u8 *borrowed_script() { borrowed_piece(borrowed_t, borrowed_row(borrowed_on), 8, 90); return borrowed_t; }
// borrowed_size: how much room its files take on this disk. 0 = none of them is here.
u64 borrowed_size(u8 *r)
{
    u8 f[100]; u64 all = 0; for (u64 n = 0; borrowed_file(f, r, n); n++) {
        u64 i = find_file(f); if (i != NONE) all = all + get64(file_at(i) + F_SIZE);
    }
    return all;
}
// borrowed_firmware: the name that this PC's firmware gives itself. (It writes two bytes for each letter.)
void borrowed_firmware(u8 *to)
{
    u64 n = 0; u64 p = 0; if (system_table) p = get64(system_table + 24);
    while (p && n < 40 && get16(p + n * 2) > 31 && get16(p + n * 2) < 127) { to[n] = (u8)get16(p + n * 2); n++; }
    to[n] = 0;
}
// borrowed_told: is this name in the text already?
u64 borrowed_told(u8 *t, u8 *name)
{
    for (u64 i = 0; t[i]; i++) if (starts(t + i, name) && (!i || t[i - 1] == ' ')) {
        u64 after = t[i + length(name)]; if (!after || after == ',') return 1;
    }
    return 0;
}
// borrowed_users: which of our functions name one of its files? As one text.
void borrowed_users(u8 *to, u8 *r)
{
    u8 f[100]; u8 b[100]; to[0] = 0; u64 many = 0;
    for (u64 n = 0; borrowed_file(f, r, n); n++) {
        u64 name = 0; for (u64 i = 0; f[i]; i++) if (f[i] == '\\') name = i + 1;       // (a function may only name the file)
        for (u64 i = 0; i < def_count; i++) {
            if (def_at(i)[D_KIND] != K_FILE) continue;
            def_name(b, i); if (!same_file(b, f) && !same_file(b, f + name)) continue;
            for (u64 j = 0; j < tie_count && many < 12; j++) if (ties[j * 3 + 1] == i) {
                def_name(b, ties[j * 3]); if (borrowed_told(to, b)) continue;
                if (many) add(to, (u8 *)", ");
                add(to, b); many++;
            }
        }
    }
    if (!many) add(to, (u8 *)"no place found that names its file");
}
// borrowed_draw: the whole page.
void borrowed_draw()
{
    empty_page(); ink = 255; top_line(); u8 t[400]; u8 b[400]; u8 name[60]; u64 left = 46; if (wide_ < 1000) left = 38;
    panel_title(8, 52, (u8 *)"MADE BY OTHERS", (u8 *)"", left * 8);
    for (u64 i = 0; i < borrowed_many; i++) {
        u64 y = 78 + i * 20; if (y + 20 > high - 20) break;
        u8 *r = borrowed_row(i); borrowed_piece(t, r, 0, left - 16); spaces(t, left - 15); borrowed_piece(b, r, 4, 8); add(t, b);
        spaces(t, left - 8); u64 n = borrowed_size(r); b[0] = 0; borrowed_file(name, r, 0);
        if (n) short_size(b, n); else if (name[0]) add(b, (u8 *)"not here");
        add(t, b); spot(S_BORROWED, i, 4, y - 2, left * 8 + 8, 20); row(4, y, t, left, i == borrowed_on);
        if (i == borrowed_on) gaze_at(left * 8, y);
    }
    // At the right: one line for each thing that is known.
    u64 x = left * 8 + 44; u64 most = (wide_ - x - 12) / 8; if (most > 100) most = 100; u8 *r = borrowed_row(borrowed_on);
    borrowed_piece(name, r, 0, 50); panel_title(x, 52, name, (u8 *)"", most * 8); u64 y = 84; u64 wide_text = most - 16;
    for (u64 k = 0; k < 8; k++) {
        u8 *what = (u8 *)"Made by"; u64 from = 2;
        if (k == 1) { what = (u8 *)"Version"; from = 3; }
        if (k == 2) { what = (u8 *)"Its code"; from = 4; }
        if (k == 3) { what = (u8 *)"Licence"; from = 5; }
        if (k == 4) { what = (u8 *)"Its source"; from = 6; }
        if (k == 5) { what = (u8 *)"Here it does"; from = 7; }
        if (k == 6) { what = (u8 *)"Its files"; from = 1; }
        if (k == 7) { what = (u8 *)"Our script"; from = 8; }
        borrowed_piece(b, r, from, 390); if (!borrowed_on && k == 1) borrowed_firmware(b);
        if (k == 2 && same(b, (u8 *)"OPEN")) add(b, (u8 *)": everybody may read it");
        if (k == 2 && same(b, (u8 *)"CLOSED")) add(b, (u8 *)": only its maker can read it, so Eye can't say what is in it");
        if (k == 2 && same(b, (u8 *)"REMADE")) add(b, (u8 *)": written anew by us, after theirs. It's on the page STRINGS");
        if (same(b, (u8 *)"?")) { b[0] = 0; add(b, (u8 *)"not known"); }
        if (!b[0]) add(b, (u8 *)"none: it isn't a file of its own");
        // (a small screen: what doesn't fit above the last line is left out)
        u64 lines = 0; if (high > y + 24) lines = (high - y - 24) / 16;
        if (!lines) break;
        if (lines > 5) lines = 5;
        words(x, y, what, 14); y = y + wrapped(x + 128, y, b, wide_text, lines) * 16 + 8;
    }
    borrowed_file(name, r, 0); if (name[0] && y + 72 < high) {
        borrowed_users(b, r); words(x, y, (u8 *)"Named in", 14); wrapped(x + 128, y, b, wide_text, 3);
    }
    bottom_line((u8 *)"up, down   F2: our script, in Needle   Tab: live   Esc: leave");
}
// borrowed_key: 0 = it was for us.   1 = leave.   3 = open our script in Needle.
u64 borrowed_key(u64 k)
{
    if (k == UP && borrowed_on) borrowed_on--;
    if (k == DOWN && borrowed_on + 1 < borrowed_many) borrowed_on++;
    if (k == HOME || k == PAGE_UP) borrowed_on = 0;
    if (k == END || k == PAGE_DOWN) borrowed_on = borrowed_many - 1;
    if (k == F2) return 3;
    if (k == ESC) return 1;
    return 0;
}
