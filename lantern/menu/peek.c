// lantern/menu/peek.c: what stands at the right: a look at the thing you're on
//
// The log shows its last lines, health its last result, files what's on the pendrive. For all other words nothing stands there.
// (Another menu, the settings and the info showed their whole next page here before; but Enter shows it anyway, so it was twice
// the same. To have that back: set PEEK_AHEAD to 1.)
enum { PEEK_AHEAD = 0 };

u8 *peek; enum { PEEK_ROOM = 9000 };
// peek_add: add to the text at the right, as long as there is room.
void peek_add(u8 *t) { if (length(peek) + length(t) + 4 < PEEK_ROOM) add(peek, t); }
// peek_pad: fill up with spaces, so that what comes next stands in its own column.
void peek_pad(u64 from, u64 wide) { while (length(peek) - from < wide && length(peek) + 5 < PEEK_ROOM) peek_add((u8 *)" "); }
// (not into the eye)
// right_wide: how many letters fit into the place at the right. It ends before the eye.
u64 right_wide()
{
    u64 w = columns - right_col - 3;
    if (w > 110) w = 110;
    if (!panel && peek_on && picture_left < wide_
        && col_of(picture_left) > right_col + 20) w = col_of(picture_left) - right_col - 1;
    return w;
}
// right_lines: how many lines the space at the right has.
u64 right_lines() { if (panel) return rows - 4; return bar_row - 2; }

// peek_menu: the words of another menu, and what they're for.
void peek_menu(u64 m)
{
    for (u64 i = 0; menu_row(m, i); i++) {
        u64 n = length(peek); peek_add(row_word); peek_pad(n, 14); peek_add(row_says);
        peek_add((u8 *)"\n\n");
    }
}
// peek_files: a look into FILES: first the folders, then the files, as many as fit.
void peek_files()
{
    u64 f = open((u8 *)"\\", 1, 0, 0); if (!f) return;
    u64 n = 0;
    while (next_in(f) && n < right_lines() - 1) {
        if (get64((u64)info + 72) & 16) {
            peek_add(found); peek_add((u8 *)"\\\n"); n++;
        }
    }
    close(f); f = open((u8 *)"\\", 1, 0, 0); if (!f) return;
    while (next_in(f) && n < right_lines() - 1) {
        if (!(get64((u64)info + 72) & 16)) {
            peek_add(found); peek_add((u8 *)"\n"); n++;
        }
    }
    close(f);
}
// peek_log: a look into LOG: its last lines.
void peek_log()
{
    u8 *t = read_file((u8 *)"golem\\log.txt"); if (!t) { peek_add((u8 *)"nothing happened yet"); return; }
    u64 i = file_size; u64 seen = 0;
    while (i > 0) {
        if (t[i - 1] == '\n') {
            seen++;
            if (seen > right_lines() * 2 / 3) break;
        }
        i--;
    }
    peek_add(t + i); keep_end = 1; give(t);  // (long lines take two rows: then the oldest ones fall off, not the newest)
}
// peek_health: from the file that the command health wrote: tested|WHEN and health|VERDICT|PART|IN WORDS.
void peek_health()
{
    u8 *t = read_file((u8 *)"eye\\health.txt");
    if (!t) {
        peek_add((u8 *)"not tested yet. Enter tests everything, and shows it");
        return;
    }
    for (u8 *p = t; *p; p = line_after(p)) {
        u8 b[40]; u8 c[60];
        if (starts(p, (u8 *)"tested|")) {
            piece_of(b, p + 7, 30); peek_add((u8 *)"tested "); peek_add(b); peek_add((u8 *)"\n\n");
        }
        if (starts(p, (u8 *)"health|")) {
            p = piece_of(b, p + 7, 30); p = piece_of(c, p, 50); u64 n = length(peek);
            if (same(b, (u8 *)"unknown")) peek_add((u8 *)"can't tell"); else peek_add(b);
            peek_pad(n, 12); peek_add(c); peek_add((u8 *)"\n");
        }
    }
    give(t);
}
// peek_make: is there something to show for the word you're on? Then it's in "peek".
u64 peek_make()
{
    if (!peek) peek = take(PEEK_ROOM);
    if (!peek) return 0;
    peek[0] = 0; keep_end = 0; if (panel || !menu_row(menu_now, on)) return 0;
    u8 does[200]; copy(does, row_does, length(row_does) + 1);
    if (PEEK_AHEAD && does[0] == '>' && menu_find(does + 1) != 99) peek_menu(menu_find(does + 1));
    if (same(does, (u8 *)"!files")) peek_files();
    if (same(does, (u8 *)"log")) peek_log();
    if (same(does, (u8 *)"health")) peek_health();
    if (PEEK_AHEAD && starts(does, (u8 *)"@info")) for (u64 i = 0; info_line(i); i++) {
        peek_add(info_line(i)); peek_add((u8 *)"\n");
    }
    return peek[0] != 0;
}
