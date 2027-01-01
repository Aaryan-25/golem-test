// bigspider: the big spider walks over your text, and hunts the pointer
// touches: pointer, end
// scripts: eye/letters.c eye/draw.c spider/maths.c spider/marks.c spider/body.c spider/shape.c spider/picture.c spider/hunt.c
// key: switch = none  The spider on or off
// setting: size = big [small|big|huge]  How big it is
// setting: stays = 6 [1..60]  How many seconds it waits for you to move the pointer again, before it runs off
// info: Move the pointer, and it comes running in from the side. It stops just behind the pointer. Clicking and marking work as always.
// info: Start to type, and it is out of your way at once. It never touches your text. Off: then the pointer is the small spider.

// HOW IT WORKS. It is the spider of the program Spider: the line "scripts:" above brings its own scripts along, so there is only
// one spider to look after.
// It may never leave anything behind on your text. So for each picture:
//   1. "clean" is the screen without a spider. A line of it is read from the screen the first time the spider comes there, and not again
//   2. the spider and the pointer are drawn on a page of their own (eye/draw.c): 0 = you see through, 1 = black, 255 = white
//   3. the place where it was and the place where it is go to the screen in one go, page over clean. So nothing flickers
// Before Needle draws anything itself, it says "away" (what = 0): then the clean dots go back, and all that was read is
// forgotten.
u64 off_, slow, ready;                                     // ready: 0 = not begun, 1 = all is there, 2 = it can't
u8 *clean; u8 *made; u8 *known;  // the screen without it; what goes to the screen; and which lines of clean are read
// what is on the screen now: 0 = the spider, 1 = the pointer. (w 0 = not there)
u64 old_x[2]; u64 old_y[2]; u64 old_w[2]; u64 old_h[2];
u64 alive, lonely, last;  // is it here; how long the pointer is gone (thousandths of a second); when was the last picture

// get_ready: take the memory for the pictures once. If something is missing, the big spider simply doesn't come.
u64 get_ready()
{
    if (ready) return ready == 1;
    ready = 2; if (!draw_start()) return 0;
    if (!watch_start()) return 0;
    clean = take(wide_ * high * 4); made = take(wide_ * high * 4); known = take(high); if (!clean || !made || !known) return 0;
    fill(page, 0, across * high); fill(known, 0, high); ground_wide = wide_; ground_high = high; if (!letters_start()) return 0;
    turn_start(); dice = ticks() | 1; ready = 1;       // (turn_start: the table of sines. Without it all legs lie in a heap)
    return 1;
}
// carry: a piece between the screen and one of our pictures. how 1 = from the screen, 2 = to it.
u64 carry(u8 *dots, u64 how, u64 x, u64 y, u64 w, u64 h)
{
    firmware_function go = (firmware_function)get64(picture + 16);
    return go(picture, (u64)dots, how, x, y, x, y, w, h, wide_ * 4);
}
// know: these lines of the clean screen are needed.
void know(u64 y, u64 h)
{
    u64 end = y + h;
    while (y < end) {
        if (known[y]) {
            y++; continue;
        }
        u64 n = 1;
        while (y + n < end && !known[y + n]) n++;
        carry(clean, 1, 0, y, wide_, n); fill(known + y, 1, n); y = y + n;
    }
}
// away: the clean dots go back.
void away()
{
    for (u64 i = 0; i < 2; i++) { if (old_w[i]) carry(clean, 2, old_x[i], old_y[i], old_w[i], old_h[i]); old_w[i] = 0; }
    fill(known, 0, high); last = 0;
}

// put: picture i is this big and here now: take back the last one, and show this one, both in one piece.
void put(u64 i, u64 x, u64 y, u64 w, u64 h)
{
    // Cut off what lies outside the screen. (Below 0 is a very big number here.)
    if (x >> 63) {
        w = w + x; x = 0;
    }
    if (y >> 63) {
        h = h + y; y = 0;
    }
    if (w >> 63 || h >> 63 || x >= wide_ || y >= high) {
        w = 0; h = 0;
    }
    if (x + w > wide_) w = wide_ - x; if (y + h > high) h = high - y; if (!w || !h) { w = 0; h = 0; }
    // The piece to draw has to cover both: where it was, and where it is.
    u64 a = x; u64 b = y; u64 to_x = x + w; u64 to_y = y + h;
    if (old_w[i]) {
        if (!w) {
            a = old_x[i]; b = old_y[i]; to_x = a; to_y = b;
        }
        if (old_x[i] < a) a = old_x[i];
        if (old_y[i] < b) b = old_y[i];
        if (old_x[i] + old_w[i] > to_x) to_x = old_x[i] + old_w[i];
        if (old_y[i] + old_h[i] > to_y) to_y = old_y[i] + old_h[i];
    }
    // Remember the new place.
    old_x[i] = x; old_y[i] = y; old_w[i] = w; old_h[i] = h; if (to_x == a || to_y == b) return;
    know(b, to_y - b);
    // First the text as it was, then the spider on it, and all of it to the screen in one go, so nothing flickers.
    for (u64 v = b; v < to_y; v++) {
        u8 *p = page + v * across; u64 at_ = (v * wide_ + a) * 4; copy(made + at_, clean + at_, (to_x - a) * 4);
        for (u64 u = a; u < to_x; u++) if (p[u]) {
            if (p[u] == 255) put32((u64)made + (v * wide_ + u) * 4, 0xffffff);
            else put32((u64)made + (v * wide_ + u) * 4, 0);
        }
    }
    carry(made, 2, a, b, to_x - a, to_y - b);
}
// wipe: take the spider's last place out of the picture.
void wipe(u64 i) { for (u64 v = 0; v < old_h[i]; v++) fill(page + (old_y[i] + v) * across + old_x[i], 0, old_w[i]); }

// arrow: the exact place you point at. A small white arrow with a black edge.
void arrow(u64 x, u64 y)
{
    for (u64 v = 0; v < 16; v++) for (u64 u = 0; u <= v * 3 / 4 && u < 12; u++) {
        if (v > 11 && u > 5) continue;
        ink = 255;
        if (!u || u + 1 > v * 3 / 4 || v == 15 || (v > 11 && u == 5)) ink = 1;
        dot(x + u, y + v);
    }
}
enum { ROOM = 30 };                                        // so far its hairs and sparks reach beyond its letters
// one_picture: "ms" went by. here: the pointer is on the screen, at x, y.
void one_picture(u64 x, u64 y, u64 here, u64 ms)
{
    if (here) lonely = 0; else lonely = lonely + ms;
    if (!alive && here) {                                  // it comes from the side that is further away
        u64 from = wide_ + 150; if (x > wide_ / 2) from = 0 - 150; spider_new(from * ONE, y * ONE); alive = 1;
        if (setting_is((u8 *)"size", (u8 *)"small")) it[BIG] = num(500);
        else if (setting_is((u8 *)"size", (u8 *)"huge")) it[BIG] = num(1400);
        else it[BIG] = num(900);
    }
    if (alive && lonely > setting_number((u8 *)"stays") * 1000) {      // enough: it runs off to the nearest side
        u64 to = 0 - 400;
        if (below(wide_ / 2 * ONE, it[AT_X])) to = wide_ + 400;
        u64 time = ms * ONE / 1000;
        for (u64 i = 0; i < 2; i++) spider_live(time / 2, to * ONE, it[AT_Y], 1100 * ONE, 0, num(800), 0);
        if (it[AT_X] >> 63 && dot_of(0 - it[AT_X]) > 330) alive = 0;
        if (!(it[AT_X] >> 63) && dot_of(it[AT_X]) > wide_ + 330) alive = 0;
    }
    else if (alive) {
        it[POINT_X] = x * ONE; it[POINT_Y] = y * ONE; it[PULL_X] = it[POINT_X];
        it[PULL_Y] = it[POINT_Y]; it[ALONE] = 0; it[MAY_GRAB] = 0; hunt(ms * ONE / 1000);
    }
    u64 a = 0; u64 b = 0; u64 w = 0; u64 h = 0;
    if (alive) {
        shape_all(); if (grid_place()) {
            spider_paint(); ink = 1;                       // black under each letter, or it could not be told from your text
            for (u64 v = 0; v < grid_high / 2; v++) for (u64 u = 0; u < grid_wide / 2; u++) if (letter_for(u,
                v)) box(grid_x + u * CELL_WIDE, grid_y + v * CELL_HIGH, CELL_WIDE, CELL_HIGH);
            ink = 255; letters_draw(); threads_draw(0); a = grid_x - ROOM; b = grid_y - ROOM;
            w = grid_wide / 2 * CELL_WIDE + ROOM * 2; h = grid_high / 2 * CELL_HIGH + ROOM * 2;
        }
    }
    if (here) arrow(x, y);
    // Where the two lie over each other, both must know of both: so first the spider goes out with the arrow on it, then the
    // arrow with the spider under it.
    put(0, a, b, w, h); if (here) put(1, x, y, 12, 16); else put(1, 0, 0, 0, 0); wipe(0); wipe(1);
}

// touch: when it begins and ends, and at every moment without a key: that is when the spider takes a step. At a letter it's gone.
void touch(u64 when, u64 what)
{
    if (when == WHEN_END) {
        if (clean) {
            give(clean); give(made); give(known); give(grid); give((u8 *)row_left);
            give((u8 *)row_right);
        }
        if (page) draw_end();
        give((u8 *)watch);
        clean = 0; page = 0; watch = 0; ready = 2; return;
    }
    if (when == WHEN_ACTION) {
        off_ = !off_; slow = 0;
        if (off_) tell((u8 *)"the spider is off");
        else tell((u8 *)"the spider is on: move the pointer");
        return;
    }
    if (when != WHEN_POINTER || off_ || !get_ready()) return;
    if (!what) { away(); return; }
    u64 here = what >> 32 & 1; if (!here && !alive) { away(); return; }
    // (skip: yes, I draw the pointer)
    skip(); u64 t = ticks(); u64 ms = 33; if (last) { ms = (t - last) / ticks_ms; if (ms < 30) return; if (ms > 60) ms = 60; }
    last = t; one_picture(what & 65535, what >> 16 & 65535, here, ms);
    // Too slow a picture, again and again? Then it goes, and says so: the pointer must never drag.
    ms = (ticks() - t) / ticks_ms; if (ms > 60) slow++; else if (slow) slow--;
    if (slow > 25) {
        away(); off_ = 1; u8 w[90]; w[0] = 0; add(w, (u8 *)"spider: too slow on this PC (");
        add_number(w, ms, 0); add(w, (u8 *)" ms for a picture), so it's off"); tell(w);
    }
}
