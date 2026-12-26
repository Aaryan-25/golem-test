// lantern/avatar/man.c: Matsya as half a man and half a fish
// (Who he is, and which scripts make him, stands in lantern/avatar/matsya.c.)
//
// Everything here is painted from the back to the front: the arms behind him, the tail, the body, the garland, the arms in front,
// and the head last. The middle (0, 0) lies between his shoulders. One number is one dot, down is more.
// How he stands, looks and holds his hands isn't decided here: that's in "am" (lantern/avatar/moods.c).

// limb: from the shoulder to the hand, over an elbow that bends to its side. The two halves are always as long as they are, so
// an arm never stretches. Where the elbow came to lie: elbow_x, elbow_y.
u64 elbow_x, elbow_y;
void limb(u64 sx, u64 sy, u64 hx, u64 hy, u64 long_, u64 side)
{
    u64 dx = hx - sx; u64 dy = hy - sy; u64 d = root_of(dx * dx + dy * dy) + 1; u64 half = d / 2; u64 off = 0;
    if (half < long_) off = root_of(long_ * long_ - half * half);
    if (side) off = 0 - off;
    elbow_x = less(sx + hx, 1) + part(dy * off, d);
    elbow_y = less(sy + hy, 1) - part(dx * off, d);
}
// arm: one whole arm, with the gold on it. wide: how strong it is, of 16.
void arm(u64 sx, u64 sy, u64 hx, u64 hy, u64 side, u64 wide)
{
    limb(sx, sy, hx, hy, 66 * 16, side); tone = 226; from_here();
    knot_fine(sx, sy, wide * 17); knot_fine(sx + part(elbow_x - sx, 3), sy + part(elbow_y - sy, 3), wide * 18);
    knot_fine(elbow_x, elbow_y, wide * 13);
    knot_fine(elbow_x + part((hx - elbow_x) * 2, 5), elbow_y + part((hy - elbow_y) * 2, 5), wide * 13);
    knot_fine(hx, hy, wide * 8); paint(SKIN, 20);
    // the band above the elbow, and the two bracelets
    tone = 255; from_here(); u64 ax = sx + part((elbow_x - sx) * 9, 16); u64 ay = sy + part((elbow_y - sy) * 9, 16);
    knot_fine(ax, ay, wide * 18); knot_fine(ax + part(elbow_x - sx, 8), ay + part(elbow_y - sy, 8), wide * 17); paint(GOLD, 16);
    from_here(); ax = elbow_x + part((hx - elbow_x) * 13, 16); ay = elbow_y + part((hy - elbow_y) * 13, 16);
    knot_fine(ax, ay, wide * 12); knot_fine(ax + part(hx - elbow_x, 9), ay + part(hy - elbow_y, 9), wide * 11); paint(GOLD, 16);
}
// digit: from the palm to its tip.
void digit(u64 x, u64 y, u64 tx, u64 ty, u64 w)
{
    from_here(); knot_fine(x, y, w); knot_fine(less(x + tx, 1), less(y + ty, 1), w);
    knot_fine(tx, ty, w * 5 / 8); paint(SKIN, 13);
}
// palm: the open hand that blesses, turned towards you. side: 1 = its thumb is at the right.
void palm(u64 x, u64 y, u64 side)
{
    u64 m = 1; if (!side) m = 0 - m; tone = 236;
    digit(x + m * 110, y - 100, x + m * 215, y - 235, 50);
    for (u64 i = 0; i < 4; i++) {
        u64 a = x + m * (i * 62) - m * 100; u64 tall = 400 + 60 * (i == 1 || i == 2) - 60 * (i == 0);
        digit(a, y - 190, a + m * (i * 10) - m * 14, y - tall, 38);
    }
    from_here(); knot_fine(x, y + 20, 92); knot_fine(x, y - 90, 138); knot_fine(x, y - 215, 132); paint(SKIN, 16);
    // the lines of his hand, and a small wheel in its middle
    tone = 1; ball_at(x, y - 120, 62, LINE, 0); tone = 236; ball_at(x, y - 120, 46, LINE, 0);
    tone = 1; ball_at(x, y - 120, 16, LINE, 0);
}
// fist: a hand that holds something.
void fist(u64 x, u64 y)
{
    tone = 232; ball_at(x, y, 178, SKIN, 18);
    for (u64 i = 0; i < 4; i++) digit(x - 120, y - 105 + i * 72, x + 120, y - 115 + i * 72, 40);
}
// point_up: a hand with one finger raised: something hovers over it, or he teaches.
void point_up(u64 x, u64 y)
{
    tone = 232; digit(x + 30, y - 60, x + 40, y - 330, 42); ball_at(x, y, 160, SKIN, 18);
    for (u64 i = 0; i < 3; i++) digit(x - 110, y - 50 + i * 66, x + 90, y - 60 + i * 66, 36);
}

// wheel: the discus. It turns; its rim has teeth of fire.
void wheel(u64 x, u64 y, u64 r, u64 turn_)
{
    tone = 255; for (u64 i = 0; i < 16; i++) {
        u64 a = turn_ + i * 256; from_here(); u64 b = a + 130; u64 f = r + r * 36 / 100;
        knot_fine(x + down(cosine(a) * r, 14), y + down(sine(a) * r, 14), r / 5);
        knot_fine(x + down(cosine(b) * f, 14), y + down(sine(b) * f, 14), 8); paint(SKIN, 11);
    }
    tone = 250; ball_at(x, y, r, SKIN, 14); tone = 1; ball_at(x, y, r * 78 / 100, LINE, 0);
    tone = 255; for (u64 i = 0; i < 8; i++) {
        u64 a = turn_ + i * 512; from_here(); knot_fine(x, y, r / 11);
        knot_fine(x + down(cosine(a) * (r * 4 / 5), 14), y + down(sine(a) * (r * 4 / 5), 14), r / 14);
        paint(LINE, 0);
    }
    ball_at(x, y, r * 28 / 100, SKIN, 12);
}
// conch: the shell he blows. It stands upright, and is one and a half times as big as his hand.
void conch(u64 x, u64 y, u64 m)
{
    tone = 255; from_here(); knot_fine(x - m * 30, y - 480, 20); knot_fine(x - m * 16, y - 370, 130); knot_fine(x, y - 190, 270);
    knot_fine(x + m * 16, y + 20, 215); knot_fine(x + m * 60, y + 260, 50); paint(SKIN, 18);
    // its opening, and the turns at its top
    from_here(); knot_fine(x + m * 70, y - 230, 14); knot_fine(x + m * 130, y - 60, 62);
    knot_fine(x + m * 78, y + 170, 10); thread(1);
    for (u64 i = 0; i < 4; i++) {
        u64 w = 84 + i * 54; from_here(); knot_fine(x - w - 10, y - 420 + i * 62, 10); knot_fine(x, y - 372 + i * 62, 15);
        knot_fine(x + w - 10, y - 424 + i * 62, 10); thread(1);
    }
}
// mace: the gada. (tx, ty) is where its head is.
void mace(u64 x, u64 y, u64 tx, u64 ty)
{
    u64 dx = part(tx - x, 8); u64 dy = part(ty - y, 8); tone = 235;
    from_here(); knot_fine(x - dx * 3, y - dy * 3, 46); knot_fine(x, y, 40);
    knot_fine(x + dx * 5, y + dy * 5, 48); paint(GOLD, 15);
    tone = 255; ball_at(x - dx * 3, y - dy * 3, 74, SKIN, 15);
    from_here(); knot_fine(x + dx * 4, y + dy * 4, 70); knot_fine(x + dx * 5, y + dy * 5, 190);
    knot_fine(x + dx * 6, y + dy * 6, 262);
    knot_fine(x + dx * 7, y + dy * 7, 225); knot_fine(x + dx * 8, y + dy * 8, 96); paint(SCALES, 20);
    from_here(); knot_fine(x + dx * 8, y + dy * 8, 88);
    knot_fine(x + dx * 8 + part(dx, 2), y + dy * 8 + part(dy, 2), 60);
    knot_fine(x + dx * 9, y + dy * 9, 8); paint(GOLD, 15);
}

// tail_way: the tail's curve from the hips down, with the wave that runs through it. The places go into tail_x, tail_y (in
// 16ths).
enum { TAIL_PLACES = 9 };
u64 tail_x[9]; u64 tail_y[9];
u8 tail_wide[9] = { 50, 57, 58, 53, 45, 36, 27, 18, 11 };
void tail_way()
{
    u64 x = 0; u64 y = 92 * 16; u64 turn_ = 1024;           // (1024: straight down)
    for (u64 i = 0; i < TAIL_PLACES; i++) {
        tail_x[i] = x; tail_y[i] = y;
        // It hangs, swings out to one side, and comes up again at its end. The wave gets bigger towards the fin.
        u64 wave_ = down(sine(swim_clock - i * 430) * ((i + 2) * am[SWAY] / 9), 14);
        turn_ = turn_ + wave_ + part(am[CURL] * tail_curl[i], 256);
        x = x + down(cosine(turn_) * 520, 14); y = y + down(sine(turn_) * 520, 14);
    }
}
// turn_to: which way is it to a place so far to the right and down? (4096 = all round, 0 = to the right, 1024 = down)
u64 turn_to(u64 x, u64 y)
{
    u64 best = 0; u64 most = 0; for (u64 a = 0; a < 4096; a = a + 32) {
        u64 v = cosine(a) * x + sine(a) * y + 0x100000000; if (v > most) { most = v; best = a; }
    }
    return best;
}
// fan: a fin: it grows out of (x, y) in the direction "a", opens to "wide", bends by "bow", and is so long. Its rays run through
// it, and it ends in soft points.
void fan(u64 x, u64 y, u64 a, u64 long_, u64 wide, u64 bow)
{
    for (u64 k = 0; k < 5; k++) {                          // five leaves, the outer ones first and shorter
        u64 n = (k * 2) % 5; if (k == 4) n = 2; if (k == 1) n = 4; if (k == 2) n = 1; if (k == 3) n = 3;
        u64 b = a + (n - 2) * wide; u64 l = long_ * (10 - size_(n - 2)) / 10; tone = 250; from_here();
        for (u64 i = 0; i < 5; i++) {
            u64 c = b + i * bow; u64 r = l * i / 4; u64 w = 40 + long_ * i / 26; if (i == 4) w = 12;
            knot_fine(x + down(cosine(c) * r, 14), y + down(sine(c) * r, 14), w);
        }
        paint(FIN, 13);
    }
}
// half_fish: the tail with its fins.
void half_fish()
{
    tail_way(); u64 e = TAIL_PLACES - 1; u64 a = turn_to(tail_x[e] - tail_x[e - 1], tail_y[e] - tail_y[e - 1]);
    u64 f = down(sine(him_clock * 3 / 4) * 60, 14); u64 open_ = am[FLARE];
    // the big fin at the end: two halves; and two at the hips
    fan(tail_x[e], tail_y[e], a - 420 - open_ - f, 1900, 110 + part(open_, 4), 0 - 60);
    fan(tail_x[e], tail_y[e], a + 420 + open_ + f, 1750, 110 + part(open_, 4), 60);
    fan(tail_x[1] - 700, tail_y[1] + 40, 1500 + part(open_, 2) + f, 1000, 130, 60);
    fan(tail_x[1] + 700, tail_y[1] + 40, 548 - part(open_, 2) - f, 1000, 130, 0 - 60);
    tone = 235; from_here(); for (u64 i = 0; i < TAIL_PLACES; i++) knot_fine(tail_x[i], tail_y[i], tail_wide[i] * 16);
    pattern_from = 0; paint(SCALES, 22);
}

// body: neck, shoulders, chest and waist, and what he wears there.
void body()
{
    u64 breath = down(sine(him_clock * 7 / 8) * 14, 14); tone = 226;
    from_here(); knot(0, 0 - 48, 17); knot(0, 0 - 14, 18); knot_fine(0, 0, 40 * 16);
    knot_fine(0, 12 * 16, 66 * 16 + breath); knot_fine(0, 34 * 16, 65 * 16 + breath);
    knot_fine(0, 62 * 16, 54 * 16 + breath); knot(0, 88, 43); knot(0, 108, 45); knot(0, 122, 48); paint(SKIN, 22);
    // the chest: two soft lines, the navel, and the curl of hair he is known by (Shrivatsa)
    from_here(); knot(0 - 50, 40, 1); knot(0 - 26, 50, 1); knot(0 - 6, 44, 1); thread(60);
    from_here(); knot(50, 40, 1); knot(26, 50, 1); knot(6, 44, 1); thread(60);
    from_here(); knot(0, 58, 1); knot(0, 84, 1); thread(110); tone = 1; ball_at(0, 96 * 16, 34, LINE, 0);
    // the belt, and the cloth that hangs from it
    u64 s = down(sine(him_clock / 2) * 5, 14);
    tone = 255; from_here(); knot(0 - 40, 116, 20); knot(0 - 26, 150, 17); knot(s - 20, 184, 5); paint(CLOTH, 15);
    from_here(); knot(40, 116, 20); knot(26, 150, 17); knot(20 + s, 184, 5); paint(CLOTH, 15);
    from_here(); knot(0, 114, 17); knot(0, 160, 15); knot(s, 214, 13); knot(s, 226, 2); paint(GOLD, 15);
    from_here(); knot(0 - 52, 110, 9); knot(0, 121, 10); knot(52, 110, 9); paint(GOLD, 16);
    tone = 255; ball_at(0, 121 * 16, 210, SKIN, 18); tone = 1; ball_at(0, 121 * 16, 100, LINE, 0);
    tone = 255; ball_at(0, 121 * 16, 62, LINE, 0);
    // the thread across his chest, and the necklaces
    from_here(); knot(0 - 38, 0, 1); knot(0 - 10, 50, 1); knot(34, 104, 1); thread(255);
    tone = 255; from_here(); knot(0 - 36, 0 - 5, 5); knot(0 - 18, 13, 7); knot(0, 19, 8);
    knot(18, 13, 7); knot(36, 0 - 5, 5); paint(GOLD, 14);
    for (u64 i = 0; i < 9; i++) { u64 x = i * 9 - 36; u64 a = size_(x); ball_at(x * 16, (36 - a * a / 46) * 16, 56, SKIN, 13); }
    ball_at(0, 45 * 16, 88, SKIN, 14);
}
// garland: flowers, from his neck down over the knees and up again.
void garland()
{
    u64 s = down(sine(him_clock * 5 / 8) * 70, 14); tone = 250; from_here();
    knot(0 - 47, 0 - 2, 7); knot(0 - 57, 50, 8); knot_fine(s - 50 * 16, 120 * 16, 9 * 16);
    knot_fine(s + s - 26 * 16, 176 * 16, 10 * 16); knot_fine(s + s, 194 * 16, 11 * 16);
    knot_fine(s + s + 26 * 16, 176 * 16, 10 * 16); knot_fine(s + 50 * 16, 120 * 16, 9 * 16);
    knot(57, 50, 8); knot(47, 0 - 2, 7); paint(FLOWERS, 13);
}

// one_eye: an eye like the petal of a lotus. m: 1 = the right one, 0 - 1 = the left one. open_: 256 = open.
void one_eye(u64 m, u64 open_)
{
    u64 up = 13 * open_ / 256; u64 x = m * 15 * 16; iris_x = out_x(x + am[LOOK_X], am[LOOK_Y] - 10);
    iris_y = out_y(x + am[LOOK_X], am[LOOK_Y] - 10);
    iris_r = 72 * at_size / 256; u64 h = open_ * 86 / 256;
    // the brow
    u64 b = am[BROW]; u64 g = am[CROSS];
    from_here(); knot_fine(m * 5 * 16, 0 - 210 - b + g, 11);
    knot_fine(m * 16 * 16, 0 - 296 - b - part(g, 3), 21);
    knot_fine(m * 30 * 16, 0 - 205 - b - part(g, 2), 7); thread(1);
    if (open_ > 40) {
        from_here(); knot_fine(m * 4 * 16, 26, 8); knot_fine(m * 9 * 16, 4, h * 7 / 10);
        knot_fine(m * 16 * 16, 0 - 12, h); knot_fine(m * 23 * 16, 0 - 18, h * 6 / 10);
        knot_fine(m * 29 * 16, 0 - 48, 7);
        tone = 255; if (am[GLOW] > 100) paint(LINE, 0); else paint(EYE_WHITE, 0);
    } else h = 0;
    // the upper lid, dark with kohl, drawn out to the side; the fold above it; and the lower one
    from_here(); knot_fine(m * 3 * 16, 34, 9); knot_fine(m * 9 * 16, 4 - h * 7 / 10, 17);
    knot_fine(m * 16 * 16, 0 - 12 - h, 24); knot_fine(m * 24 * 16, 0 - 22 - h * 5 / 10, 21);
    knot_fine(m * 34 * 16, 0 - 78, 6); thread(1);
    from_here(); knot_fine(m * 5 * 16, 40, 6); knot_fine(m * 15 * 16, h, 9); knot_fine(m * 28 * 16, 0 - 34, 7); thread(1);
    if (up) {
        from_here(); knot_fine(m * 9 * 16, 0 - 66 - h * 7 / 10, 5);
        knot_fine(m * 17 * 16, 0 - 72 - h, 8); knot_fine(m * 27 * 16, 0 - 74 - h / 2, 5);
        thread(70);
    }
}
// face: what tells you how he feels.
void face()
{
    one_eye(0 - 1, am[LIDS]); one_eye(1, am[LIDS]); u64 t = part(am[LOOK_X], 4);
    // the nose
    from_here(); knot_fine(t + 40, 0 - 120, 5); knot_fine(t + 56, 40, 6); knot_fine(t + 96, 190, 9);
    knot_fine(t + 60, 226, 8); thread(40);
    from_here(); knot_fine(t - 66, 208, 9); knot_fine(t, 246, 9); knot_fine(t + 72, 212, 9); thread(1);
    // the mouth: its corners go up when he's glad. Open, it's a dark leaf between two lips
    u64 s = am[SMILE]; u64 o = am[MOUTH]; if (o >> 63) o = 0;
    u64 w = 150 + down(s, 2) - o / 4;
    if (o > 24) {
        tone = 1; from_here(); knot_fine(t - w + 14, 384, 8); knot_fine(t, 392 + o / 3, 10 + o / 2);
        knot_fine(t + w - 14, 384, 8); paint(LINE, 0);
    }
    else {
        tone = 150; from_here(); knot_fine(t - 104, 400, 6); knot_fine(t, 420, 34); knot_fine(t + 104, 400, 6); paint(SKIN, 0);
    }
    u64 c = down(s, 3); from_here(); knot_fine(t - w, 384 - c, 7); knot_fine(t - 60, 384 + c, 13);
    knot_fine(t, 376 + c, 12); knot_fine(t + 60, 384 + c, 13); knot_fine(t + w, 384 - c, 7);
    thread(1);
    from_here(); knot_fine(t - 60, 486 + o / 2, 5); knot_fine(t, 496 + o / 2, 9); knot_fine(t + 60, 486 + o / 2, 5); thread(60);
    // the tilak: two white lines that meet over the nose, and a dark one between them
    tone = 255; from_here(); knot_fine(t - 74, 0 - 610, 26); knot_fine(t - 62, 0 - 300, 22);
    knot_fine(t, 0 - 170, 24); knot_fine(t + 62, 0 - 300, 22); knot_fine(t + 74, 0 - 610, 26);
    paint(SKIN, 9);
    from_here(); knot_fine(t, 0 - 610, 16); knot_fine(t, 0 - 260, 15); thread(1);
}
// hair: it hangs behind him, and floats a little, as under water.
void hair()
{
    tone = 255; for (u64 i = 0; i < 6; i++) {
        u64 m = 1; if (i & 1) m = 0 - 1;
        u64 k = i / 2; u64 s = down(sine(him_clock * 3 / 5 + i * 700) * (90 + k * 30), 14);
        from_here(); knot(m * 20, 0 - 26, 17); knot(m * (36 + k * 4), 10, 18);
        knot_fine(m * (52 + k * 12) * 16 + s, (52 - k * 8) * 16, 14 * 16);
        knot_fine(m * (62 + k * 22) * 16 + s * 2, (92 - k * 22) * 16, 9 * 16);
        knot_fine(m * (82 + k * 24) * 16 + s * 2, (112 - k * 32) * 16, 16); paint(HAIR, 10);
    }
}
// crown: three storeys of gold, a jewel, and a peacock's feather's eye on top.
void crown()
{
    tone = 255; from_here(); knot(0, 0 - 32, 38); knot(0, 0 - 50, 40); knot(0, 0 - 66, 35);
    knot(0, 0 - 84, 29); knot(0, 0 - 104, 20); knot(0, 0 - 122, 10); knot(0, 0 - 130, 4);
    paint(GOLD, 18);
    ball_at(0, 0 - 133 * 16, 110, SKIN, 16);
    // its points at the sides, and the leaf in front
    for (u64 i = 0; i < 2; i++) {
        u64 m = 1;
        if (i) m = 0 - 1;
        from_here(); knot(m * 33, 0 - 40, 9); knot(m * 42, 0 - 58, 8); knot(m * 41, 0 - 78, 2);
        paint(SKIN, 15);
    }
    from_here(); knot(0, 0 - 38, 15); knot(0, 0 - 60, 17); knot(0, 0 - 80, 9); knot(0, 0 - 94, 2); paint(SKIN, 16);
    tone = 1; ball_at(0, 0 - 59 * 16, 130, LINE, 0); tone = 255;
    ball_at(0, 0 - 59 * 16, 100, SKIN, 0); tone = 1; ball_at(0, 0 - 58 * 16, 34, LINE, 0);
    // the band over the forehead, with pearls
    tone = 255; from_here(); knot(0 - 38, 0 - 29, 5); knot(0, 0 - 36, 6); knot(38, 0 - 29, 5); paint(SKIN, 15);
    for (u64 i = 0; i < 9; i++) { u64 x = i * 8 - 32; tone = 1; ball_at(x * 16, (0 - 35) * 16 + x * x / 12, 26, LINE, 0); }
}
// head: with its ears, the rings in them that are shaped like fishes, the face and the crown.
void head()
{
    for (u64 i = 0; i < 2; i++) {
        u64 m = 1; if (i) m = 0 - 1;
        tone = 214; from_here(); knot(m * 35, 0 - 8, 5); knot(m * 40, 2, 7); knot(m * 37, 16, 4); paint(SKIN, 13);
        u64 s = down(sine(him_clock + i * 900) * 40, 14); tone = 255;
        ball_at(m * 41 * 16 + s, 29 * 16, 150, SKIN, 15); tone = 1;
        ball_at(m * 41 * 16 + s, 29 * 16, 66, LINE, 0);
        tone = 255; from_here(); knot_fine(m * 41 * 16 + s, 38 * 16, 60);
        knot_fine(m * 42 * 16 + s * 2, 47 * 16, 74); knot_fine(m * 43 * 16 + s * 2, 56 * 16, 12);
        paint(SKIN, 13);
    }
    tone = 236; from_here(); knot(0, 0 - 44, 32); knot(0, 0 - 24, 36); knot(0, 0, 37);
    knot(0, 16, 34); knot(0, 30, 25); knot(0, 40, 13); knot(0, 44, 3); paint(SKIN, 20);
    face(); crown();
}

// man: all of him.
void man()
{
    u64 x = 0; u64 y = 0; u64 size = at_size; u64 cx = at_x; u64 cy = at_y; u64 turn_ = at_turn;
    hair();
    // the two arms behind, with the conch and the wheel
    arm(0 - 54 * 16, 18 * 16, am[HAND_1], am[HAND_1 + 1], 0, 15); arm(54 * 16, 18 * 16, am[HAND_2], am[HAND_2 + 1], 1, 15);
    x = am[HAND_1]; y = am[HAND_1 + 1]; conch(x - 10, y - 300, 0 - 1); fist(x, y - 40);
    x = am[HAND_2]; y = am[HAND_2 + 1]; wheel(x + 40, y - 640, 420, spin_clock); point_up(x, y - 40);
    half_fish(); body(); garland();
    // the two in front, with the mace, and the hand that blesses
    x = am[HAND_3]; y = am[HAND_3 + 1]; arm(0 - 60 * 16, 22 * 16, x, y, 1, 17);
    mace(x, y, x + am[MACE], y + am[MACE + 1]); fist(x, y);
    x = am[HAND_4]; y = am[HAND_4 + 1]; arm(60 * 16, 22 * 16, x, y, 1, 17);
    if (am[TEACH] > 128) point_up(x, y - 40); else palm(x, y - 30, 0);
    brush_at(out_x(0, 0 - 62 * 16) + am[NOD], out_y(0, 0 - 62 * 16), turn_ + am[TILT], size);
    head(); brush_at(cx, cy, turn_, size);
}
