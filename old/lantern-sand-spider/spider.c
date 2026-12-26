// lantern/spider.c: the alert: a spider made of sand
//
// It climbs out of the dent at the bottom left, walks to its place, and its grains become the words. After a while, or when you press a key,
// they are a spider again, and it goes back into the dent. For small things only one leg comes out, and plucks the thread of the search bar.
//
// HOW IT WALKS: eight legs, in two teams of four. While one team stands, the other steps. A foot stays exactly where it is until its team's turn, and
// then it goes to where it will be needed next. The knee follows from where the hip and the foot are.

enum { SPIDER_MOST = 14000, STEP_TIME = 150 };
enum { AWAY = 0, COMING = 1, WORDS = 2, LEAVING = 3 };
u64 spider, spider_clock;                                  // what it's doing, and for how long, in thousandths of a second
u64 *spider_x, *spider_y; u64 spider_dots;                 // the words' places (in 16ths of a dot)
u64 body_x, body_y, goal_x, goal_y;                        // where it is, and where it goes (in 16ths)
u64 ahead_x, ahead_y;                                      // which way it looks: 256 long
u64 foot_x[8]; u64 foot_y[8]; u64 lift_x[8]; u64 lift_y[8]; u64 put_x[8]; u64 put_y[8];      // the feet: where they are, where a step began, and where it ends
u64 step_clock, step_team;
u64 words_part;                                            // 0 = all spider, 1024 = all words
u64 leg_clock;                                             // the one leg: how much of its time is left
// (These tables are 100 too high, so nothing is below 0.) Where each pair of feet stands: how far ahead, and how far to the side; the same for hips and knees.
u64 stand_ahead[4] = { 156, 122, 82, 46 }; u64 stand_side[4] = { 144, 168, 166, 146 };
u64 hip_ahead[4] = { 116, 107, 97, 88 }; u64 knee_ahead[4] = { 120, 110, 90, 80 };

// from_body: a place next to the spider: "a" ahead and "s" to the side (in dots, both 100 too high), as x or y.
u64 at_x(u64 a, u64 s) { return body_x + less((a - 100) * ahead_x - (s - 100) * ahead_y, 4); }
u64 at_y(u64 a, u64 s) { return body_y + less((a - 100) * ahead_y + (s - 100) * ahead_x, 4); }
u64 side_of(u64 n, u64 s) { if (n & 1) return s; return 200 - s; }
// aim: look towards x, y.
void aim(u64 x, u64 y) { u64 a = less(x - body_x, 4); u64 b = less(y - body_y, 4); u64 d = root_of(a * a + b * b); if (d < 2) return; a = a * 256 + d * 4096; b = b * 256 + d * 4096; ahead_x = a / d - 4096; ahead_y = b / d - 4096; }

// alert: call the spider, with one or two words to become.
void alert(u8 *words)
{
    if (spider || !motion) return;
    if (!spider_x) { spider_x = (u64 *)take(SPIDER_MOST * 8); spider_y = (u64 *)take(SPIDER_MOST * 8); }
    if (!spider_x || !spider_y || !form_start()) return;
    u64 w = word_wide(words); u64 x = 10; if (wide_ > w) x = (wide_ - w) / 2; u64 y = bar_top / 4 - 16; word_dots(words, x, y, 0); spider_dots = new_count; if (spider_dots > SPIDER_MOST) spider_dots = SPIDER_MOST;
    if (!spider_dots) return;
    for (u64 i = 0; i < spider_dots; i++) { u64 k = (i * 7919) % new_count; spider_x[i] = new_x[k]; spider_y[i] = new_y[k]; }
    goal_x = wide_ * 16; goal_y = (y + 20) * 32; body_x = 50 * 16; body_y = (fine_high + 70) * 16; aim(goal_x, goal_y); words_part = 0; step_clock = 0; step_team = 0;
    for (u64 n = 0; n < 8; n++) { foot_x[n] = at_x(stand_ahead[n / 2], side_of(n, stand_side[n / 2])); foot_y[n] = at_y(stand_ahead[n / 2], side_of(n, stand_side[n / 2])); lift_x[n] = foot_x[n]; lift_y[n] = foot_y[n]; put_x[n] = foot_x[n]; put_y[n] = foot_y[n]; }
    hole_x = x * 2; hole_wide = w * 2; hole_y = y * 2; spider = COMING; spider_clock = 0;
}
void notice() { if (motion && !leg_clock) leg_clock = 2000; }
// alert_away: a key was pressed: it may go.
void alert_away() { if (spider == WORDS && spider_clock > 300) { spider = LEAVING; spider_clock = 0; } }

// walk: go on for "ms". 1 = it's there.
u64 walk(u64 to_x, u64 to_y, u64 ms)
{
    u64 a = less(to_x - body_x, 4); u64 b = less(to_y - body_y, 4); u64 d = root_of(a * a + b * b); u64 go = ms * 330 * 16 / 1000;
    if (d * 16 <= go + 16) return 1;
    aim(to_x, to_y); body_x = body_x + less(ahead_x * go, 8); body_y = body_y + less(ahead_y * go, 8);
    step_clock = step_clock + ms;
    if (step_clock >= STEP_TIME) {                         // the other team's turn: from where it stands, to where it will be needed
        step_clock = 0; step_team = 1 - step_team;
        for (u64 n = 0; n < 8; n++) if (((n ^ (n >> 1)) & 1) == step_team) { lift_x[n] = foot_x[n]; lift_y[n] = foot_y[n]; put_x[n] = at_x(stand_ahead[n / 2] + 56, side_of(n, stand_side[n / 2])); put_y[n] = at_y(stand_ahead[n / 2] + 56, side_of(n, stand_side[n / 2])); }
    }
    for (u64 n = 0; n < 8; n++) if (((n ^ (n >> 1)) & 1) == step_team) { u64 e = eases[step_clock * 1024 / STEP_TIME]; foot_x[n] = lift_x[n] + less((put_x[n] - lift_x[n]) * e, 12); foot_y[n] = lift_y[n] + less((put_y[n] - lift_y[n]) * e, 12); }
    return 0;
}
// spider_draw: one picture further. The answer: is it out?
u64 spider_draw(u64 ms)
{
    if (leg_clock) {                                       // ---- the one leg
        if (leg_clock > ms) leg_clock = leg_clock - ms; else leg_clock = 0;
        u64 t = 2000 - leg_clock; u64 e = 4096; if (t < 600) e = eases[t * 1024 / 600]; if (t > 1300) e = eases[(2000 - t) * 1024 / 700];
        u64 tap = 0; if (t > 600 && t < 1300) { tap = wave((t - 600) * 1024 / 350); if (tap >> 63) tap = 0; tap = tap >> 4; } if (t > 640 && t < 640 + ms + 1) pluck = 1800;
        u64 x2 = bar_left() - 4; u64 y2 = bar_base - tap; u64 x0 = 40; u64 y0 = fine_high + 60; x2 = x0 + less((x2 - x0) * e, 12); y2 = y0 + less((y2 - y0) * e, 12);
        u64 x1 = less(x0 + x2, 1) - 40; u64 y1 = less(y0 + y2, 1) - less(110 * e, 12);         // the knee stands high
        for (u64 n = 0; n < 900; n++) { u64 r = mix_up(n); u64 s = r & 255; u64 thick = 1 + (256 - s) / 90; u64 x = 0; u64 y = 0; if (n & 1) { x = less(x0 * (256 - s) + x1 * s, 8); y = less(y0 * (256 - s) + y1 * s, 8); thick = 3; } else { x = less(x1 * (256 - s) + x2 * s, 8); y = less(y1 * (256 - s) + y2 * s, 8); } dot(x + (r >> 8) % (thick + 1), y + (r >> 16) % (thick + 1)); }
    }
    hole_on = 0; if (!spider) return leg_clock != 0;
    spider_clock = spider_clock + ms;
    if (spider == COMING && walk(goal_x, goal_y, ms)) { spider = WORDS; spider_clock = 0; }
    if (spider == WORDS) { words_part = words_part + ms; if (words_part > 1024) words_part = 1024; if (spider_clock > 6500) { spider = LEAVING; spider_clock = 0; } }
    if (spider == LEAVING) { u64 s = ms * 3 / 2; if (words_part > s) words_part = words_part - s; else { words_part = 0; if (walk(50 * 16, (fine_high + 90) * 16, ms)) { spider = AWAY; return 1; } } }
    hole_on = words_part > 200;
    for (u64 i = 0; i < spider_dots; i++) {
        u64 r = mix_up(i); u64 x = 0; u64 y = 0; u64 late = (r >> 56) * 2; u64 e = 0; if (words_part * 2 > late) { e = words_part * 2 - late; if (e > 1024) e = 1024; e = eases[e]; }
        if (e < 4096) {
            u64 a = r & 1023; u64 b = (r >> 10) & 255; u64 part = (r >> 18) & 15;
            if (part < 3) { u64 q = root_of(b * 256) * 13 / 16; x = at_x(112, 100) + less(wave(a) * q, 8); y = at_y(112, 100) + less(wave(a + 256) * q, 8); }                                    // the head
            else if (part < 8) { u64 q = root_of(b * 256); u64 u = 74 + less(wave(a) * q * 25, 16); u64 v = 100 + less(wave(a + 256) * q * 18, 16); if (u > 60 && u < 88 && v > 96 && v < 104 && (u > 77 || u < 71)) v = 82; x = at_x(u, v); y = at_y(u, v); }      // the big back part, with a mark
            else {                                                                      // a leg: hip to knee, or knee to foot
                u64 n = (r >> 22) & 7; u64 h = n / 2; u64 kx = at_x(knee_ahead[h], side_of(n, 114)) - body_x + less(at_x(hip_ahead[h], side_of(n, 110)) + foot_x[n], 1); u64 ky = at_y(knee_ahead[h], side_of(n, 114)) - body_y + less(at_y(hip_ahead[h], side_of(n, 110)) + foot_y[n], 1);
                if (r >> 25 & 1) { x = at_x(hip_ahead[h], side_of(n, 110)); y = at_y(hip_ahead[h], side_of(n, 110)); x = x + less((kx - x) * b, 8) + ((r >> 30) & 31); y = y + less((ky - y) * b, 8) + ((r >> 35) & 31); }
                else { x = kx + less((foot_x[n] - kx) * b, 8) + ((r >> 30) & 15); y = ky + less((foot_y[n] - ky) * b, 8) + ((r >> 35) & 15); }
            }
        }
        if (e) { x = x + less((spider_x[i] - x) * e, 12); y = y + less((spider_y[i] - y) * e, 12); }
        dot(x >> 4, y >> 4);
    }
    return 1;
}
