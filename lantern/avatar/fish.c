// lantern/avatar/fish.c: Matsya as the little fish that Manu found in his hands
// (Who he is, and which scripts make him, stands in lantern/avatar/matsya.c.)
//
// He's nearly all head, with two big eyes that look at you, round cheeks, a bud where the horn will be once, and fins as small as
// a baby's hands. The middle (0, 0) is the middle of his head. One number is one dot.
// (The horned fish has a script of his own: horned.c.)

u64 horn_x, horn_y;                                        // the tip of the horn, on the sheet: the rope is tied there
u64 nose_x, nose_y;                                        // his nose, on the sheet: bubbles come out there

// round_eye: one of his eyes: nearly all pupil, with two lights in it, so it looks wet. Shut, it's a little bow.
void round_eye(u64 x, u64 y, u64 r)
{
    u64 open_ = am[LIDS]; if (open_ >> 63) open_ = 0; if (open_ > 256) open_ = 256;
    if (open_ < 60) {
        u64 b = r / 3; if (am[SMILE] >> 63 || feeling == FEEL_SLEEP) b = 0 - b;           // (glad: a bow up. asleep: a bow down)
        from_here(); knot_fine(x - r, y, 14); knot_fine(x, y - b * 2, 26); knot_fine(x + r, y, 14); thread(1); return;
    }
    tone = 1; ball_at(x, y, r + 26, LINE, 0); tone = 255; ball_at(x, y, r, LINE, 0);
    u64 lx = part(am[LOOK_X] * r, 260); u64 ly = part(am[LOOK_Y] * r, 200);
    tone = 1; ball_at(x + lx, y + ly, r * 84 / 100, LINE, 0);
    tone = 255; ball_at(x + lx - r / 4, y + ly - r / 3, r * 34 / 100, LINE, 0);
    ball_at(x + lx + r / 3, y + ly + r / 3, r * 15 / 100, LINE, 0);
    // tired or sad: a lid comes down from above
    u64 low = (256 - open_) * r / 200; if (low < 60) return;
    for (u64 i = 0; i < 9; i++) {
        u64 b = i * r / 4 - r; u64 h = root_of(r * r - size_(b) * size_(b) + 1); if (low + h < r) continue;
        from_here(); knot_fine(x + b, y - h - 30, r / 7 + 10);
        knot_fine(x + b, y - r + low, r / 7 + 10); tone = 240; paint(LINE, 0);
    }
    from_here(); knot_fine(x - r, y - r + low, 12); knot_fine(x, y - r + low - 20, 22);
    knot_fine(x + r, y - r + low, 12); thread(1);
}
// little_brow: a short stroke over the eye. m: 1 = the right one.
void little_brow(u64 x, u64 y, u64 m)
{
    u64 b = am[BROW] * 2; u64 g = am[CROSS] * m; from_here();
    knot_fine(x - 150, y - b + 30 - g, 10); knot_fine(x, y - b - 30, 26);
    knot_fine(x + 150, y - b + 30 + g, 10); thread(1);
}
// little_fish: all of him.
void little_fish()
{
    u64 w = down(sine(swim_clock * 2) * 240, 14); u64 v = down(sine(swim_clock * 2 - 900) * 420, 14); u64 open_ = am[FLARE];
    // the tail: two round leaves, nearly a heart; and the fin on his back
    fan(176 * 16, (0 - 14) * 16 + v, 0 - 500 + part(v, 3) - part(open_, 3), 1250, 95, 90);
    fan(176 * 16, (0 - 14) * 16 + v, 420 + part(v, 3) + part(open_, 3), 1100, 95, 0 - 90);
    fan(66 * 16, 0 - 62 * 16 + part(w, 2), 0 - 760 + part(w, 3), 900, 120 + part(open_, 4), 90);
    // the body: short and plump
    tone = 250; from_here(); knot(20, 6, 66); knot_fine(70 * 16, 8 * 16 + part(w, 3), 62 * 16);
    knot_fine(118 * 16, 4 * 16 + part(w, 2), 42 * 16);
    knot_fine(154 * 16, 0 - 6 * 16 + part(v, 2), 22 * 16);
    knot_fine(180 * 16, 0 - 14 * 16 + v, 11 * 16); pattern_from = 0; paint(SCALES, 24);
    // the bud of the horn
    tone = 255; from_here(); knot(0 - 12, 0 - 74, 13); knot(0 - 16, 0 - 92, 10); knot(0 - 24, 0 - 104, 3); paint(GOLD, 17);
    // the head: a ball, a little wider than high
    tone = 250; from_here(); knot(0 - 88, 6, 20); knot(0 - 76, 5, 52); knot(0 - 44, 2, 74);
    knot(0, 0, 82); knot(42, 2, 74); knot(64, 4, 58); paint(SKIN, 24);
    round_eye((0 - 52) * 16, 0 - 6 * 16, 25 * 16); round_eye(16 * 16, 0 - 8 * 16, 28 * 16);
    little_brow((0 - 54) * 16, 0 - 45 * 16, 1); little_brow(18 * 16, 0 - 50 * 16, 0 - 1);
    // red cheeks: in black and white, three small strokes
    for (u64 i = 0; i < 3; i++) for (u64 k = 0; k < 2; k++) {
        u64 x = 0 - 80 + i * 6 + k * 124; from_here(); knot(x + 3, 26, 1); knot(x - 2, 34, 1);
        thread(1);
    }
    // the mouth, between the eyes: small. Glad: a bow, and open: a laugh
    u64 o = am[MOUTH]; if (o >> 63) o = 0;
    u64 s = part(am[SMILE], 3); u64 mx = 0 - 20 * 16; u64 my = 30 * 16;
    if (o > 40) {
        tone = 1; from_here(); knot_fine(mx - 100, my - part(s, 2), 14);
        knot_fine(mx, my + o / 3, 40 + o / 2); knot_fine(mx + 100, my - part(s, 2), 14);
        paint(LINE, 0);
    }
    else {
        from_here(); knot_fine(mx - 110, my - part(s, 2), 13); knot_fine(mx, my + part(s, 2), 20);
        knot_fine(mx + 110, my - part(s, 2), 13); thread(1);
    }
    // two fins like hands, which flap
    fan(34 * 16, 56 * 16, 1000 + w, 760, 120 + part(open_, 4), 70);
    fan(0 - 62 * 16, 54 * 16, 1300 - w, 560, 120 + part(open_, 4), 0 - 70);
    horn_x = out_x(0 - 22 * 16, 0 - 100 * 16); horn_y = out_y(0 - 22 * 16, 0 - 100 * 16);
    nose_x = out_x(0 - 92 * 16, 10 * 16); nose_y = out_y(0 - 92 * 16, 10 * 16);
}
