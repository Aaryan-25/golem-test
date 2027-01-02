// eye/pages/traffic.c: the page TRAFFIC: what really left this PC, what came in, and who it was
// It's drawn from the table that Golem fills at the last spot before the driver (golem/traffic.c, golem/online/count.c), not from
// what the ears were told. So a script that never says a word stands here too. At the left every place on the internet, the
// biggest first; at the right all that is known about the one you're on. The page is only there while the setting "traffic" is
// on.
//
// WHERE FROM: a room is on this page with every place it talks to. Open a video in a room, press Esc, and the place that it came
// from stands on top, because nothing else brings in as much.

enum { S_TRAFFIC = 10, S_SHELF = 11, TRAFFIC_EACH = 500 };  // (the other kinds of places to point at: eye/look/point.c)
u8 *trf; u64 *trf_order; u64 trf_many;                     // our copy of the table, its rows in order, and how many
u64 trf_on, trf_top, trf_shelf = 3;  // the row you're on (its number in the table); the first one you see; which shelf
u64 trf_seen, trf_next;                                    // how far the table was when we copied it; when we look again
// traffic_page: is there such a page? Only if the traffic is counted.
u64 traffic_page() { return traffic_table() != 0; }
// traffic_changed: did packets go by since the last copy?
u64 traffic_changed() { u64 t = traffic_table(); return t && get64(t + T_CHANGES) != trf_seen; }
// traffic_look: take a new copy, and put the rows in order. You stay on the row you were on.
void traffic_look()
{
    trf_many = 0; trf_next = ticks() + ticks_ms * TRAFFIC_EACH; if (!trf) trf = take(T_ALL);
    if (!trf_order) trf_order = (u64 *)take(T_MOST * 8);
    if (!trf || !trf_order || !traffic_take(trf)) return;
    trf_seen = get64((u64)trf + T_CHANGES); trf_many = traffic_order((u64)trf, trf_order, trf_shelf);
    for (u64 i = 0; i < trf_many; i++) if (trf_order[i] == trf_on) return;
    if (trf_many) trf_on = trf_order[0];
}
// traffic_start: the page opens.
void traffic_start()
{
    traffic_look(); if (wide_ < 1000) gaze_place(wide_ - 60, high - 60, 60); else gaze_place(wide_ - 190, high - 130, 180);
}
// traffic_news: packets went by while you look: the page is drawn anew, at most twice a second. 1 = it was.
u64 traffic_news()
{
    if (!traffic_changed() || ticks() < trf_next) return 0;
    traffic_look(); return 1;
}
// traffic_end: Eye closes.
void traffic_end() { give(trf); give((u8 *)trf_order); trf = 0; trf_order = 0; }
// traffic_place_of: at which place of the list is the row you're on?
u64 traffic_place_of() { for (u64 i = 0; i < trf_many; i++) if (trf_order[i] == trf_on) return i; return 0; }
// traffic_time: when that was, as a clock shows it. (The table counts ticks, because asking the clock for each packet would take
// too long. So: the time now, less what has passed since.)
void traffic_time(u8 *to, u64 when)
{
    u64 now = ear_now(); u64 s = now / 10000 % 100 * 3600 + now / 100 % 100 * 60 + now % 100; u64 ago = 0; u64 t = ticks();
    to[0] = 0; if (!when || !now) return;
    if (t > when) ago = (t - when) / ticks_ms / 1000;
    if (ago >= 86400) { add(to, (u8 *)"long ago"); return; }
    s = (s + 86400 - ago) % 86400; add_number(to, s / 3600, 2); add(to, (u8 *)":"); add_number(to, s / 60 % 60, 2);
}
// traffic_sum: how much one shelf has: out, or in.
u64 traffic_sum(u64 shelf, u64 at)
{
    u64 n = 0;
    for (u64 i = 0; i < T_MOST; i++) if (shelf == SHELVES || shelf_of(i) == shelf) n = n + get64(traffic_row((u64)trf, i) + at);
    return n;
}
// traffic_line: one line of the list.
void traffic_line(u8 *t, u64 i, u64 most)
{
    u64 r = traffic_row((u64)trf, i); u8 b[100]; t[0] = 0; u64 w = most - 46; if (most < 90) w = most - 30;
    traffic_place(b, r, w - 8); add(t, b);
    if (get64(r + TR_PORT)) { add(t, (u8 *)"/"); add_number(t, get64(r + TR_PORT), 0); }
    spaces(t, w); if (most >= 90) { add(t, traffic_what(r)); spaces(t, w + 16); }
    traffic_who(b, r, i); add(t, b); spaces(t, most - 15); add(t, (u8 *)" ");
    b[0] = 0; if (get64(r + TR_OUT)) short_size(b, get64(r + TR_OUT));
    while (length(t) + length(b) < most - 7) add(t, (u8 *)" ");
    add(t, b); b[0] = 0; if (get64(r + TR_IN)) short_size(b, get64(r + TR_IN));
    while (length(t) + length(b) < most) add(t, (u8 *)" ");
    add(t, b);
}
// traffic_about: at the right: everything about the row you're on.
void traffic_about(u64 x, u64 most)
{
    u64 r = traffic_row((u64)trf, trf_on); u8 t[300]; u8 b[100]; u64 y = 84;
    u64 f = get64(r + TR_FLAGS); u64 k = get64(r + TR_KIND);
    traffic_place(t, r, most); panel_title(x, 52, t, (u8 *)"", most * 8);
    for (u64 n = 0; n < 7; n++) {
        u8 *what = (u8 *)"Who"; t[0] = 0;
        if (n == 0) traffic_who(t, r, trf_on);
        if (n == 1) {
            what = (u8 *)"Address"; if (k < 256 && !(f & TF_OTHERS)) traffic_ip(t, get64(r + TR_IP));
            if (get64(r + TR_PORT)) { add(t, (u8 *)", port "); add_number(t, get64(r + TR_PORT), 0); }
        }
        if (n == 2) { what = (u8 *)"Used for"; add(t, traffic_what(r)); }
        if (n == 3) { what = (u8 *)"Out"; add_number(t, get64(r + TR_OUT), 0); add(t, (u8 *)" bytes"); }
        if (n == 4) { what = (u8 *)"In"; add_number(t, get64(r + TR_IN), 0); add(t, (u8 *)" bytes"); }
        if (n == 5) { what = (u8 *)"Calls"; if (get64(r + TR_CALLS)) add_number(t, get64(r + TR_CALLS), 0); }
        if (n == 6) { what = (u8 *)"Last"; traffic_time(t, get64(r + TR_LAST)); }
        if (!t[0]) continue;
        words(x, y, what, 10); words(x + 88, y, t, most - 11); y = y + 20;
    }
    // what it means, in words
    b[0] = 0; t[0] = 0; u64 shelf = shelf_of(trf_on); u64 all = traffic_sum(shelf, TR_IN);
    if (f & TF_REFUSED) add(t, (u8 *)"It said \"go away\" at least once. ");
    else if ((k == 6 || k == 17) && !get64(r + TR_IN) && !(f & TF_OTHERS)) add(t, (u8 *)"It never answered. ");
    if (f & TF_NAMES) add(t, (u8 *)"This address has other names too; that's the last one that was asked for. ");
    if (f & TF_OTHERS) add(t, (u8 *)"Too many places for one list: the ones that carried the least are added up here. ");
    else if (shelf == SHELF_UNASKED) add(t, (u8 *)"Nobody here asked for it. It was looked at, and dropped. ");
    else if (get64(r + TR_IN) > 65536 && get64(r + TR_IN) > all / 2) {
        if (shelf == SHELF_ROOMS) add(t, (u8 *)"Most of what came in for the rooms came from here. ");
        else add(t, (u8 *)"Most of what came in for Golem came from here. ");
    }
    wrapped(x, y + 8, t, most, 6);
}
// traffic_draw: the whole page.
void traffic_draw()
{
    empty_page(); ink = 255; top_line(); u8 t[300]; u8 b[40]; u64 right = 372; if (wide_ < 1000) right = 0;
    u64 most = (wide_ - right - 24) / 8; if (most > 150) most = 150;
    if (!trf || !trf_order) { words(16, 80, (u8 *)"There isn't enough memory for this page.", 60); return; }
    // On top: whose. Each with all that went out and came in.
    u64 x = 8; for (u64 s = 0; s <= SHELVES; s++) {
        u64 is = (s + SHELVES) % (SHELVES + 1); t[0] = 0;
        if (is == SHELVES) add(t, (u8 *)" ALL ");
        if (is == SHELF_GOLEM) add(t, (u8 *)" GOLEM ");
        if (is == SHELF_ROOMS) add(t, (u8 *)" ROOMS "); if (is == SHELF_UNASKED) add(t, (u8 *)" NOT ASKED FOR ");
        if (wide_ >= 800) {
            b[0] = 0; short_size(b, traffic_sum(is, TR_OUT)); add(t, b); add(t, (u8 *)" out "); b[0] = 0;
            short_size(b, traffic_sum(is, TR_IN)); add(t, b); add(t, (u8 *)" in ");
        }
        u64 n = length(t); spot(S_SHELF, is, x, 50, n * 8, 18);
        if (is == trf_shelf) words_turned(x, 51, t, n, n * 8); else words(x, 51, t, n);
        x = x + n * 8 + 12;
    }
    t[0] = 0; add(t, (u8 *)"WHERE"); u64 w = most - 46; if (most < 90) w = most - 30; spaces(t, w);
    if (most >= 90) { add(t, (u8 *)"USED FOR"); spaces(t, w + 16); }
    add(t, (u8 *)"WHO"); spaces(t, most - 10); add(t, (u8 *)"OUT     IN"); words(8, 76, t, most);
    line(8, 94, 8 + most * 8, 94, 128);
    // The list. If it's longer than the page, it moves along.
    u64 low = high - 60; u64 rows_ = (low - 98) / 16; u64 on = traffic_place_of(); if (on < trf_top) trf_top = on;
    if (on >= trf_top + rows_) trf_top = on - rows_ + 1;
    for (u64 i = trf_top; i < trf_many && i < trf_top + rows_; i++) {
        u64 y = 98 + (i - trf_top) * 16; traffic_line(t, trf_order[i], most);
        spot(S_TRAFFIC, trf_order[i], 4, y, most * 8 + 8, 16);
        row(4, y, t, most, i == on); if (i == on) gaze_at(most * 8, y);
    }
    if (!trf_many) words(8, 98, (u8 *)"nothing went out or came in", 40);
    if (right && trf_many) traffic_about(wide_ - right + 12, (right - 24) / 8);
    // Below: do the rows and the driver say the same? And what can't be seen from here.
    u64 table = (u64)trf; t[0] = 0; add(t, (u8 *)"At the driver: ");
    add_number(t, get64(table + T_OUT), 0); add(t, (u8 *)" bytes out, ");
    add_number(t, get64(table + T_IN), 0); add(t, (u8 *)" in. ");
    if (traffic_fits(table)) add(t, (u8 *)"All rows together: the same.");
    else add(t, (u8 *)"THE ROWS SAY SOMETHING ELSE: this table is wrong.");
    words(8, high - 52, t, wide_ / 8 - 2);
    words(8, high - 35, (u8 *)"Not here: other devices in your Wi-Fi, a PC without Golem underneath, and what is inside sealed pages.", wide_ / 8 - 2);
    bottom_line((u8 *)"up, down   left, right: whose   Tab: live   Esc: leave");
}
// traffic_key: 0 = it was for us.   1 = leave.
u64 traffic_key(u64 k)
{
    if (k == ESC) return 1;
    if (k == LEFT || k == RIGHT) {
        // (all, Golem, rooms, not asked for, and round again)
        if (k == RIGHT) trf_shelf = (trf_shelf + 1) % (SHELVES + 1); else trf_shelf = (trf_shelf + SHELVES) % (SHELVES + 1);
        trf_top = 0; trf_on = 0; traffic_look(); return 0;
    }
    u64 on = traffic_place_of(); if (!trf_many) return 0;
    if (k == UP && on) on--;
    if (k == DOWN) on++;
    if (k == PAGE_UP) { if (on > 20) on = on - 20; else on = 0; }
    if (k == PAGE_DOWN) on = on + 20;
    if (k == HOME) on = 0;
    if (k == END || on >= trf_many) on = trf_many - 1;
    trf_on = trf_order[on]; return 0;
}
