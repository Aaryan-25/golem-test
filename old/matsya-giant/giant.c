// lantern/avatar/giant.c: Matsya as the giant: the horned fish that was there before the flood
// (Who he is, and which scripts make him, stands in lantern/avatar/matsya.c.)
//
// He fills the whole place beside the menu. His head is in front and much too big, his body goes away from you into the dark:
// that is what makes him a giant. He's old: plates of bone on his head, scars, torn fins, teeth that don't fit into his mouth.
// The middle (0, 0) is the hinge of his jaw. One number is one dot. How he feels comes from "am" (lantern/avatar/moods.c): LIDS,
// BROW, CROSS and GLOW his eye, MOUTH and SMILE his jaws, FLARE his fins and spines, SWAY and SWIM his body.

enum { BODY = 9 };
u64 body_x[9]; u64 body_y[9];
u8 body_wide[9] = { 124, 128, 118, 102, 84, 66, 48, 32, 20 };
// body_way: his body from the head: to the right, up, and back over himself. The wave runs through it, stronger towards the tail.
void body_way()
{
    u64 x = 20 * 16; u64 y = 6 * 16; u64 turn_ = 150;
    for (u64 i = 0; i < BODY; i++) {
        body_x[i] = x; body_y[i] = y; u64 step_ = 1190 - i * 40;
        turn_ = turn_ - 60 - i * 62 + down(sine(swim_clock * 3 / 2 - i * 470) * ((i + 1) * am[SWAY] / 7), 14);
        x = x + down(cosine(turn_) * step_, 14); y = y + down(sine(turn_) * step_, 14);
    }
}
// spine: a spike on his back at place i (in halves), as long as "long_", with a torn piece of skin behind it.
void spine(u64 i, u64 long_)
{
    u64 a = i / 2; u64 b = a + 1; u64 x = body_x[a]; u64 y = body_y[a]; u64 w = body_wide[a];
    if (i & 1) { x = less(x + body_x[b], 1); y = less(y + body_y[b], 1); w = (w + body_wide[b]) / 2; }
    u64 t = turn_to(body_x[b] - body_x[a], body_y[b] - body_y[a]); u64 out_ = t + 1024;
    u64 s = down(sine(swim_clock * 2 - i * 260) * 60, 14);
    u64 lean = out_ - 330 + part(am[FLARE], 2) + s; u64 fx = x + down(cosine(out_) * w * 13, 14);
    u64 fy = y + down(sine(out_) * w * 13, 14);
    // the skin
    tone = 215; from_here(); knot_fine(fx + down(cosine(t) * 260, 14), fy + down(sine(t) * 260, 14), 250);
    knot_fine(fx + down(cosine(lean - 200) * long_, 14), fy + down(sine(lean - 200) * long_, 14), 200);
    knot_fine(fx + down(cosine(lean - 170) * (long_ * 5 / 4), 14), fy + down(sine(lean - 170) * (long_ * 5 / 4), 14), 14);
    paint(FIN, 13);
    // the spike
    tone = 255; from_here(); knot_fine(fx, fy, 84);
    knot_fine(fx + down(cosine(lean) * long_, 14), fy + down(sine(lean) * long_, 14), 46);
    knot_fine(fx + down(cosine(lean - 90) * (long_ * 7 / 4), 14), fy + down(sine(lean - 90) * (long_ * 7 / 4), 14), 4);
    paint(SKIN, 15);
}
// tooth: from the gum at (x, y) to its point, bent a little.
void tooth(u64 x, u64 y, u64 tx, u64 ty, u64 w)
{
    tone = 255; from_here(); knot(x, y, w);
    knot_fine(less((x + tx) * 16 - 40, 1), less((y + ty) * 16, 1), w * 11); knot(tx, ty, 0);
    paint(SKIN, 11);
}
// giant_eye: small for his size, deep under a ridge of bone, with a slit in it.
void giant_eye(u64 x, u64 y)
{
    u64 r = 27 * 16; u64 cx = x * 16; u64 cy = y * 16; u64 open_ = am[LIDS];
    if (open_ >> 63) open_ = 0;
    if (open_ > 256) open_ = 256;
    // the hollow around it
    tone = 1; ball_at(cx + 30, cy + 40, r * 7 / 4, LINE, 0);
    if (open_ > 30) {
        tone = 255; ball_at(cx, cy, r, SKIN, 0); tone = 1;
        for (u64 i = 0; i < 14; i++) {                      // the rays in it
            u64 a = i * 293; from_here();
            knot_fine(cx + down(cosine(a) * (r * 5 / 8), 14), cy + down(sine(a) * (r * 5 / 8), 14), 6);
            knot_fine(cx + down(cosine(a) * (r * 15 / 16), 14), cy + down(sine(a) * (r * 15 / 16), 14), 11); paint(LINE, 0);
        }
        u64 lx = cx + part(am[LOOK_X] * 5, 2); u64 ly = cy + am[LOOK_Y] * 2;
        if (am[GLOW] < 100) {
            from_here(); knot_fine(lx, ly - r * 7 / 8, 8); knot_fine(lx, ly, 104);
            knot_fine(lx, ly + r * 7 / 8, 8); paint(LINE, 0);
            tone = 255; ball_at(lx - 90, ly - 110, 52, LINE, 0);
        }
    }
    // the lids: skin from above and from below, nearer together when he's tired
    u64 low = (256 - open_) * r * 2 / 256; tone = 170;
    from_here(); knot_fine(cx - r * 3 / 2, cy + 60, 60);
    knot_fine(cx - r / 2, cy - r - 40 + low * 7 / 16, 110 + low / 2);
    knot_fine(cx + r / 2, cy - r - 60 + low * 7 / 16, 110 + low / 2);
    knot_fine(cx + r * 3 / 2, cy - 30, 60); paint(SKIN, 16);
    from_here(); knot_fine(cx - r * 3 / 2, cy + 110, 40); knot_fine(cx, cy + r + 90 - low / 4, 90);
    knot_fine(cx + r * 3 / 2, cy + 60, 40); paint(SKIN, 16);
    // the ridge over it: it comes down when he's angry
    u64 b = am[BROW] * 2 - 130; u64 g = am[CROSS] * 3 + 150; tone = 235; from_here();
    knot_fine(cx - 60 * 16, cy - 4 * 16 - b + g, 120);
    knot_fine(cx - 30 * 16, cy - 34 * 16 - b + part(g, 2), 250);
    knot_fine(cx + 10 * 16, cy - 50 * 16 - b, 290); knot_fine(cx + 52 * 16, cy - 46 * 16 - b, 210);
    knot_fine(cx + 88 * 16, cy - 22 * 16 - b, 40); paint(BONE, 22);
}
// giant_head: from the back to the front: the dark of his mouth, the lower jaw, the skull with its plates, the eye, the horn.
void giant_head()
{
    u64 o = 74 + am[MOUTH] * 3 / 4;
    if (am[MOUTH] >> 63) o = 74;
    o = o + down(sine(him_clock * 5 / 8) * 5, 14); u64 s = part(am[SMILE], 24);
    // feelers behind
    for (u64 i = 0; i < 2; i++) {
        u64 w = down(sine(him_clock * 3 / 4 + i * 1500) * 260, 14); tone = 235; from_here();
        knot((0 - 150) + i * 30, 30 + o / 2, 9);
        knot_fine((0 - 236 + i * 74) * 16 + w, (70 + o) * 16, 110);
        knot_fine((0 - 232 + i * 110) * 16 - w, (140 + o) * 16, 74);
        knot_fine((0 - 292 + i * 130) * 16 + w, (196 + o) * 16, 14); paint(SKIN, 13);
    }
    // the dark in his mouth, and the tongue
    tone = 1; from_here(); knot(60, 40, 20); knot(0, 40 + o / 3, 26 + o / 3);
    knot(0 - 90, 40 + o / 2, 24 + o / 2); knot(0 - 190, 34 + o / 2, 14 + o / 2); paint(LINE, 0);
    tone = 120; from_here(); knot(20, 60 + o / 2, 14); knot(0 - 60, 62 + o * 3 / 4, 17);
    knot(0 - 120, 50 + o * 3 / 4, 13); knot(0 - 150, 42 + o * 3 / 4, 4); paint(SKIN, 14);
    // the lower jaw: it sticks out, and its teeth stand outside
    for (u64 i = 0; i < 9; i++) {
        u64 x = 0 - 212 + i * 25; u64 tall = 34 + (mix_up(i + 3) & 15) + 34 * (i == 1) + 20 * (i == 4); u64 y = 58 + o - i * 2;
        tooth(x + 4, y, x - 6 + (i & 1) * 6, y - tall, 9);
    }
    tone = 205; from_here(); knot(96, 40, 44); knot(50, 74 + o / 4, 48);
    knot(0 - 40, 78 + o * 3 / 4, 40); knot(0 - 130, 84 + o, 34); knot(0 - 200, 74 + o, 29);
    knot(0 - 236, 52 + o, 9); paint(BONE, 24);
    // (its lip, and folds in the skin)
    from_here(); knot(0 - 222, 58 + o, 2); knot(0 - 130, 62 + o, 3);
    knot(0 - 30, 58 + o * 3 / 4, 2); knot(40, 52 + o / 4 - s, 1); thread(1);
    for (u64 i = 0; i < 4; i++) {
        from_here(); knot(0 - 140 + i * 34, 104 + o - i * (6 + o / 12), 1);
        knot(0 - 104 + i * 34, 98 + o - i * (6 + o / 12), 2);
        knot(0 - 84 + i * 32, 82 + o - i * (6 + o / 12), 1); thread(1);
    }
    // the upper teeth, longer in front
    for (u64 i = 0; i < 10; i++) {
        u64 x = 0 - 218 + i * 25;
        u64 tall = 30 + (mix_up(i + 40) & 15) + 44 * (i == 2) + 26 * (i == 5); u64 y = 26 + i * 2;
        tooth(x, y, x + 5 - (i & 1) * 8, y + tall, 10);
    }
    // the skull
    tone = 215; from_here(); knot(150, 0 - 30, 118); knot(96, 0 - 40, 124); knot(20, 0 - 48, 106);
    knot(0 - 70, 0 - 34, 78); knot(0 - 150, 0 - 6, 50); knot(0 - 214, 14, 27); knot(0 - 244, 20, 7);
    paint(BONE, 26);
    // the upper lip, and the nostril
    from_here(); knot(0 - 238, 32, 2); knot(0 - 150, 38 - s, 5); knot(0 - 40, 50, 4); knot(56, 44 - s * 2, 3); thread(1);
    from_here(); knot(0 - 206, 0 - 2, 2); knot(0 - 192, 0 - 11, 6); knot(0 - 174, 0 - 8, 2); thread(1);
    // plates of bone: on the forehead, on the cheek, over the gills; with rivets, as in the oldest fishes
    tone = 250; from_here(); knot(0 - 128, 0 - 48, 12); knot(0 - 90, 0 - 76, 22);
    knot(0 - 30, 0 - 112, 24); knot(40, 0 - 138, 18); knot(84, 0 - 146, 5); paint(BONE, 22);
    tone = 225; from_here(); knot(34, 32, 13); knot(20, 2, 32); knot(40, 0 - 24, 36); knot(74, 0 - 40, 20); paint(BONE, 22);
    tone = 220; from_here(); knot(86, 0 - 136, 24); knot(124, 0 - 92, 42); knot(134, 0 - 24, 52);
    knot(116, 44, 44); knot(80, 84, 16); paint(BONE, 25);
    for (u64 i = 0; i < 7; i++) {
        tone = 1;
        ball_at((150 + (i > 2) * 6 - (i > 4) * 12 - (i == 0) * 24) * 16, (0 - 108 + i * 28) * 16, 60, LINE, 0);
        tone = 255;
        ball_at((149 + (i > 2) * 6 - (i > 4) * 12 - (i == 0) * 24) * 16, (0 - 109 + i * 28) * 16, 34, LINE, 0);
    }
    for (u64 i = 0; i < 3; i++) {
        from_here(); knot(98 + i * 15, 0 - 84 + i * 8, 1); knot(112 + i * 15, 0 - 24, 4);
        knot(100 + i * 13, 34 - i * 6, 1); thread(1);
    }
    // scars
    from_here(); knot(0 - 120, 0 - 22, 1); knot(0 - 94, 0 - 4, 3); knot(0 - 78, 22, 1); thread(1);
    from_here(); knot(0 - 102, 0 - 26, 1); knot(0 - 78, 0 - 10, 3); knot(0 - 58, 20, 1); thread(1);
    from_here(); knot(12, 0 - 8, 1); knot(40, 10, 3); knot(66, 14, 1); thread(1);
    giant_eye(0 - 34, 0 - 46);
    // the mark of Vishnu: two lines and one between them, burnt into the bone
    from_here(); knot(0 - 116, 0 - 66, 2); knot(0 - 134, 0 - 34, 3); knot(0 - 108, 0 - 38, 3); knot(0 - 86, 0 - 78, 2); thread(1);
    from_here(); knot(0 - 101, 0 - 73, 2); knot(0 - 121, 0 - 42, 2); thread(1);
    // the horn: thick, with rings, and broken once
    tone = 255; from_here(); knot(20, 0 - 126, 40); knot(0 - 2, 0 - 172, 34);
    knot(0 - 40, 0 - 224, 26); knot(0 - 98, 0 - 266, 17); knot(0 - 164, 0 - 284, 9);
    knot(0 - 224, 0 - 280, 1); paint(GOLD, 24);
    from_here(); knot(0 - 26, 0 - 120, 10); knot(16, 0 - 118, 15); knot(62, 0 - 134, 9); paint(SKIN, 18);
    horn_x = out_x(0 - 100 * 16, 0 - 266 * 16); horn_y = out_y(0 - 100 * 16, 0 - 266 * 16);
    nose_x = out_x(0 - 236 * 16, 0); nose_y = out_y(0 - 236 * 16, 0);
}
// giant: all of him.
void giant()
{
    body_way(); u64 e = BODY - 1;
    u64 a = turn_to(body_x[e] - body_x[e - 1], body_y[e] - body_y[e - 1]); u64 open_ = am[FLARE];
    u64 f = down(sine(swim_clock * 3 / 2 - 3800) * 100, 14);
    fan(body_x[e], body_y[e], a - 360 - part(open_, 2) + f, 2700, 130 + part(open_, 3), 0 - 70);
    fan(body_x[e], body_y[e], a + 360 + part(open_, 2) + f, 2400, 130 + part(open_, 3), 70);
    for (u64 i = 0; i < 13; i++) { u64 n = 13 - i; spine(n, 1050 - size_(n - 5) * 60); }
    tone = 235; from_here();
    for (u64 i = 0; i < BODY; i++) {
        u64 n = BODY - 1 - i; knot_fine(body_x[n], body_y[n], body_wide[n] * 16);
    }
    pattern_from = 0; paint(SCALES, 26);
    // the great fin at his side, like an arm with claws
    u64 t = 1160 + open_ + down(sine(swim_clock) * 130, 14); for (u64 i = 0; i < 5; i++) {
        u64 b = t - i * (150 + part(open_, 6)); u64 l = 2500 - i * 190; u64 x = 150 * 16; u64 y = 70 * 16;
        tone = 225; from_here(); knot_fine(x, y, 170);
        knot_fine(x + down(cosine(b - 60) * (l / 2), 14), y + down(sine(b - 60) * (l / 2), 14), 280);
        knot_fine(x + down(cosine(b) * l, 14), y + down(sine(b) * l, 14), 170);
        knot_fine(x + down(cosine(b + 60) * (l * 5 / 4), 14), y + down(sine(b + 60) * (l * 5 / 4), 14), 8);
        paint(FIN, 14);
        tone = 255; from_here(); knot_fine(x, y, 90);
        knot_fine(x + down(cosine(b + 60) * (l / 2), 14), y + down(sine(b + 60) * (l / 2), 14), 62);
        knot_fine(x + down(cosine(b + 110) * (l * 11 / 8), 14), y + down(sine(b + 110) * (l * 11 / 8), 14), 3);
        paint(SKIN, 14);
    }
    giant_head();
}
