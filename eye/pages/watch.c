// eye/pages/watch.c: the page WATCH: what did a room change on its disk?
// It's drawn from the list that Mantle makes (mantle/watch/table.c, mantle/watch/), by comparing the room's disk with how it was before.
// Nobody inside the room is asked, and the room doesn't notice. At the left every file that is new, gone or changed; what runs
// by itself at the start of the PC stands on top. At the right all that is known about the one you're on. Enter looks anew.
//
// The page is only there while the setting "watch-rooms" is on.
//
// THE NAMES COME FROM THE ROOM, so a virus can write there what it likes. Here they're only letters on a page: nothing is ever
// done because of them, and nothing is opened.

enum { S_SEEN = 12, S_SEEN_KIND = 13 };                    // (the other kinds of places to point at: eye/look/point.c)
u64 wat_on, wat_top, wat_shelf = 3;                        // the line you're on, the first one you see, which shelf (3 = all)
u64 wat_wish;                                              // 1 = the setting is on. Read once, when Eye opens
// watch_page: is there such a page?
u64 watch_page() { if (!wat_wish) wat_wish = 1 + watch_wish(); return wat_wish == 2; }
// watch_lines: how many lines this shelf has (3: all of them).
u64 watch_lines(u64 t, u64 shelf)
{
    if (!t) return 0;
    if (shelf < W_SHELVES) return watch_many(t, shelf);
    return watch_many(t, 0) + watch_many(t, 1) + watch_many(t, 2);
}
// watch_line_at: the row behind line number i of the list you see.
u64 watch_line_at(u64 t, u64 i)
{
    if (wat_shelf < W_SHELVES) return watch_row(t, wat_shelf, i);
    for (u64 s = 0; s < W_SHELVES; s++) { u64 n = watch_many(t, s); if (i < n) return watch_row(t, s, i); i = i - n; }
    return watch_row(t, 0, 0);
}
// watch_start_: the page opens.
void watch_start_()
{
    wat_on = 0; wat_top = 0;
    if (wide_ < 1000) gaze_place(wide_ - 76, high - 76, 60);
    else gaze_place(wide_ - 190, high - 130, 180);
}
// watch_tail: the end of a path, if it's too long: the end says what it is.
void watch_tail(u8 *to, u8 *path, u64 most)
{
    u8 b[220]; ear_text(b, path, WR_LETTERS); u64 n = length(b); if (n <= most) { add(to, b); return; }
    add(to, (u8 *)".."); add(to, b + n - most + 2);
}
// watch_line: one line of the list.
void watch_line(u8 *l, u64 r, u64 most)
{
    l[0] = 0; add(l, watch_did(r)); spaces(l, 12); watch_tail(l, (u8 *)r + WR_PATH, most - 26); spaces(l, most - 10);
    u64 k = get64(r + WR_KIND); if (k == WK_RAN) return;
    if (get64(r + WR_FLAGS) & WF_FOLDER) { add(l, (u8 *)"folder"); return; }
    if (k == WK_START) { short_size(l, get64(r + WR_WROTE) * 512); return; }
    u64 n = get64(r + WR_NOW); if (k == WK_GONE) n = get64(r + WR_WAS);
    short_size(l, n);
}
// watch_about: everything about one row, at the right.
void watch_about(u64 r, u64 x, u64 most)
{
    u8 t[600]; u64 y = 84; u64 f = get64(r + WR_FLAGS); u64 k = get64(r + WR_KIND); t[0] = 0; add(t, watch_did(r));
    panel_title(x, 52, t, (u8 *)"", most * 8); t[0] = 0; add(t, (u8 *)r + WR_PATH); y = y + wrapped(x, y, t, most, 6) * 16 + 8;
    if (*(u8 *)(r + WR_OLD)) {
        t[0] = 0; add(t, (u8 *)"Before: "); add(t, (u8 *)r + WR_OLD);
        y = y + wrapped(x, y, t, most, 6) * 16 + 8;
    }
    if (k != WK_RAN && k != WK_START && !(f & WF_FOLDER)) {
        t[0] = 0; if (k != WK_NEW) { add(t, (u8 *)"Before: "); add_number(t, get64(r + WR_WAS), 0); add(t, (u8 *)" bytes. "); }
        if (k != WK_GONE) { add(t, (u8 *)"Now: "); add_number(t, get64(r + WR_NOW), 0); add(t, (u8 *)" bytes."); }
        y = y + wrapped(x, y, t, most, 3) * 16 + 8;
    }
    t[0] = 0;
    if (k == WK_START) add(t, (u8 *)"This is no file. The PC or its system looks here before everything else, and no folder shows it. An ordinary program never writes here; installing a system does. ");
    else if (f & WF_START) add(t, (u8 *)"Looked at when the PC starts, or when somebody logs in: what stands here may run by itself. ");
    if (k == WK_RAN) add(t, (u8 *)"Windows keeps a note about each program that is started, and wrote this one since the room began. ");
    if (f & WF_MASKED) add(t, (u8 *)"ITS NAME SAYS SOMETHING ELSE, BUT IT'S A PROGRAM. ");
    else if (f & WF_PROGRAM) add(t, (u8 *)"A program, or something that runs when it's opened. ");
    if (f & WF_HIDDEN) add(t, (u8 *)"Something more hangs on this file that no folder shows. Windows does that with files from the internet, and some viruses hide there. ");
    if (k == WK_DATES) add(t, (u8 *)"Nothing in it is different, only its dates. ");
    if (k == WK_RIGHTS) add(t, (u8 *)"Nothing in it is different, only who may do what with it, or whose it is. ");
    wrapped(x, y, t, most, 9);
}
// watch_draw: the whole page.
void watch_draw()
{
    empty_page(); ink = 255; top_line(); u8 t[400]; u64 w = watch_table(); u64 right = 372; if (wide_ < 1000) right = 0;
    u64 most = (wide_ - right - 24) / 8; if (most > 150) most = 150;
    if (!w) {
        words(16, 64, (u8 *)"Nobody has looked yet.", 60);
        wrapped(16, 92, (u8 *)"Go into a room, let your program do its work, and press F12: the room waits. Then come back here and press Enter. Golem compares the room's disk with how it was before the room started.", most - 2, 6);
        bottom_line((u8 *)"Enter: look at the room that waits   Tab: live   Esc: leave"); return;
    }
    // On top: which shelf, and how many on each
    u64 x = 8; for (u64 i = 0; i <= W_SHELVES; i++) {
        u64 s = (i + W_SHELVES) % (W_SHELVES + 1); t[0] = 0; u64 lost = 0;
        if (s == 3) add(t, (u8 *)" ALL "); if (s == 0) add(t, (u8 *)" AT THE START "); if (s == 1) add(t, (u8 *)" PROGRAMS ");
        if (s == 2) add(t, (u8 *)" OTHER FILES ");
        for (u64 k = 0; k < W_SHELVES; k++) if (s == 3 || s == k) lost = lost + get64(w + W_LOST + k * 8);
        add_number(t, watch_lines(w, s) + lost, 0); add(t, (u8 *)" "); u64 n = length(t); spot(S_SEEN_KIND, s, x, 50, n * 8, 18);
        if (s == wat_shelf) words_turned(x, 51, t, n, n * 8); else words(x, 51, t, n);
        x = x + n * 8 + 12;
    }
    t[0] = 0; add(t, (u8 *)"WHAT"); spaces(t, 12); add(t, (u8 *)"WHERE"); spaces(t, most - 10);
    add(t, (u8 *)"SIZE"); words(8, 76, t, most);
    line(8, 94, 8 + most * 8, 94, 128);
    // The list. If it's longer than the page, it moves along.
    u64 low = high - 76; u64 rows_ = (low - 98) / 16; u64 many = watch_lines(w, wat_shelf);
    if (wat_on >= many) wat_on = many - (many > 0);
    if (wat_on < wat_top) wat_top = wat_on;
    if (wat_on >= wat_top + rows_) wat_top = wat_on - rows_ + 1;
    for (u64 i = wat_top; i < many && i < wat_top + rows_; i++) {
        u64 y = 98 + (i - wat_top) * 16; watch_line(t, watch_line_at(w, i), most); spot(S_SEEN, i, 4, y, most * 8 + 8, 16);
        row(4, y, t, most, i == wat_on); if (i == wat_on) gaze_at(most * 8, y);
    }
    u8 *why = watch_how(w); if (!many) { if (why) words(8, 98, why, most); else words(8, 98, (u8 *)"nothing is different", 40); }
    if (right && many) watch_about(watch_line_at(w, wat_on), wide_ - right + 12, (right - 24) / 8);
    // Below: which room, and when; then the sum, and what can't be seen from here.
    t[0] = 0; if (why && many) { add(t, why); add(t, (u8 *)" "); }
    add(t, (u8 *)"Room "); u8 b[64]; ear_text(b, (u8 *)w + W_ROOM, 30); add(t, b);
    add(t, (u8 *)", disk "); ear_text(b, (u8 *)w + W_DISK, 50); add(t, b);
    u64 when = get64(w + W_WHEN); add(t, (u8 *)", looked at ");
    add_number(t, when / 10000 % 100, 2); add(t, (u8 *)":"); add_number(t, when / 100 % 100, 2);
    if (get64(w + W_TOLD)) add(t, (u8 *)", when it ended");
    if (get64(w + W_KIND) & 4) add(t, (u8 *)". A part of the disk can't be read by Golem");
    if (get64(w + W_KIND) & 16) add(t, (u8 *)". Its newest names may still stand in Linux' journal");
    if (get64(w + W_ODD)) { add(t, (u8 *)". "); add_number(t, get64(w + W_ODD), 0); add(t, (u8 *)" places make no sense"); }
    words(8, high - 68, t, wide_ / 8 - 2);
    u64 q = w + W_SUMS; t[0] = 0; add(t, (u8 *)"Different: ");
    short_size(t, get64(w + W_ALL_) * 512); add(t, (u8 *)". In files ");
    short_size(t, get64(q) * 512);
    add(t, (u8 *)", in the disk's own lists "); short_size(t, get64(q + 8) * 512);
    add(t, (u8 *)", at the start "); short_size(t, get64(q + 16) * 512);
    add(t, (u8 *)", in no file "); short_size(t, get64(q + 24) * 512); add(t, (u8 *)". ");
    if (!watch_fits(w)) add(t, (u8 *)"THIS DOESN'T FIT: the list is wrong.");
    words(8, high - 52, t, wide_ / 8 - 2);
    words(8, high - 35, (u8 *)"Not here: what the room's system still holds in memory. Wait a minute, or switch it off from inside: then all is on its disk.", wide_ / 8 - 2);
    bottom_line((u8 *)"up, down   left, right: which   Enter: look anew   Tab: live   Esc: leave");
}
// watch_key: 0 = it was for us.   1 = leave.   5 = look anew: Golem has to open Mantle for that.
u64 watch_key(u64 k)
{
    if (k == ESC) return 1;
    if (k == 13) return 5;
    u64 w = watch_table(); u64 many = watch_lines(w, wat_shelf);
    if (k == LEFT || k == RIGHT) {
        if (k == RIGHT) wat_shelf = (wat_shelf + 1) % (W_SHELVES + 1); else wat_shelf = (wat_shelf + W_SHELVES) % (W_SHELVES + 1);
        wat_on = 0; wat_top = 0; return 0;
    }
    if (!many) return 0;
    if (k == UP && wat_on) wat_on--;
    if (k == DOWN) wat_on++;
    if (k == PAGE_UP) { if (wat_on > 20) wat_on = wat_on - 20; else wat_on = 0; }
    if (k == PAGE_DOWN) wat_on = wat_on + 20;
    if (k == HOME) wat_on = 0;
    if (k == END || wat_on >= many) wat_on = many - 1;
    return 0;
}
