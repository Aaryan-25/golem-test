// crt: your text on a modern flat CRT: fine lines and a soft glow
// touches: drawn, open, end
// key: switch = none  The CRT on or off
// setting: look = white [white|golem|amber|green]  white: a soft white glow, as he chose. golem: pure black and white. The others have a colour
// setting: glow = soft [off|soft|strong]  The light around the letters
// setting: lines = fine [off|fine|strong]  The lines of the screen, through the letters
// setting: start = on [on|off]  Is it on when a text is opened?
// info: The glass is flat: nothing is bent, so every letter stays where it is and can be read.
// info: Only the open text gets it, not the menus. Is this PC too slow for it? Then it says so, and goes off by itself.

// HOW IT WORKS. The firmware has drawn the letters. We read those dots back, work out what each should look like, and put them
// back.
// The next time a line is drawn again, the firmware's new letters lie beside dots of ours. So every dot must say what it is, or
// our own glow would be taken for a letter and glow too. The two lowest bits of its blue tell it (nobody can see them):
//   3 = a bright letter   1 = a dim letter   0 or 2 = no letter: black, or our glow
// The firmware's own dots have the same red, green and blue; ours never do, except pure white and pure black, and there both say
// the same.
enum { HIGH = 19, WIDE = 8, REACH = 3 };  // how big a letter is in dots, and how far the glow reaches (and a dot more)
enum { NONE = 0, DIM_ONE = 1, BRIGHT_ONE = 3 };

u64 on; u64 slow;
u64 gop, blit;                                             // the firmware's picture part, and its order that carries dots
u64 dots_wide, dots_high, left_, top_, across, down_;      // the screen; where the letters begin; how many dots they have
u8 *dots; u8 *kind; u8 *made;                              // the dots we read, what each is, and what we put back

// The stopwatch: the processor's own count (rdtsc, written the way the processor reads it, in memory that may be run).
u8 watch_code[10] = { 0x0f, 0x31, 0x48, 0xc1, 0xe2, 0x20, 0x48, 0x09, 0xd0, 0xc3 };
u64 watch, tick_ms;
u64 now_ticks() { firmware_function go = (firmware_function)watch; return go(0, 0, 0, 0, 0, 0, 0, 0, 0, 0); }

u64 get_ready()                                            // 1 = all is there
{
    if (made) return 1;
    u64 p = 0; if (ask(boot, 320, (u64)name_screen, 0, (u64)&p, 0, 0, 0)) return 0;
    gop = p; blit = get64(p + 16); u64 about = get64(get64(p + 24) + 8);
    dots_wide = get32(about + 4); dots_high = get32(about + 8);
    if (dots_wide < columns * WIDE || dots_high < all_rows * HIGH || dots_wide > 4000 || dots_high > 3000) return 0;
    left_ = (dots_wide - columns * WIDE) / 2; top_ = (dots_high - all_rows * HIGH) / 2;
    across = (columns - 1) * WIDE; down_ = rows * HIGH;
    if (!watch) {
        if (ask(boot, 64, 1, 16, (u64)&watch, 0, 0, 0)) {
            watch = 0;
            return 0;
        }
        copy((u8 *)watch, watch_code, 10); u64 t = now_ticks(); pause(10);
        tick_ms = (now_ticks() - t) / 10 + 1;
    }
    u64 n = (across + 2 * REACH) * (down_ + 2 * REACH); dots = take(n * 4); kind = take(n); made = take(n * 4);
    if (dots && kind && made) return 1;
    give(dots); give(kind); give(made); dots = 0; kind = 0; made = 0; return 0;
}

// kind_of: what is this dot?
u64 kind_of(u64 d)
{
    u64 b = d & 255; u64 g = d >> 8 & 255; u64 r = d >> 16 & 255;
    if (r == g && g == b) { if (r >= 0x70) return BRIGHT_ONE; if (r >= 0x20) return DIM_ONE; return NONE; }      // the firmware's
    b = b & 3; if (b == 2) return NONE; return b;          // ours
}
// shade: this colour, so bright (256 = all of it), with its kind in the lowest bits.
u64 shade(u64 colour_, u64 light, u64 what)
{
    u64 r = (colour_ >> 16 & 255) * light / 256; u64 g = (colour_ >> 8 & 255) * light / 256;
    u64 b = (colour_ & 255) * light / 256;
    b = (b & 252) | what; if (r == g && g == b) { if (r < 255) r++; else g--; }
    return r << 16 | g << 8 | b;
}

// paint_rows: the rows of letters from "from" up to "to" get their CRT.
//   The glow of a letter reaches into the rows above and under it, so a few dots more are read and put back there too.
void paint_rows(u64 from, u64 to)
{
    if (to > rows) to = rows;
    if (from >= to) return;
    u8 *look = setting((u8 *)"look"); u64 pure = look[0] == 'g' && look[1] == 'o'; u64 colour_ = 0xf2efe6;
    if (look[0] == 'a') colour_ = 0xffb000;
    if (look[0] == 'g' && !pure) colour_ = 0x33ff66;
    u64 y0 = from * HIGH; if (from && !pure) y0 = y0 - REACH;
    u64 y1 = to * HIGH; if (to < rows && !pure) y1 = y1 + REACH;
    // read: a few dots more all around, as far as the screen goes
    u64 up = REACH; if (top_ + y0 < up) up = top_ + y0;
    u64 under = REACH; if (top_ + y1 + under > dots_high) under = dots_high - top_ - y1;
    u64 side = REACH; if (left_ < side) side = left_;
    u64 w = across + 2 * side; if (left_ + across + side > dots_wide) w = across + side;
    u64 h = y1 - y0 + up + under; firmware_function go = (firmware_function)blit; u64 each = w * 4;
    if (go(gop, (u64)dots, 1, left_ - side, top_ + y0 - up, 0, 0, w, h, each)) { on = 0; return; }
    for (u64 i = 0; i < w * h; i++) kind[i] = (u8)kind_of(get32((u64)dots + i * 4) & 0xffffff);
    u8 *t = setting((u8 *)"glow"); u64 glow = 1; if (t[0] == 'o') glow = 0; if (t[0] == 's' && t[1] == 't') glow = 2;
    t = setting((u8 *)"lines"); u64 lines = 1; if (t[0] == 'o') lines = 0; if (t[0] == 's') lines = 2;
    u64 bright = shade(colour_, 256, BRIGHT_ONE); u64 bright_line = shade(colour_, 150, BRIGHT_ONE);
    u64 dim = shade(colour_, 110, DIM_ONE); u64 dim_line = shade(colour_, 70, DIM_ONE);
    u64 near_ = shade(colour_, 40 * glow, NONE); u64 far_ = shade(colour_, 18 * glow, NONE);
    if (lines == 2) {
        bright_line = shade(colour_, 100, BRIGHT_ONE); dim_line = shade(colour_, 45, DIM_ONE);
    }
    u64 out_w = w - 2 * side; if (w == across + side) out_w = across;
    // busy: which rows of letters have a letter in them? (Behind the last letter of a row there's glass too, but it would look
    // torn. So all or nothing.)
    u8 busy[256]; fill(busy, 0, 256);
    if (pure) for (u64 y = 0; y < y1 - y0; y++) for (u64 x = 0; x < out_w; x++) if (kind[(y + up) * w + side + x]) busy[y / HIGH] = 1;
    for (u64 y = 0; y < y1 - y0; y++) {
        u8 *k = kind + (y + up) * w + side; u64 sy = top_ + y0 + y; u64 line = 0; if (lines) { if (sy % 3 == 2) line = 1; }
        u64 above = y + up >= 2; u64 below = y + up + 2 < h;
        for (u64 x = 0; x < out_w; x++) {
            u64 sx = left_ + x; u64 d = 0; u64 what = k[x];
            if (what && pure) {
                // Pure black and white: the letters stay exactly as they are, so they're as easy to read as without it. Only
                // strong lines go through them.
                d = 0xffffff; if (what == DIM_ONE) d = 0x555555;
                if (line && lines == 2 && (sx + sy / 3) % 2 == 0) d = what;
            }
            else if (what) {
                if (what == DIM_ONE) {
                    d = dim;
                    if (line) d = dim_line;
                } else {
                    d = bright;
                    if (line) d = bright_line;
                }
            }
            else if (pure) {
                // The glass itself: fine rows of single white dots, far apart, and only where there is no text: never in a row
                // beside letters, or they'd look like full stops.
                if (glow && lines && !busy[y / HIGH] && sy % 4 == 2
                    && (sx + (sy / 4) % 2 * (8 / glow)) % (16 / glow) == 0) d = 0xfffffe;
            }
            else if (glow && above && below) {
                // How near is the next bright dot? 1 = right beside, 2 = one further
                u64 a = 0; u64 far_away = x + 2 < out_w + side && x + side >= 2;
                if (k[x + 1] == BRIGHT_ONE || (x + side && *(k + x - 1) == BRIGHT_ONE) || k[x + w] == BRIGHT_ONE
                    || *(k + x - w) == BRIGHT_ONE) a = 1;
                else if (far_away && (k[x + 2] == BRIGHT_ONE || *(k + x - 2) == BRIGHT_ONE || k[x + 2 * w] == BRIGHT_ONE
                    || *(k + x - 2 * w) == BRIGHT_ONE || k[x + w + 1] == BRIGHT_ONE || k[x + w - 1] == BRIGHT_ONE
                    || *(k + x - w + 1) == BRIGHT_ONE || *(k + x - w - 1) == BRIGHT_ONE)) a = 2;
                if (a == 1) d = near_;
                if (a == 2 || (line && a)) d = far_;
            }
            put32((u64)made + (y * out_w + x) * 4, d);
        }
    }
    go(gop, (u64)made, 2, 0, 0, left_, top_ + y0, out_w, y1 - y0, out_w * 4);
}

// touch: the switch, and the moment after each picture: that is when the old screen's glow is laid over it.
void touch(u64 when, u64 what)
{
    if (when == WHEN_END) {
        give(dots); give(kind); give(made); dots = 0; kind = 0; made = 0;
        if (watch) ask(boot, 72, watch, 0, 0, 0, 0, 0);
        watch = 0;
        return;
    }
    if (when == WHEN_OPEN && !slow) on = setting_is((u8 *)"start", (u8 *)"on");
    if (when == WHEN_SETTINGS) redraw();
    if (when == WHEN_ACTION) { on = 1 - on; slow = 0; redraw(); if (!on) tell((u8 *)"CRT off"); return; }
    if (when != WHEN_DRAWN || !on) return;
    if (!get_ready()) { on = 0; tell((u8 *)"crt: this PC doesn't let us read its screen"); return; }
    u64 from = what & 255; u64 to = what >> 8 & 255; u64 t = now_ticks(); paint_rows(from, to);
    if (what >> 16) paint_rows(rows - 1, rows);
    // One line should take no time you can feel. Too slow a few times? Off, and say so.
    u64 ms = (now_ticks() - t) / tick_ms; if (to - from <= 3 && ms > 60) slow++;
    if (slow > 2) {
        on = 0; redraw(); u8 b[90]; b[0] = 0; add(b, (u8 *)"crt: too slow here (");
        add_number(b, ms, 0); add(b, (u8 *)" ms for a line), so it's off"); tell(b);
    }
}
