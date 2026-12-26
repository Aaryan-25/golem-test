// lantern/avatar/fish.c: Matsya as a fish: the little one, and the giant with the horn
// (Who he is, and which scripts make him, stands in lantern/avatar/matsya.c.)
//
// Both are the same fish, swimming to the left. "little" only gives him a bigger head, bigger eyes, and no more than the
// beginning of a horn. He is one line, his spine: ten places, each a bit turned against the one before. A wave runs through them,
// so he swims; and if they all turn the same way, he lies curled up and sleeps.

enum { SPINE = 10 };
u64 spine_x[10]; u64 spine_y[10]; u64 spine_turn[10];
u8 giant_wide[10] = { 13, 42, 62, 70, 67, 57, 43, 30, 20, 14 };
u8 little_wide[10] = { 26, 66, 78, 74, 60, 44, 30, 20, 14, 11 };
u64 horn_x, horn_y;                                        // the tip of the horn, on the sheet: the rope is tied there
u64 nose_x, nose_y;                                        // his nose, on the sheet: bubbles come out there

// spine_way: where his spine runs now. step_: from one place to the next. roll: how much he's curled up (0 = he swims straight).
void spine_way(u64 roll, u64 step_)
{
    u64 x = 0; u64 y = 0; u64 turn_ = 0 - roll * 4; u64 all_x = 0; u64 all_y = 0;
    for (u64 i = 0; i < SPINE; i++) {
        spine_x[i] = x; spine_y[i] = y; spine_turn[i] = turn_; all_x = all_x + x; all_y = all_y + y;
        turn_ = turn_ + roll + down(sine(swim_clock * 2 - i * 420) * ((i + 1) * am[SWAY] / 9), 14);
        x = x + down(cosine(turn_) * step_, 14); y = y + down(sine(turn_) * step_, 14);
    }
    // (his middle stays where it is, however he's bent)
    for (u64 i = 0; i < SPINE; i++) {
        spine_x[i] = spine_x[i] - part(all_x, SPINE); spine_y[i] = spine_y[i] - part(all_y, SPINE);
    }
}
// back_fin: one of the fins on his back or under him: it stands on the spine at place i, on the side "m", and leans back.
void back_fin(u64 i, u64 m, u64 long_, u64 wide)
{
    u64 a = spine_turn[i] + m * 700; u64 r = wide * 8;
    u64 x = spine_x[i] - down(sine(spine_turn[i]) * r * m, 14); u64 y = spine_y[i] + down(cosine(spine_turn[i]) * r * m, 14);
    fan(x, y, a + m * down(sine(swim_clock * 2 + i * 300) * 50, 14), long_, 130 + part(am[FLARE], 3), 0 - m * 70);
}
// fish_eye: big and round, with a lid that comes down from above.
void fish_eye(u64 x, u64 y, u64 r)
{
    u64 shut = 256 - am[LIDS]; if (shut >> 63) shut = 0;
    if (shut > 200) {                                      // asleep: only a line, with its lashes
        from_here(); knot_fine(x - r - 20, y, 10); knot_fine(x - r / 2, y + r / 3, 24); knot_fine(x + r / 2, y + r / 3, 24);
        knot_fine(x + r + 20, y, 10); thread(1);
        for (u64 i = 0; i < 3; i++) {
            u64 a = x + i * r * 2 / 3 - r * 2 / 3; from_here(); knot_fine(a, y + r / 3, 14);
            knot_fine(a - 20 + i * 20, y + r * 3 / 4, 7); thread(1);
        }
        return;
    }
    tone = 1; ball_at(x, y, r + 26, LINE, 0); tone = 255; ball_at(x, y, r, LINE, 0);
    if (am[GLOW] < 100) {
        tone = 1; u64 lx = part(am[LOOK_X] * r, 170); u64 ly = part(am[LOOK_Y] * r, 170);
        ball_at(x + lx, y + ly, r * 66 / 100, LINE, 0);
        tone = 255; ball_at(x + lx - r / 4, y + ly - r / 4, r / 4, LINE, 0);
    }
    if (shut > 20) {                                       // the lid: a cap of skin, as low as he's tired
        for (u64 i = 0; i < 9; i++) {
            u64 b = i * r / 4 - r; u64 h = root_of(r * r - size_(b) * size_(b) + 1); u64 low = (0 - h) + h * shut / 128;
            from_here(); knot_fine(x + b, y - h - 10, r / 7 + 8);
            knot_fine(x + b, y + low, r / 7 + 8); tone = 200; paint(LINE, 0);
        }
        u64 low = shut * r / 128 - r; u64 w = root_of(r * r - size_(low) * size_(low) + 1);
        from_here(); knot_fine(x - w - 20, y + low, 10); knot_fine(x, y + low + r / 5, 24);
        knot_fine(x + w + 20, y + low, 10); thread(1);
    }
    // the brow
    u64 b = am[BROW]; u64 g = am[CROSS]; from_here(); knot_fine(x - r * 3 / 4, y - r - 90 - b + g, 10);
    knot_fine(x, y - r - 120 - b, 22); knot_fine(x + r, y - r - 20 - b - part(g, 2), 9); thread(1);
}
// fish: all of him. roll: how much he's curled up.
void fish(u64 little, u64 roll)
{
    spine_way(roll, 780 - little * 210); u64 open_ = am[FLARE]; u64 e = SPINE - 1;
    u64 f = down(sine(swim_clock * 2 - 4000) * 90, 14);
    u64 a = spine_turn[e]; u64 x = spine_x[e]; u64 y = spine_y[e];
    // the tail, the fins on his back and under him
    fan(x, y, a - 330 - part(open_, 2) + f, 2300 - little * 900, 100 + part(open_, 3), 0 - 70);
    fan(x, y, a + 330 + part(open_, 2) + f, 2000 - little * 800, 100 + part(open_, 3), 70);
    u64 wide = giant_wide[5]; if (little) wide = little_wide[5];
    if (!little) { back_fin(3, 0 - 1, 1500, 62); back_fin(5, 0 - 1, 1050, 50); }
    else back_fin(3, 0 - 1, 1150, 60);
    back_fin(6, 1, 900, wide * 5 / 8);
    // the body
    tone = 250; from_here(); for (u64 i = 0; i < SPINE; i++) {
        wide = giant_wide[i]; if (little) wide = little_wide[i];
        knot_fine(spine_x[i], spine_y[i], wide * 16);
    }
    pattern_from = 0; paint(SCALES, 24);
    // From here on, everything is seen from his head: it turns with him.
    u64 cx = at_x; u64 cy = at_y; u64 turn_ = at_turn; u64 size = at_size;
    brush_at(out_x(spine_x[1], spine_y[1]), out_y(spine_x[1], spine_y[1]), turn_ + spine_turn[1], size);
    u64 h = 42; if (little) h = 66;
    // the head: smooth, with the edge of the gills behind it
    tone = 238; from_here(); if (little) {
        knot(0 - 58, 4, 16); knot(0 - 44, 2, 44); knot(0 - 16, 0, 61); knot(14, 0, 71); knot(44, 0, 70); knot(56, 0, 52);
    } else { knot(0 - 56, 4, 9); knot(0 - 40, 2, 24); knot(0 - 8, 0, 40); knot(28, 0, 54); knot(58, 0, 58); knot(72, 0, 42); }
    paint(SKIN, 22);
    for (u64 i = 0; i < 2; i++) {
        from_here(); u64 k = 52 - i * 13; knot(k - 14, 0 - h + 12, 1); knot(k, 0, 2);
        knot(k - 14, h - 10, 1); thread(1);
    }
    // the mouth: a line that goes up at its end when he's glad. Open: a round dark hole
    u64 s = down(am[SMILE], 3); u64 my = (14 + little * 12) * 16; u64 o = 0; if (!(am[MOUTH] >> 63)) o = am[MOUTH] / 2;
    from_here(); knot_fine(0 - 57 * 16, my - 40, 12); knot_fine(0 - 42 * 16, my + s, 16);
    knot_fine(0 - 26 * 16, my + 10 + part(s, 2), 15);
    knot_fine(0 - 14 * 16, my - 20 - s * 2, 9); thread(1);
    if (o > 20) { tone = 1; ball_at(0 - 46 * 16, my, 30 + o, LINE, 0); }
    // two feelers at the mouth
    tone = 250; for (u64 i = 0; i < 2 * !little; i++) {
        u64 w = down(sine(swim_clock + i * 1300) * 120, 14); from_here();
        knot_fine(0 - 50 * 16, my + 40 + i * 60, 34);
        knot_fine(0 - 66 * 16 + i * 300, my + 420, 30);
        knot_fine(0 - 40 * 16 + w + i * 300, my + 820, 20);
        knot_fine(0 - 70 * 16 + w * 2 + i * 300, my + 1150, 7); paint(SKIN, 9);
    }
    fish_eye((2 - little * 16) * 16, (0 - 8 - little * 6) * 16, 190 + little * 150);
    // the mark of Vishnu on his forehead
    if (!little) { from_here(); knot(0 - 38, 0 - 13, 2); knot(0 - 24, 0 - 22, 2); thread(1); }
    // the horn
    tone = 255; from_here(); if (little) { knot(0 - 14, 0 - 58, 9); knot(0 - 20, 0 - 74, 6); knot(0 - 28, 0 - 86, 1); }
    else {
        knot(8, 0 - 36, 15); knot(0 - 6, 0 - 66, 13); knot(0 - 26, 0 - 98, 10);
        knot(0 - 54, 0 - 130, 6); knot(0 - 86, 0 - 152, 1);
    }
    paint(GOLD, 16);
    horn_x = out_x(0 - 30 * 16, 0 - 104 * 16); horn_y = out_y(0 - 30 * 16, 0 - 104 * 16);
    nose_x = out_x(0 - 70 * 16, 0); nose_y = out_y(0 - 70 * 16, 0);
    // the fin at his side lies over everything
    fan(64 * 16, 24 * 16, 420 + part(open_, 2) + down(sine(swim_clock * 3 / 2) * 170, 14), 1150 - little * 250,
        120 + part(open_, 4), 50);
    brush_at(cx, cy, turn_, size);
}
