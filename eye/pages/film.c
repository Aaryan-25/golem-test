// eye/pages/film.c: the page FILM: the last minute of what a room showed
// Mantle keeps it while a room runs (mantle/view/film.c), in memory (mantle/view/reel.c). Here it's looked at: one picture after the
// other, by hand, or as a film in its own time. Only what is different was kept, so each picture is made from the oldest one on.
//
// The page is only there while the setting "film-rooms" is on.
//
// A picture that doesn't fit is made smaller: several of its dots become one, and how many of them were white says how likely
// that one is white. Enter shows it dot for dot, as it was.
//
// WHAT STANDS IN A PICTURE COMES FROM THE ROOM. Here it's only dots and letters: nothing is ever done because of them.

u64 flm_on, flm_wish;  // the picture you're on (0 = the oldest); 1 = no such page, 2 = there is
u8 *flm_dots; u64 flm_is[3]; u64 flm_made, flm_of;         // the picture that was made: what it is, its number, and of which film
u64 flm_plays, flm_since, flm_from;                        // 1 = it plays: since when, and from which moment of the film
u64 flm_whole, flm_down, flm_right;                        // 1 = dot for dot, and how far it's moved
// film_page: is there such a page?
u64 film_page() { if (!flm_wish) flm_wish = 1 + reel_wish(); return flm_wish == 2; }
// film_count: how many pictures there are, the oldest one too.   film_time: when number i came.
u64 film_count(u64 f) { if (!f) return 0; return get64(f + RL_MANY) + (get64(f + RL_BASE) != 0); }
u64 film_time(u64 f, u64 i)
{
    if (get64(f + RL_BASE)) { if (!i) return get64(f + RL_BASE_TIME); i--; }
    return get64(reel_row(f, i) + RR_TIME);
}
// film_make: make picture number i. From the one that is there already, if that's an older one of the same film. 0 = it can't be.
u64 film_make(u64 f, u64 i)
{
    if (!flm_dots) flm_dots = take(REEL_OLD_SIZE);
    if (!flm_dots) return 0;
    u64 base = get64(f + RL_BASE) != 0; u64 next = flm_made + 1;
    if (flm_of != f || i < flm_made) {
        fill(flm_dots, 0, REEL_OLD_SIZE); fill((u8 *)flm_is, 0, 24); next = 0;
        if (base) { copy(flm_dots, (u8 *)f + REEL_OLD, REEL_OLD_SIZE); copy((u8 *)flm_is, (u8 *)f + RL_BASE, 24); next = 1; }
    }
    while (next <= i) { reel_lay(f, reel_row(f, next - base), flm_dots, (u64)flm_is); next++; }
    flm_made = i; flm_of = f; return reel_right(flm_is[0], flm_is[1], flm_is[2]);
}
// film_open: the page opens: the newest picture.   film_end: what was made is wiped.
void film_open()
{
    flm_plays = 0; flm_whole = 0; flm_down = 0; flm_right = 0; flm_of = 0; u64 n = film_count(reel_table()); flm_on = n - (n > 0);
    gaze_place(wide_ - 40, high - 46, 40);
}
void film_end() { if (flm_dots) fill(flm_dots, 0, REEL_OLD_SIZE); give(flm_dots); flm_dots = 0; flm_of = 0; }
// film_lit: is this dot of the picture white?
u64 film_lit(u64 x, u64 y) { return flm_dots[y * ((flm_is[1] + 7) / 8) + x / 8] >> (x & 7) & 1; }
// film_show: the picture, in a box of this size.
void film_show(u64 x, u64 y, u64 w, u64 h)
{
    u64 pw = flm_is[1]; u64 ph = flm_is[2]; ink = 255;
    if (flm_is[0] == REEL_LETTERS) {
        // (letters are written again, with Eye's own. Black ones on a bright ground are turned round)
        if (w < 644 || h < 400) return;
        x = x + (w - 640) / 2; y = y + (h - 400) / 2; edge(x - 2, y - 2, 643, 403, 100);
        for (u64 i = 0; i < 2000; i++) {
            u64 c = flm_dots[i * 2]; u64 a = flm_dots[i * 2 + 1]; u64 px = x + i % 80 * 8; u64 py = y + i / 80 * 16;
            if (!c) c = ' ';
            if (a >> 4 & 7) { box(px, py, 8, 16); ink = 0; }
            letter_(px, py, c, 1); ink = 255;
        }
        return;
    }
    if (flm_whole || (pw <= w && ph <= h)) {
        u64 sw = pw; u64 sh = ph; if (sw > w) sw = w;
        if (sh > h) sh = h;
        if (flm_down > ph - sh) flm_down = ph - sh;
        if (flm_right > pw - sw) flm_right = pw - sw;
        x = x + (w - sw) / 2; y = y + (h - sh) / 2;
        for (u64 j = 0; j < sh; j++) for (u64 i = 0; i < sw; i++) if (film_lit(i + flm_right, j + flm_down)) dot(x + i, y + j);
        if (pw <= w && ph <= h) edge(x - 1, y - 1, sw + 1, sh + 1, 100);
        return;
    }
    // smaller: each dot of ours stands for a little box of its
    u64 sw = w; u64 sh = ph * w / pw; if (sh > h) { sh = h; sw = pw * h / ph; }
    if (!sw || !sh) return;
    x = x + (w - sw) / 2; y = y + (h - sh) / 2; edge(x - 1, y - 1, sw + 1, sh + 1, 100);
    for (u64 j = 0; j < sh; j++) {
        u64 a = j * ph / sh; u64 b = (j + 1) * ph / sh; if (b == a) b++;
        for (u64 i = 0; i < sw; i++) {
            u64 c = i * pw / sw; u64 d = (i + 1) * pw / sw; if (d == c) d++;
            u64 n = 0; for (u64 v = a; v < b; v++) for (u64 u = c; u < d; u++) n = n + film_lit(u, v);
            dust(x + i, y + j, n * 256 / ((b - a) * (d - c)));
        }
    }
}
// film_seconds: a time as 12.3
void film_seconds(u8 *t, u64 ms) { add_number(t, ms / 1000, 0); add(t, (u8 *)"."); add_number(t, ms % 1000 / 100, 1); }
// film_draw: the whole page.
void film_draw()
{
    empty_page(); ink = 255; top_line(); u8 t[400]; t[0] = 0; u64 f = reel_table(); u64 n = film_count(f);
    if (!n) {
        words(16, 64, (u8 *)"There's no film yet.", 60);
        wrapped(16, 92, (u8 *)"Go into a room. While it runs, Golem looks at its picture five times a second and keeps the last minute. Press F12, and come back here. The room isn't asked, and doesn't notice.", wide_ / 8 - 6, 6);
        bottom_line((u8 *)"Tab: live   Esc: leave"); return;
    }
    if (flm_on >= n) flm_on = n - 1;
    u64 low = high - 62; if (film_make(f, flm_on)) film_show(4, 46, wide_ - 8, low - 48);
    else words(16, 64, (u8 *)"This picture can't be shown: there isn't enough memory.", 60);
    // below: a line for the whole minute, a mark for each picture, and the one you're on
    u64 first = film_time(f, 0); u64 end = get64(f + RL_CLOCK); u64 all = end - first; if (!all) all = 1;
    u64 bar = wide_ - 100; line(8, low + 8, 8 + bar, low + 8, 90);
    for (u64 i = 0; i < n; i++) {
        u64 x = 8 + (film_time(f, i) - first) * bar / all; line(x, low + 4, x, low + 12, 200);
        if (i == flm_on) box(x - (x > 1), low, 3, 17);
    }
    u8 b[64]; ear_text(b, (u8 *)f + RL_ROOM, 30);
    if (b[0]) {
        add(t, (u8 *)"Room "); add(t, b);
    } else add(t, (u8 *)"A room without a name");
    add(t, (u8 *)", picture "); add_number(t, flm_on + 1, 0); add(t, (u8 *)" of "); add_number(t, n, 0); add(t, (u8 *)", ");
    film_seconds(t, end - film_time(f, flm_on)); add(t, (u8 *)" seconds before the end. ");
    if (flm_is[0] == REEL_LETTERS) add(t, (u8 *)"Letters");
    else { add_number(t, flm_is[1], 0); add(t, (u8 *)" by "); add_number(t, flm_is[2], 0); }
    add(t, (u8 *)". The film has "); film_seconds(t, all); add(t, (u8 *)" seconds");
    if (get64(f + RL_EARLY) && all < REEL_MINUTE) add(t, (u8 *)": for more there was no room");
    words(8, high - 36, t, wide_ / 8 - 12);
    bottom_line((u8 *)"left, right   Space: play   Enter: its own size, then the arrows move it   Delete: throw the film away   Tab: live   Esc: leave");
}
// film_news: it plays: is the next picture due? At the end it stops.
u64 film_news()
{
    if (!flm_plays) return 0;
    u64 f = reel_table(); u64 n = film_count(f); if (flm_on + 1 >= n) { flm_plays = 0; return 0; }
    u64 now = flm_from + (ticks() - flm_since) / ticks_ms; u64 was = flm_on;
    while (flm_on + 1 < n && film_time(f, flm_on + 1) <= now) flm_on++;
    if (flm_on != was) stale = 1;
    return 1;
}
// film_key: 0 = it was for us.   1 = leave.
u64 film_key(u64 k)
{
    if (k == ESC) return 1;
    u64 f = reel_table(); u64 n = film_count(f); if (!n) return 0;
    if (k == ' ') {
        if (flm_plays) { flm_plays = 0; return 0; }
        if (flm_on + 1 >= n) flm_on = 0;
        flm_plays = 1; flm_since = ticks(); flm_from = film_time(f, flm_on); return 0;
    }
    flm_plays = 0;
    if (k == 13) { flm_whole = !flm_whole; flm_down = 0; flm_right = 0; return 0; }
    if (k == DELETE) { film_end(); reel_away(); flm_on = 0; return 0; }
    if (flm_whole) {
        if (k == UP) { if (flm_down > 64) flm_down = flm_down - 64; else flm_down = 0; return 0; }
        if (k == DOWN) { flm_down = flm_down + 64; return 0; }
        if (k == LEFT) { if (flm_right > 64) flm_right = flm_right - 64; else flm_right = 0; return 0; }
        if (k == RIGHT) { flm_right = flm_right + 64; return 0; }
    }
    if ((k == LEFT || k == UP) && flm_on) flm_on--;
    if (k == RIGHT || k == DOWN) flm_on++;
    if (k == PAGE_UP) { if (flm_on > 10) flm_on = flm_on - 10; else flm_on = 0; }
    if (k == PAGE_DOWN) flm_on = flm_on + 10;
    if (k == HOME) flm_on = 0;
    if (k == END || flm_on >= n) flm_on = n - 1;
    return 0;
}
