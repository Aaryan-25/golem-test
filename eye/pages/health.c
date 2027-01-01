// eye/pages/health.c: the pages HEALTH and DRIVERS
//
// Golem tests the PC (carapace/health/found.c) and writes what it found to eye\health.txt. Here it is only drawn. The first page
// shows how healthy each part is, the second who runs it: Golem, the PC's firmware, or nobody yet.

enum { HEALTH_MOST = 90 };
u8 *health_text; u8 *health_rows[90]; u64 health_count;    // the file, and where each line of it that we show begins
u64 health_on, health_top;
u8 health_when[40]; u64 health_fine, health_look, health_unknown;

// piece_at: the n-th piece of a line (they are apart by |), at most "most" letters of it.
void piece_at(u8 *to, u8 *p, u64 n, u64 most)
{
    while (n && *p && *p != '\n') { if (*p == '|') n--; p++; } u64 k = 0;
    while (!n && p[k] && p[k] != '|' && p[k] != '\n' && p[k] != 13 && k < most) { to[k] = p[k]; k++; } to[k] = 0;
}

// health_pick: choose the lines for this page. On DRIVERS they come in this order: Golem, the firmware, nobody, and what needs
// none.
void health_pick()
{
    health_count = 0; health_on = 0; health_top = 0; health_fine = 0; health_look = 0; health_unknown = 0; health_when[0] = 0;
    if (!health_text) return;
    for (u64 round = 0; round < 4; round++) for (u8 *p = health_text; *p;) {
        u8 a[20]; u8 b[20]; piece_at(a, p, 0, 18); piece_at(b, p, 1, 18); u8 *want = (u8 *)"golem";
        if (round == 1) want = (u8 *)"firmware"; if (round == 2) want = (u8 *)"nobody"; if (round == 3) want = (u8 *)"idle";
        if (round == 0 && same(a, (u8 *)"tested")) piece_at(health_when, p, 1, 30);
        if (round == 0 && same(a, (u8 *)"health")) {
            if (same(b, (u8 *)"fine")) health_fine++; else if (same(b, (u8 *)"look")) health_look++; else health_unknown++;
            if (eye_page == 3 && health_count < HEALTH_MOST) { health_rows[health_count] = p; health_count++; }
        }
        if (eye_page == 4 && same(a, (u8 *)"driver") && same(b, want) && health_count < HEALTH_MOST) {
            health_rows[health_count] = p; health_count++;
        }
        while (*p && *p != '\n') p++;
        if (*p) p++;
    }
}
// health_start: read what the last test found, and choose the first part that needs a look.
void health_start()
{
    if (!health_text) health_text = read_file((u8 *)"eye\\health.txt"); health_pick(); gaze_place(wide_ - 196, 140, 164);
}

// health_tabs: the two pages, THIS PC and DRIVERS.
void health_tabs()
{
    u64 x = 8 + head(8, 4, (u8 *)"HEALTH", 32, 1) + 34;
    for (u64 i = 0; i < 2; i++) {
        u8 *n = (u8 *)"THIS PC"; if (i) n = (u8 *)"DRIVERS";
        u64 w = head(x, 10, n, 24, i + 3 == eye_page); spot(S_PAGE, i + 3, x - 8, 4, w + 16, 32); x = x + w + 28;
    }
    line(0, 40, wide_, 40, 100); line(0, 40, wide_ / 2 * (eye_page - 2), 40, 256);
    line(0, 41, wide_ / 2 * (eye_page - 2), 41, 256);
}
// health_page: the first page: a big row for each part: the verdict, its name, and the words.
void health_page()
{
    u8 t[1000]; u8 v[20]; u64 step = (high - 80) / 6; if (health_count > 6) step = (high - 80) / health_count;
    u64 most = (wide_ - 400 - 440) / 8; if (most > 190) most = 60;
    for (u64 i = 0; i < health_count; i++) {
        u64 y = 56 + i * step; piece_at(v, health_rows[i], 1, 18); u64 here = i == health_on;
        spot(S_PART, i, 0, y - 8, wide_ - 400, step);
        if (same(v, (u8 *)"fine")) words(52, y + 5, (u8 *)"FINE", 9);
        else if (same(v, (u8 *)"look")) { box(12, y, 113, 27); ink = 0; words(20, y + 5, (u8 *)"LOOK AT THIS", 12); ink = 255; }
        else { edge(12, y, 112, 26, 100); words(28, y + 5, (u8 *)"CAN'T TELL", 10); }
        piece_at(t, health_rows[i], 2, 40); words_big(144, y - 3, t, 17);
        if (here) {
            line(144, y + 33, 144 + length(t) * 16, y + 33, 256); line(144, y + 34, 144 + length(t) * 16, y + 34, 256);
            gaze_at(144, y + 10);
        }
        piece_at(t, health_rows[i], 3, 950); wrapped(440, y, t, most, step / 16);
        if (i) line(12, y - 10, wide_ - 400, y - 10, 60);
    }
    u64 x = wide_ - 360; t[0] = 0; add_number(t, health_fine, 0); add(t, (u8 *)" fine, "); add_number(t, health_look, 0);
    add(t, (u8 *)" to look at, "); add_number(t, health_unknown, 0); add(t, (u8 *)" can't tell"); words(x, 240, t, 44); t[0] = 0;
    add(t, (u8 *)"tested "); add(t, health_when); words(x, 260, t, 44);
    bottom_line((u8 *)"up, down   t: test again   Tab: the drivers   Esc: leave");
}
// The second page: a list, and the words about the one you're on.
// who_words: who runs a part, in words.
u8 *who_words(u8 *w)
{
    if (same(w, (u8 *)"golem")) return (u8 *)"Golem's own"; if (same(w, (u8 *)"firmware")) return (u8 *)"the firmware";
    if (same(w, (u8 *)"nobody")) return (u8 *)"NOBODY YET"; return (u8 *)"needs none";
}
// drivers_page: every chip, and who looks after it.
void drivers_page()
{
    u8 t[1000]; u8 b[60]; u64 rows_ = (high - 100) / 16; if (health_on < health_top) health_top = health_on;
    if (health_on >= health_top + rows_) health_top = health_on - rows_ + 1;
    u64 most = (wide_ - 420) / 8; if (most > 118) most = 118; t[0] = 0; add(t, (u8 *)"WHO RUNS IT"); spaces(t, 16);
    add(t, (u8 *)"PART"); spaces(t, 52); add(t, (u8 *)"HOW HARD"); spaces(t, 64); add(t, (u8 *)"ITS NUMBERS");
    words(8, 52, t, most); line(8, 70, 8 + most * 8, 70, 128);
    for (u64 i = health_top; i < health_count && i < health_top + rows_; i++) {
        u64 y = 76 + (i - health_top) * 16; u8 *p = health_rows[i]; piece_at(b, p, 1, 18); t[0] = 0; add(t, who_words(b));
        spaces(t, 16); piece_at(b, p, 2, 34); add(t, b); spaces(t, 52); piece_at(b, p, 5, 11); add(t, b); spaces(t, 64);
        piece_at(b, p, 3, 50); add(t, b); spot(S_PART, i, 4, y, most * 8 + 8, 16); row(4, y, t, most, i == health_on);
        if (i == health_on) gaze_at(most * 8, y);
    }
    if (health_count) {
        u64 x = wide_ - 372; u8 *p = health_rows[health_on]; piece_at(b, p, 2, 40); words(x, 240, b, 44);
        line(x, 258, wide_ - 12, 258, 128); piece_at(b, p, 1, 18); t[0] = 0; add(t, (u8 *)"Runs it: "); add(t, who_words(b));
        words(x, 266, t, 44);
        piece_at(b, p, 5, 20); if (b[0]) { t[0] = 0; add(t, (u8 *)"A driver of our own: "); add(t, b); words(x, 282, t, 44); }
        piece_at(t, p, 4, 950); wrapped(x, 310, t, 43, 18);
    }
    bottom_line((u8 *)"up, down   t: test again   Tab: the health   Esc: leave");
}
// health_draw: the page that is open.
void health_draw()
{
    hide_w = 0; empty_page(); ink = 255; health_tabs();
    if (!health_count) words(16, 80, (u8 *)"Nothing was tested yet. Press t.", 60);
    else if (eye_page == 3) health_page();
    else drivers_page();
}
// health_key: 0 = it was for us.   1 = leave.   4 = test again.
u64 health_key(u64 k)
{
    if (k == UP && health_on) health_on--;
    if (k == DOWN && health_on + 1 < health_count) health_on++;
    if (k == PAGE_UP || k == HOME) health_on = 0;
    if ((k == PAGE_DOWN || k == END) && health_count) health_on = health_count - 1;
    if (k == ESC) return 1;
    if (lower(k) == 't') return 4;
    return 0;
}
// health_part: the name of this part, for a page of the guide about it.
void health_part(u8 *to, u64 i) { piece_at(to, health_rows[i], 2, 40); }
