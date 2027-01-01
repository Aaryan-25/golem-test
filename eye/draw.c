// eye/draw.c: dots, lines, curves, words and boxes on the screen
//
// The picture is made in ordinary memory: one byte for each dot, 0 is black and 255 is white, and there is nothing in between.
// "Less bright" is made with fewer dots: that is what "light" means (0 to 256: how many of 256 dots are there), so it looks like
// dust.
// When the picture is finished, only what is different from the last one is handed to the firmware, which puts it on the screen.

u8 name_picture[16] = { 0xde, 0xa9, 0x42, 0x90, 0xdc, 0x23, 0x38, 0x4a, 0x96, 0xfb, 0x7a, 0xde, 0xd0, 0x80, 0x51, 0x6a };
u64 picture;                                               // the firmware's list for the picture
// the screen in dots (high: without the empty lines at the bottom, where the dent is)
u64 wide_, high;
// how many bytes one line of the picture takes (a round number above wide_)
u64 across;
// the picture being made, the one on the screen, and one that is drawn once and copied
u8 *page; u8 *shown; u8 *under;
u64 to_pixels;                                             // the same in the firmware's own way, 4 bytes for each dot

// draw_start: find the screen, and take the memory. 0 = this PC has no picture we can draw.
u64 draw_start()
{
    if (ask(boot, 320, (u64)name_picture, 0, (u64)&picture, 0, 0, 0)) return 0;
    u64 about = get64(get64(picture + 24) + 8); wide_ = get32(about + 4); u64 all = get32(about + 8);
    if (wide_ < 640 || all < 400) return 0;
    across = (wide_ + 7) / 8 * 8; high = all - lines_free * 19; u64 n = across * all;
    page = take(n); shown = take(n); under = take(n); to_pixels = (u64)take(n * 4);
    if (!page || !shown || !under || !to_pixels) return 0;
    // The empty lines at the bottom are never drawn, so what lay there before us would stay: a white frame, when Lantern was
    // white.
    u64 black = 0; firmware_function go = (firmware_function)get64(picture + 16);
    go(picture, (u64)&black, 0, 0, 0, 0, high, wide_, all - high, 0);
    fill(shown, 1, across * high); return 1;               // (1 is never used, so the first time everything is drawn)
}
// draw_end: give the pictures back.
void draw_end() { give(page); give(shown); give(under); give((u8 *)to_pixels); }

// copy_page: a whole picture, 8 dots at a time.   empty_page: all black.
void copy_page(u8 *to, u8 *from)
{
    u64 *a = (u64 *)to; u64 *b = (u64 *)from; u64 n = across * high / 8; for (u64 i = 0; i < n; i++) a[i] = b[i];
}
// empty_page: a black page.
void empty_page() { u64 *a = (u64 *)page; u64 n = across * high / 8; for (u64 i = 0; i < n; i++) a[i] = 0; }

// show_page: put it on the screen. For every strip of 16 lines, the part between the first and the last dot that changed.
void show_page()
{
    u64 *now = (u64 *)page; u64 *old = (u64 *)shown; u64 n = across / 8;
    firmware_function go = (firmware_function)get64(picture + 16);
    for (u64 strip = 0; strip < high; strip = strip + 16) {
        u64 first = n; u64 last = 0; u64 end = strip + 16; if (end > high) end = high;
        for (u64 y = strip; y < end; y++) {
            u64 at_ = y * n;
            for (u64 i = 0; i < n; i++) {
                if (now[at_ + i] == old[at_ + i]) continue;
                old[at_ + i] = now[at_ + i]; if (i < first) first = i;
                if (i > last) last = i;
                u8 *a = page + (at_ + i) * 8; u64 *q = (u64 *)(to_pixels + (at_ + i) * 32);
                for (u64 k = 0; k < 4; k++) q[k] = a[k * 2] * (u64)0x10101 | a[k * 2 + 1] * (u64)0x10101 << 32;
            }
        }
        if (first == n) continue;
        u64 x = first * 8; u64 w = (last - first + 1) * 8; if (x + w > wide_) w = wide_ - x;
        go(picture, to_pixels, 2, x, strip, x, strip, w, end - strip, across * 4);
    }
}

// THE STOPWATCH (as in lantern/start/clock.c): the processor counts its own ticks; one order (rdtsc) reads the count.
u8 order_ticks[10] = { 0x0f, 0x31, 0x48, 0xc1, 0xe2, 0x20, 0x48, 0x09, 0xd0, 0xc3 };
// where the order is, and how many ticks go into a thousandth of a second
u64 watch, ticks_ms;
// ticks: how many ticks the processor has counted since it was switched on.
u64 ticks() { firmware_function go = (firmware_function)watch; return go(0, 0, 0, 0, 0, 0, 0, 0, 0, 0); }
// watch_start: get the stopwatch ready, and measure how many ticks a thousandth of a second has.
u64 watch_start()
{
    if (ask(boot, 64, 1, 16, (u64)&watch, 0, 0, 0)) return 0;
    copy((u8 *)watch, order_ticks, 10); u64 t = ticks(); pause(20); ticks_ms = (ticks() - t) / 20; return ticks_ms > 0;
}

// ---- Dots
// Numbers here have no "below zero". A place left of the screen is a very big number instead, so "is it smaller than wide_"
// answers both.
u64 ink;                                                   // 255 = we draw white, 0 = we draw black
// nothing is drawn in this box (hide_w = 0: there is none): strings go behind it
u64 hide_x, hide_y, hide_w, hide_h;
// dot: one dot in the colour that "ink" says. Outside the screen, or in the box where nothing is drawn, nothing happens.
void dot(u64 x, u64 y)
{
    if (hide_w && x - hide_x < hide_w && y - hide_y < hide_h) return; if (x < wide_ && y < high) page[y * across + x] = (u8)ink;
}
// own_number: every dot has a number of its own from 0 to 255, always the same one.
u64 own_number(u64 x, u64 y)
{
    u64 h = (y * 0x9e3779b97f4a7c15 + x) * 0xbf58476d1ce4e5b9; h = (h ^ (h >> 31)) * 0x94d049bb133111eb; return h >> 56;
}
// dust: a dot, but only by chance: "light" says how likely.
void dust(u64 x, u64 y, u64 light) { if (light > own_number(x, y)) dot(x, y); }
// down: divide by 2 to the power n, also below zero.   part: a / b, where a may be below zero.
u64 down(u64 a, u64 n) { if (a >> 63) return 0 - ((0 - a) >> n); return a >> n; }
// part: a : b, also when a is below 0.
u64 part(u64 a, u64 b) { if (a >> 63) return 0 - (0 - a) / b; return a / b; }
// size_: how big it is, without the minus.
u64 size_(u64 a) { if (a >> 63) return 0 - a; return a; }

// line: from one place to another. It counts in 65536ths of a dot.
void line(u64 x, u64 y, u64 to_x, u64 to_y, u64 light)
{
    u64 a = to_x - x; u64 b = to_y - y; u64 n = size_(a); if (size_(b) > n) n = size_(b);
    if (!n) { dust(x, y, light); return; }
    if (n > 8000) return;
    a = part(a << 16, n); b = part(b << 16, n); x = (x << 16) + 32768; y = (y << 16) + 32768;
    for (u64 i = 0; i <= n; i++) { dust(x >> 16, y >> 16, light); x = x + a; y = y + b; }
}
// bend: a place on a curve that starts at a, leans towards b, and ends at c. t goes from 0 to 256.
u64 bend(u64 a, u64 b, u64 c, u64 t) { u64 r = 256 - t; return (r * r * a + 2 * r * t * b + t * t * c) >> 16; }
// curve: the whole curve, or the piece between t = from and t = to.
void curve(u64 ax, u64 ay, u64 bx, u64 by, u64 cx, u64 cy, u64 from, u64 to, u64 light)
{
    u64 x = bend(ax, bx, cx, from); u64 y = bend(ay, by, cy, from);
    for (u64 t = from; t < to;) {
        t = t + 6; if (t > to) t = to; u64 p = bend(ax, bx, cx, t); u64 q = bend(ay, by, cy, t); line(x, y, p, q, light); x = p;
        y = q;
    }
}
// thread: a string from one side to the other, like an S: flat at both ends.
void thread(u64 x, u64 y, u64 to_x, u64 to_y, u64 light)
{
    u64 m = (x + to_x) / 2; u64 h = (y + to_y) / 2; u64 a = (x + m) / 2; u64 b = (m + to_x) / 2;
    curve(x, y, a, y, m, h, 0, 256, light); curve(m, h, b, to_y, to_x, to_y, 0, 256, light);
}

// Boxes come in three kinds: full, only the edge, and one that turns black and white round.
// box: a full one.
void box(u64 x, u64 y, u64 w, u64 h) { for (u64 j = 0; j < h; j++) for (u64 i = 0; i < w; i++) dot(x + i, y + j); }
// box_dust: a soft grey box, made of single dots.
void box_dust(u64 x, u64 y, u64 w, u64 h, u64 light)
{
    for (u64 j = 0; j < h; j++) for (u64 i = 0; i < w; i++) dust(x + i, y + j, light);
}
// box_empty: wipe a box.
void box_empty(u64 x, u64 y, u64 w, u64 h) { u64 was = ink; ink = 0; box(x, y, w, h); ink = was; }
// edge: the four sides of a box.
void edge(u64 x, u64 y, u64 w, u64 h, u64 light)
{
    line(x, y, x + w, y, light); line(x, y + h, x + w, y + h, light); line(x, y, x, y + h, light);
    line(x + w, y, x + w, y + h, light);
}

// ---- Words
// letter_: one letter. big = how many dots for each dot of its shape.
void letter_(u64 x, u64 y, u64 c, u64 big)
{
    if (c < 32 || c > 126) c = '?';
    for (u64 half = 0; half < 2; half++) {
        u64 b = small_letters[(c - 32) * 2 + half]; if (!b) continue;
        for (u64 i = 0; i < 64; i++) if (b >> i & 1) {
            if (big == 1) dot(x + i % 8, y + i / 8 + half * 8); else box(x + i % 8 * big, y + (i / 8 + half * 8) * big, big, big);
        }
    }
}
// words: at most "most" letters of a text; if it's longer, the last two are dots.
void words(u64 x, u64 y, u8 *t, u64 most)
{
    u64 n = length(t); u64 cut = n > most; if (cut) n = most;
    for (u64 i = 0; i < n; i++) { u64 c = t[i]; if (cut && i + 2 >= n) c = '.'; letter_(x + i * 8, y, c, 1); }
}
// words_big: a text in letters of double size.
void words_big(u64 x, u64 y, u8 *t, u64 most) { for (u64 i = 0; t[i] && i < most; i++) letter_(x + i * 16, y, t[i], 2); }
// words_right: a text that ends at x.
void words_right(u64 x, u64 y, u8 *t) { words(x - length(t) * 8, y, t, 99); }
// words_turned: black letters on a white bar of w dots.
void words_turned(u64 x, u64 y, u8 *t, u64 most, u64 w)
{
    ink = 255; box(x, y, w, 16); ink = 0; words(x + 4, y, t, most); ink = 255;
}
// row: one row of a list; the one you are on is turned round.
void row(u64 x, u64 y, u8 *t, u64 most, u64 here)
{
    if (here) words_turned(x, y, t, most, most * 8 + 8); else words(x + 4, y, t, most);
}

// short_size: 512, 4.2K, 17M: a number of bytes in few letters.
void short_size(u8 *to, u64 n)
{
    if (n < 1000) { add_number(to, n, 0); return; }
    u8 *k = (u8 *)"K"; if (n >= 1000000) { n = n / 1000; k = (u8 *)"M"; }
    if (n >= 1000000) { n = n / 1000; k = (u8 *)"G"; }
    add_number(to, n / 1000, 0); if (n < 10000) { add(to, (u8 *)"."); add_number(to, n % 1000 / 100, 1); }
    add(to, k);
}
// spaces: fill a text up to n letters (or cut it there), so what comes next stands in a column.
void spaces(u8 *t, u64 n) { u64 k = length(t); while (k < n) { t[k] = ' '; k++; } t[n] = 0; }

// ---- Round things
// A full turn is 4096. sine and cosine give -16384 to 16384. One quarter is worked out at the start: each step turns a little
// further.
u64 quarter[257];
// turn_start: work out a quarter of a turn, once.
void turn_start()
{
    u64 c = 1073741824; u64 s = 0;
    for (u64 i = 0; i < 257; i++) {
        quarter[i] = (s + 32768) >> 16; u64 d = (c * 1073721611 - s * 6588356) >> 30; s = (s * 1073721611 + c * 6588356) >> 30;
        c = d;
    }
}
// quarter_at: look up the quarter circle, and between two entries take what lies between.
u64 quarter_at(u64 a)
{
    u64 i = a >> 2; if (i > 255) return quarter[256]; return quarter[i] + ((quarter[i + 1] - quarter[i]) * (a & 3) >> 2);
}
// sine: how high a point is that has gone the angle a around a circle. 4096 is once around.
u64 sine(u64 a)
{
    a = a & 4095; if (a < 1024) return quarter_at(a);
    if (a < 2048) return quarter_at(2048 - a);
    if (a < 3072) return 0 - quarter_at(a - 2048);
    return 0 - quarter_at(4096 - a);
}
// cosine: the same for how far to the right.
u64 cosine(u64 a) { return sine(a + 1024); }
u64 mid_x, mid_y;                                          // the middle of the ring
// round_x: where the point at angle a, r dots from the middle of the ring, lies from left to right. (round_y: from top to
// bottom.)
u64 round_x(u64 a, u64 r) { return mid_x + down(cosine(a) * r, 14); }
// round_y: how high a point lies at angle a, r steps from the middle.
u64 round_y(u64 a, u64 r) { return mid_y + down(sine(a) * r, 14); }
// arc: a piece of a circle.   ray: a line outwards.
void arc(u64 a, u64 to, u64 r, u64 light)
{
    u64 step = 640 / (r + 1) + 1; if (step > 3) step = 3;
    while (a <= to) { dust(round_x(a, r), round_y(a, r), light); a = a + step; if (r > 330) a = a - step + 1; }
}
// ray: a line from the middle outwards.
void ray(u64 a, u64 from, u64 to, u64 light) { line(round_x(a, from), round_y(a, from), round_x(a, to), round_y(a, to), light); }
