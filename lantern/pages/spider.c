// lantern/pages/spider.c: the alert: the spider made of letters brings the words
//
// It is the spider of the program Spider, with the same legs and the same letters (spider/). It comes along the floor from the
// left, runs up the wall to where the words begin, and writes them: they appear behind it while it walks along. Then it sits down
// under them. After a while, or when you press a key, it runs back over them, takes them away, and leaves along the floor. For
// small things only one leg comes out, and taps on the text box, with the words in it.
// (The one before was made of sand: old/lantern-sand-spider.)

enum { SPIDER_MOST = 24000 };
enum { AWAY = 0, COMING = 1, WRITING = 2, WORDS = 3, TAKING = 4, LEAVING = 5 };
u64 spider_clock;                                  // what it's doing, and for how long, in thousandths of a second
u64 *spider_x, *spider_y; u64 spider_dots;                 // the words' places (in 16ths of a dot)
u64 written;                                               // the words are there up to this dot
u64 words_left, words_end, words_y;                        // where they begin and end, and their middle, in dots

// spider_ready: memory for its picture, once. 0 = there isn't enough.
u64 spider_ready()
{
    if (grid) return row_left && row_right;
    ground_wide = fine_wide; ground_high = fine_high;
    return letters_start();
}
// spider_gone: away at once, because you opened something.
void spider_gone() { spider = AWAY; hole_on = 0; }

// alert: call the spider, with one or two words to write.
void alert(u8 *words)
{
    if (spider || !motion || !spider_ready()) return;
    if (!spider_x) { spider_x = (u64 *)take(SPIDER_MOST * 8); spider_y = (u64 *)take(SPIDER_MOST * 8); }
    if (!spider_x || !spider_y || !form_start()) return;
    // The words stand at the right of the menu, or as far left as they must.
    u64 w = word_wide(words); u64 from = menu_left + menu_wide + 10; u64 x = 10;
    if (wide_ > w + 20) {
        x = wide_ - w - 10;
        if (from + w + 10 < wide_) x = from + (wide_ - from - w) / 2;
    }
    u64 y = bar_top / 4 - 24; word_dots(words, x, y, 0); spider_dots = new_count;
    if (spider_dots > SPIDER_MOST) spider_dots = SPIDER_MOST;
    if (!spider_dots) return;
    for (u64 i = 0; i < spider_dots; i++) { u64 k = (i * 7919) % new_count; spider_x[i] = new_x[k]; spider_y[i] = new_y[k]; }
    words_left = x * 2; words_end = (x + w) * 2; words_y = y * 2 + 28; hole_x = words_left; hole_wide = w * 2; hole_y = y * 2;
    spider_new(0 - 150 * ONE, (floor_line + 50) * ONE); it[BIG] = num(600); it[FACES] = 0 - num(1200); it[TAIL] = it[FACES];
    for (u64 n = 0; n < 8; n++) {
        u64 *l = it + LEGS + n * LEG;
        next_to(rest_ahead[n / 2] * it[BIG], on_side(n, rest_side[n / 2]) * it[BIG]);
        l[FOOT_X] = near_x; l[FOOT_Y] = near_y;
    }
    for (u64 i = 0; i < SCARS; i++) scars[i * SCAR + S_LIFE] = 0;
    for (u64 i = 0; i < SLIVERS; i++) slivers[i * SLIVER + V_LIFE] = 0;
    written = 0; spider = COMING; spider_clock = 0;
}
// notice: something small happened: one leg of the spider comes out, and taps on the box. The words stand in the box as long as
// it is there (bar_text, lantern/box/box.c).
void notice(u8 *words)
{
    if (!motion || leg_clock || spider || !spider_ready()) return;
    if (!leg_may) return;
    put_text(leg_words, words, BAR_WIDE - 1); if (!leg_talks) leg_words[0] = 0; leg_clock = LEG_LONG;
}
// alert_away: a key was pressed: it may go.
void alert_away() { if (spider == WORDS && spider_clock > 300) { spider = TAKING; spider_clock = 0; } }

// spider_to: it goes there (in dots), at most this fast. 1 = it's nearly there.
u64 spider_to(u64 x, u64 y, u64 fast, u64 anger, u64 ms)
{
    u64 time = ms * ONE / 1000; x = x * ONE; y = y * ONE;
    spider_live(time / 2, x, y, fast * ONE, 0, anger, 0);
    spider_live(time - time / 2, x, y, fast * ONE, 0, anger, 0); scars_fade(time);
    return far_(x - it[AT_X], y - it[AT_Y]) < 24 * ONE;
}

// leg_draw: the one leg, made of letters: from below the screen, over a high knee, to the thread. Every place of the spider is
// put onto this leg, so the small picture is just big enough for it, and only the leg is painted.
void leg_draw(u64 x0, u64 y0, u64 x1, u64 y1, u64 x2, u64 y2)
{
    it[BIG] = num(900);
    for (u64 p = 0; p < P_COUNT; p++) { place_x[p] = x1 * ONE; place_y[p] = y1 * ONE; }
    place_x[P_CHEST] = x0 * ONE; place_y[P_CHEST] = y0 * ONE; place_x[P_LEGS + 2] = x1 * ONE;
    place_y[P_LEGS + 2] = y1 * ONE; place_x[P_LEGS + 4] = x2 * ONE; place_y[P_LEGS + 4] = y2 * ONE;
    place_x[P_LEGS + 3] = (x1 + (x2 - x1) * 5 / 8 + 8) * ONE; place_y[P_LEGS + 3] = toward(y1 * ONE, y2 * ONE, num(500));
    if (!grid_place()) return;
    fill(grid, 0, grid_wide * grid_high);
    leg_piece(P_CHEST, P_LEGS + 2, num(3000), num(2000), DEEP_RED); leg_piece(P_CHEST, P_LEGS + 2, num(1800), num(1200), PALE);
    leg_piece(P_LEGS + 2, P_LEGS + 3, num(2200), num(1400), DEEP_RED);
    leg_piece(P_LEGS + 2, P_LEGS + 3, num(1200), num(700), GREY);
    leg_piece(P_LEGS + 3, P_LEGS + 4, num(1500), num(500), RED);
    ball(P_LEGS + 2, 2, WHITE); ball(P_LEGS + 4, 1, PINK); letters_draw();
}

// spider_shadow: the shadow of the spider on the lit wall. The spider is nearer to you than the wall, so its shadow is bigger
// than itself and lies further away from the lantern: every cell of its small picture (grid) is put "long_" 256ths further from
// the lantern, and is that much bigger. The words stay lit.
void spider_shadow(u64 long_)
{
    u64 cx = lamp_x / 8; u64 cy = lamp_y / 8; if (!lamp_on) return;
    u64 w = 3 * long_ / 256 + 2; u64 h = 9 * long_ / 512 + 2;
    for (u64 b = 0; b < grid_high; b++) for (u64 a = 0; a < grid_wide; a++) {
        if (grid[b * grid_wide + a] < 30) continue;
        u64 x = cx + down((grid_x + a * 3 - cx) * long_, 8); u64 y = cy + down((grid_y + b * 9 / 2 - cy) * long_, 8);
        if (!(y >> 63) && y > floor_line) y = floor_line + (y - floor_line) / 2;      // on the floor it lies flatter
        for (u64 j = 0; j < h; j++) for (u64 i = 0; i < w; i++) if (x + i < fine_wide && y + j < fine_high
            && !solid[(y + j) * fine_wide + x + i]) cells[(y + j) * fine_wide + x + i] = 0;
    }
}

// spider_draw: one picture further. The answer: is it out?
u64 spider_draw(u64 ms)
{
    if (leg_clock) {                                       // ---- the one leg
        if (leg_clock > ms) leg_clock = leg_clock - ms; else leg_clock = 0;
        u64 t = LEG_LONG - leg_clock; u64 e = 4096;
        if (t < 600) e = eases[t * 1024 / 600];
        if (t + 700 > LEG_LONG) e = eases[(LEG_LONG - t) * 1024 / 700];
        u64 tap = 0;
        if (t > 600 && t < 1300) {
            tap = wave((t - 600) * 1024 / 350);
            if (tap >> 63) tap = 0;
            tap = tap >> 4;
        }
        if (t > 640 && t < 640 + ms + 1) pluck = 1800;
        u64 x2 = bar_left() - 4; u64 y2 = bar_base - tap; u64 x0 = 40; u64 y0 = fine_high + 60;
        x2 = x0 + less((x2 - x0) * e, 12); y2 = y0 + less((y2 - y0) * e, 12);
        // the knee stands high
        u64 x1 = less(x0 + x2, 1) - 40; u64 y1 = less(y0 + y2, 1) - less(110 * e, 12); leg_draw(x0, y0, x1, y1, x2, y2);
    }
    hole_on = 0; if (!spider) return leg_clock != 0;
    spider_clock = spider_clock + ms; u64 x = dot_of(it[AT_X]);
    // First only its shadow comes: it creeps along the floor and up the lit wall, and you don't see yet what throws it.
    u64 hidden = spider == COMING && spider_clock < 1500 && lamp_on;
    if (hidden) spider_to(menu_left * 2 + 330, floor_line + 20, 420, num(700), ms);
    else if (spider == COMING && spider_to(words_left - 40, words_y, 1150, num(800), ms)) { spider = WRITING; spider_clock = 0; }
    else if (spider == WRITING) {                          // along the words; they are there as far as its back part has passed
        u64 there = spider_to(words_end + 30, words_y, 760, ONE, ms);
        if (x > words_left + 60 && x - 60 > written) written = x - 60;
        if (there || spider_clock > 6000) { written = fine_wide; spider = WORDS; spider_clock = 0; }
    }
    else if (spider == WORDS) {                            // under them, looking up
        it[POINT_X] = (words_left + words_end) / 2 * ONE; it[POINT_Y] = words_y * ONE;
        spider_to((words_left + words_end) / 2, words_y + 150, 700, num(550), ms);
        if (spider_clock > spider_long) { spider = TAKING; spider_clock = 0; }
    }
    else if (spider == TAKING) {                           // first to their end, then back over them
        // It writes: up to where it has walked, the letters are there.
        if (written > words_end) {
            if (spider_to(words_end, words_y, 1500, ONE, ms) || spider_clock > 2500) {
                written = words_end; spider_clock = 0;
            }
        }
        // And it takes them away again, on its way back.
        else {
            u64 there = spider_to(words_left - 60, words_y, 1400, ONE, ms);
            if (x < written) written = x;
            if (there || spider_clock > 3000) {
                written = 0; spider = LEAVING; spider_clock = 0;
            }
        }
    }
    else if (spider == LEAVING && (spider_to(0 - 190, floor_line + 50, 1500, num(800), ms) || spider_clock > 3000)) {
        spider_gone();
        return 1;
    }
    // Draw: the letters that are written, the hole behind them, and the spider with its shadows.
    hole_on = written > words_left;
    for (u64 i = 0; i < spider_dots; i++) if (spider_x[i] >> 4 < written) dot(spider_x[i] >> 4, spider_y[i] >> 4);
    if (!hidden) scars_draw();
    shape_all();
    if (grid_place()) {
        spider_paint();
        if (hidden) spider_shadow(380); else {
            spider_shadow(320);
            if (it[AT_Y] < fine_high * ONE && it[AT_Y] > (floor_line - 60) * ONE) spider_shadow(270);
        letters_draw(); threads_draw(0); } }
    ink = 255; return 1;
}
